import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import vm from 'node:vm';

// Run the page's actual embedded script; no browser, network, or hardware.
const ino = readFileSync(new URL('../09_Bench_Servo.ino', import.meta.url), 'utf8');
const script = ino.match(/<script>([\s\S]*?)<\/script>/)?.[1];
assert.ok(script, 'embedded page script exists');
const state = (generation = 7, sequence = 0, position = 50) =>
  ({ session: '{{SESSION}}', generation, sequence, position, enabled: false, pwm: false, fault: false });
const settle = async () => { for (let i = 0; i < 12; i++) await Promise.resolve(); };

function page() {
  const requests = [], timers = new Map(), intervals = [], elements = new Map();
  let timerId = 0;
  function eventTarget(initial = {}) {
    const listeners = new Map();
    return Object.assign(initial, {
      addEventListener(name, fn) { listeners.set(name, fn); },
      emit(name) { return listeners.get(name)?.(); },
    });
  }
  const document = eventTarget({ visibilityState: 'visible', getElementById(id) {
    if (!elements.has(id)) elements.set(id, eventTarget({ value: '50', textContent: '', className: '' }));
    return elements.get(id);
  } });
  const context = vm.createContext({
    document, window: eventTarget(), navigator: { sendBeacon: () => true },
    URLSearchParams, AbortController,
    setTimeout(fn) { const id = ++timerId; timers.set(id, fn); return id; },
    clearTimeout(id) { timers.delete(id); },
    setInterval(fn) { intervals.push(fn); },
    fetch(path, options = {}) {
      return new Promise((resolve, reject) => {
        const request = { path, method: options.method ?? 'GET', body: Object.fromEntries(options.body ?? []),
          aborted: false, done: false, respond(payload, status = 200) {
            request.done = true;
            resolve({ ok: status >= 200 && status < 300, status, json: async () => payload });
          } };
        options.signal?.addEventListener('abort', () => {
          request.aborted = true; request.done = true;
          reject(Object.assign(new Error('aborted'), { name: 'AbortError' }));
        });
        requests.push(request);
      });
    },
  });
  vm.runInContext(script, context, { timeout: 1000 });
  return { requests, document, intervals, context,
    element: id => document.getElementById(id),
    targets: () => requests.filter(r => r.path === '/target'),
    async ready() { requests[0].respond(state()); await settle(); },
    async click(id) { document.getElementById(id).emit('click'); await settle(); },
    async input(position, event = 'input') {
      const slider = document.getElementById('position'); slider.value = String(position);
      slider.emit(event); await settle();
    },
    async flushTimers() {
      const queued = [...timers.values()]; timers.clear();
      for (const fn of queued) fn();
      await settle();
    },
  };
}

const tests = [];
function test(name, run) { tests.push({ name, run }); }

test('page load, state polling, and heartbeat never request a target', async () => {
  const p = page(); await p.ready();
  for (const fn of p.intervals) fn();
  await settle();
  for (const r of p.requests.filter(r => !r.done)) r.respond(state());
  await settle();
  assert.equal(p.targets().length, 0);
  assert.deepEqual(p.requests.map(r => [r.path, r.method]),
    [['/state', 'GET'], ['/state', 'GET'], ['/heartbeat', 'POST']]);
});

test('explicit plus, minus, center, and slider inputs request the chosen targets', async () => {
  const p = page(); await p.ready();
  for (const [id, expected] of [['plus', 55], ['minus', 50], ['center', 50]]) {
    await p.click(id);
    const r = p.targets().at(-1);
    assert.equal(r.method, 'POST'); assert.equal(Number(r.body.position), expected);
    r.respond(state(7, Number(r.body.sequence), expected)); await settle();
  }
  await p.input(72); assert.equal(p.targets().length, 3);
  await p.flushTimers(); assert.equal(p.targets().at(-1).body.position, '72');
});

test('rapid input is serialized and coalesces to the latest pending position', async () => {
  const p = page(); await p.ready();
  await p.click('plus');
  await p.input(62, 'change'); await p.input(81, 'change'); await p.input(93);
  await p.flushTimers(); assert.equal(p.targets().length, 1);
  p.targets()[0].respond(state(7, 1, 55)); await settle();
  assert.equal(p.targets().length, 2); assert.equal(p.targets()[1].body.position, '93');
  assert.equal(p.targets()[1].body.sequence, '2');
});

test('release aborts the active target and drops pending movement until a new input', async () => {
  const p = page(); await p.ready(); await p.click('plus'); await p.input(90);
  await p.click('stop');
  assert.equal(p.targets()[0].aborted, true);
  const release = p.requests.find(r => r.path === '/release');
  assert.ok(release); release.respond(state(8)); await settle(); await p.flushTimers();
  assert.equal(p.targets().length, 1);
  await p.click('plus'); assert.equal(p.targets().length, 2);
  assert.equal(p.targets()[1].body.generation, '8');
});

test('a 403 target response cannot change the accepted generation', async () => {
  const p = page(); await p.ready(); await p.click('plus');
  p.targets()[0].respond(state(99, 0, 5), 403); await settle();
  assert.equal(vm.runInContext('generation', p.context), 7);
});

test('after a 403 target response, another input requires a page refresh', async () => {
  const p = page(); await p.ready(); await p.click('plus');
  p.targets()[0].respond(state(7), 403); await settle(); await p.click('plus');
  await p.flushTimers(); assert.equal(p.targets().length, 1);
});

test('an older heartbeat response cannot roll back a released generation', async () => {
  const p = page(); await p.ready();
  p.intervals[1](); await settle();
  const heartbeat = p.requests.find(r => r.path === '/heartbeat');
  await p.click('stop'); p.requests.find(r => r.path === '/release').respond(state(8));
  await settle(); heartbeat.respond(state(7, 99, 1)); await settle();
  await p.click('plus'); assert.equal(p.targets()[0].body.generation, '8');
  assert.equal(p.targets()[0].body.sequence, '1');
});

test('inputs before valid initial state are discarded and fresh input is required', async () => {
  const p = page(); await p.click('plus'); await p.click('plus');
  for (const r of p.requests.filter(r => r.path === '/state')) r.respond(state());
  await settle();
  await p.flushTimers(); assert.equal(p.targets().length, 0);
  await p.click('plus');
  assert.equal(p.targets().length, 1); assert.equal(p.targets()[0].body.position, '55');
});

test('state polling advances generation and drops old queued intent before an old target completes', async () => {
  const p = page(); await p.ready(); await p.click('plus'); await p.input(90);
  p.intervals[0](); await settle();
  p.requests.at(-1).respond(state(8)); await settle();
  p.targets()[0].respond(state(7, 1, 55)); await settle(); await p.flushTimers();
  assert.equal(p.targets().length, 1);
  await p.click('plus'); assert.equal(p.targets().length, 2);
  assert.equal(p.targets()[1].body.generation, '8');
});

test('a different device session expires the page until reload', async () => {
  const p = page(); await p.ready();
  p.intervals[0](); await settle();
  p.requests.at(-1).respond({ ...state(8), session: 'another-boot' }); await settle();
  assert.equal(vm.runInContext('generation', p.context), 7);
  await p.click('plus'); await p.input(88, 'change'); await p.flushTimers();
  assert.equal(p.targets().length, 0);
});

let failures = 0;
for (const { name, run } of tests) {
  try { await run(); console.log(`ok - ${name}`); }
  catch (error) { failures++; console.error(`not ok - ${name}\n  ${error.message}`); }
}
console.log(`${tests.length - failures}/${tests.length} page behavior tests passed`);
process.exitCode = failures ? 1 : 0;
