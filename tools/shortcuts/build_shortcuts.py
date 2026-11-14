#!/usr/bin/env python3
"""Build token-free native Shortcuts. Never imports, runs or signs them.

The committed references were checked in Apple's native engine on 2026-11-13.
Static validation here is not a substitute for testing another OS release.
"""
from __future__ import annotations

import argparse
from contextlib import contextmanager
import json
from pathlib import Path
import plistlib
import uuid

ROOT = Path(__file__).resolve().parent
SCHEMA = ROOT / 'action-definitions.json'
WORK = ROOT.parents[1] / 'work' / 'shortcuts'
HELPER = '暖气语音入口'
TOKEN_PLACEHOLDER = 'YOUR_BLYNK_DEVICE_TOKEN'
PREFIX = 'is.workflow.actions.'
NAMESPACE = uuid.UUID('c37d16fa-d50f-441e-a06f-52aba981a684')


def uid(name):
    return str(uuid.uuid5(NAMESPACE, name)).upper()


def variable(name):
    return {'WFSerializationType': 'WFTextTokenAttachment',
            'Value': {'Type': 'Variable', 'VariableName': name}}


def special(kind):
    return {'WFSerializationType': 'WFTextTokenAttachment', 'Value': {'Type': kind}}


def output(action_uuid, name='Result'):
    return {'WFSerializationType': 'WFTextTokenAttachment', 'Value': {
        'Type': 'ActionOutput', 'OutputUUID': action_uuid, 'OutputName': name}}


def text(*parts):
    """WFTextTokenString ranges count UTF-16 code units, as Apple's exports do."""
    s, attachments = '', {}
    for part in parts:
        if isinstance(part, dict):
            index = len(s.encode('utf-16-le')) // 2
            attachments[f'{{{index}, 1}}'] = part['Value']
            s += '\ufffc'
        else:
            s += str(part)
    if not attachments:
        return s
    return {'WFSerializationType': 'WFTextTokenString',
            'Value': {'string': s, 'attachmentsByRange': attachments}}


class Workflow:
    def __init__(self, name):
        self.name, self.actions, self.review = name, [], []
        self.stack = []

    def add(self, action, **params):
        identifier = PREFIX + action
        action_uuid = uid(f'{self.name}:{len(self.actions)}:{action}')
        params = dict(params, UUID=action_uuid)
        self.actions.append({'WFWorkflowActionIdentifier': identifier,
                             'WFWorkflowActionParameters': params})
        self.review.append({'index': len(self.actions)-1, 'id': identifier,
                            'nesting': list(self.stack)})
        return output(action_uuid)

    def set(self, name, value):
        self.add('setvariable', WFInput=value, WFVariableName=name)
        return variable(name)

    def literal(self, name, value):
        return self.set(name, self.add('gettext', WFTextActionText=value))

    def get(self, name):
        return variable(name)

    def stop(self, *parts):
        return self.add('output', WFOutput=text(*parts),
                        WFNoOutputSurfaceBehavior='Respond')

    @contextmanager
    def if_(self, lhs, comparator, rhs=None):
        # Legacy If is retained for compatibility and must be checked at import.
        group = uid(f'{self.name}:if:{len(self.actions)}')
        params = {'WFControlFlowMode': 0, 'GroupingIdentifier': group,
                  'WFInput': {'Type': 'Variable', 'Variable': lhs},
                  'WFCondition': comparator}
        if rhs is None:
            # ContentKit operator 101 (does not have any value) is unary.
            pass
        elif isinstance(rhs, (int, float)):
            params['WFNumberValue'] = rhs
        else:
            params['WFConditionalActionString'] = text(rhs)
        self.add('conditional', **params)
        self.stack.append('if:' + group)
        try:
            yield
        finally:
            self.stack.pop()
            self.add('conditional', WFControlFlowMode=2, GroupingIdentifier=group)

    @contextmanager
    def repeat(self, count):
        group = uid(f'{self.name}:repeat:{len(self.actions)}')
        self.add('repeat.count', WFControlFlowMode=0,
                 GroupingIdentifier=group, WFRepeatCount=count)
        self.stack.append('repeat:' + group)
        try:
            yield
        finally:
            self.stack.pop()
            self.add('repeat.count', WFControlFlowMode=2, GroupingIdentifier=group)

    def number(self, lhs, operator='+', rhs=0):
        return self.add('math', WFInput=lhs, WFMathOperation=operator, WFMathOperand=rhs)

    def round(self, value, mode='Always Round Down', place='Ones Place'):
        return self.add('round', WFInput=value, WFRoundTo=place, WFRoundMode=mode)

    def field(self, dictionary, key, save_as=None):
        result = self.add('getvalueforkey', WFInput=dictionary, WFDictionaryKey=key,
                          WFGetDictionaryValueType='Value')
        return self.set(save_as, result) if save_as else result

    def dictionary(self, value):
        return self.add('detect.dictionary', WFInput=value)

    def http(self, *parts):
        return self.dictionary(self.add('downloadurl', WFHTTPMethod='GET',
                                        WFURL=text(*parts)))

    def unix(self, save_as):
        # Date fields serialize a variable as a token STRING; picker/number
        # fields elsewhere serialize attachments directly. Do not interchange.
        seconds = self.add('gettimebetweendates', WFTimeUntilFromDate=text(variable('Epoch')),
                           WFInput=text(special('CurrentDate')), WFTimeUntilUnit='Seconds')
        return self.set(save_as, self.round(seconds))

    def integer_text(self, save_as, value):
        raw = self.add('gettext', WFTextActionText=text(value))
        # The native engine probes produce ungrouped integer text. Keep this
        # conversion minimal; firmware strict digit parsing remains decisive.
        return self.set(save_as, raw)

    def plist(self, imports=None):
        assert not self.stack
        return {'WFWorkflowName': self.name, 'WFWorkflowClientVersion': '4711',
                'WFWorkflowMinimumClientVersion': 900,
                'WFWorkflowMinimumClientVersionString': '900',
                'WFWorkflowIcon': {'WFWorkflowIconStartColor': 4282601983,
                                   'WFWorkflowIconGlyphNumber': 59511},
                'WFWorkflowActions': self.actions,
                'WFWorkflowImportQuestions': imports or [],
                'WFWorkflowTypes': [], 'WFQuickActionSurfaces': [],
                'WFWorkflowHasShortcutInputVariables': self.name == HELPER,
                'WFWorkflowInputContentItemClasses': ['WFStringContentItem'],
                'WFWorkflowOutputContentItemClasses': ['WFStringContentItem'],
                'WFWorkflowHasOutputFallback': False}


def temperature(w):
    data = w.http('https://blynk.cloud/external/api/get?token=', variable('Token'), '&v2&v7')
    stamp = w.literal('MeasuredUTC', text(w.field(data, 'v7')))
    value = w.literal('TemperatureRaw', text(w.field(data, 'v2')))
    with w.if_(stamp, 4, 'invalid'):
        w.stop('当前温度不可用：没有有效的新测量时间。')
    with w.if_(stamp, 101):
        w.stop('当前温度不可用：没有有效的新测量时间。')
    with w.if_(value, 101):
        w.stop('当前温度不可用：没有有效温度。')
    now = w.unix('TemperatureNow')
    age = w.set('Age', w.number(now, '-', stamp))
    with w.if_(age, 0, 0):
        w.stop('当前温度不可用：测量时间与手机时间不一致。')
    with w.if_(age, 2, 180):
        w.stop('当前温度不可用：最近测量已超过3分钟。')
    number = w.set('Temperature', w.number(value))
    with w.if_(number, 0, -55):
        w.stop('当前温度不可用：读数超出传感器范围。')
    with w.if_(number, 2, 125):
        w.stop('当前温度不可用：读数超出传感器范围。')
    display = w.round(number, 'Normal', 'Tenths')
    w.stop('最近上报室温', display, '摄氏度，测量于', age, '秒前。')


def make_helper():
    w = Workflow(HELPER)
    # Index 0 is the sole credential field and sole import question.
    w.literal('Token', TOKEN_PLACEHOLDER)
    incoming = w.add('getvariable', WFVariable=special('ExtensionInput'))
    w.literal('Operation', text(incoming))
    allowed = w.literal('Allowed', 'no')
    for operation in ['press', 'warmest', 'cancel', 'temperature']:
        with w.if_(variable('Operation'), 4, operation):
            w.literal('Allowed', 'yes')
    with w.if_(allowed, 5, 'yes'):
        w.stop('操作无效。请运行四个暖气口令之一；没有发送动作。')
    with w.if_(variable('Token'), 4, TOKEN_PLACEHOLDER):
        w.stop('请先在暖气语音入口配置个人设备令牌；没有发送动作。')
    with w.if_(variable('Token'), 101):
        w.stop('请先在暖气语音入口配置个人设备令牌；没有发送动作。')
    epoch_text = w.add('gettext', WFTextActionText='1970-01-01T00:00:00Z')
    w.set('Epoch', w.add('detect.date', WFInput=epoch_text))
    with w.if_(variable('Operation'), 4, 'temperature'):
        temperature(w)  # Every branch exits; it cannot fall through to a write.

    session_data = w.http('https://blynk.cloud/external/api/get?token=',
                          variable('Token'), '&v4&v7')
    session = w.literal('Session', text(w.field(session_data, 'v4')))
    with w.if_(session, 101):
        w.stop('设备会话未确认；没有发送动作。')
    random = w.add('number.random', WFRandomNumberMinimum=1,
                   WFRandomNumberMaximum=2147483647)
    w.integer_text('RandomID', random)
    now = w.unix('RequestNow')
    with w.if_(now, 0, 1704067200):
        w.stop('手机时间异常；没有发送动作。')
    expires = w.set('ExpiryNumber', w.number(now, '+', 15))
    expiry = w.integer_text('Expiry', expires)
    difference = w.number(expiry, '-', expires)
    with w.if_(difference, 5, 0):
        w.stop('日期格式未确认；没有发送动作。')
    w.literal('Request', text('voice-', variable('RandomID'), '-', expiry))
    envelope = w.add('gettext', WFTextActionText=text(session, '|', variable('Request'),
                            '|', expiry, '|', variable('Operation')))
    encoded = w.add('urlencode', WFInput=text(envelope), WFEncodeMode='Encode')
    # Deliberately ONE write action, outside the receipt polling repeat.
    w.add('downloadurl', WFHTTPMethod='GET', WFURL=text(
        'https://blynk.cloud/external/api/update?token=', variable('Token'), '&v5=', encoded))
    with w.repeat(25):
        w.add('delay', WFDelayTime=2)
        reply = w.http('https://blynk.cloud/external/api/get?token=',
                       variable('Token'), '&v6&v4')
        ack = w.dictionary(w.field(reply, 'v6'))
        a_session = w.literal('AckSession', text(w.field(ack, 'session')))
        a_request = w.literal('AckRequest', text(w.field(ack, 'request')))
        result = w.literal('AckResult', text(w.field(ack, 'result')))
        completed = w.set('AckCompleted', w.number(w.field(ack, 'completed_cycles')))
        total = w.set('AckTotal', w.number(w.field(ack, 'total_cycles')))
        with w.if_(a_session, 4, session):
            with w.if_(a_request, 4, variable('Request')):
                with w.if_(result, 4, 'completed'):
                    with w.if_(variable('Operation'), 4, 'press'):
                        with w.if_(completed, 4, 1):
                            with w.if_(total, 4, 1):
                                w.stop('按压流程完成，请确认暖气响应。')
                    with w.if_(variable('Operation'), 4, 'warmest'):
                        with w.if_(completed, 4, 4):
                            with w.if_(total, 4, 4):
                                w.stop('四次按压流程完成，请确认暖气实际档位。')
                    w.stop('收到回执，但完成次数未匹配；本次结果未确认，没有自动重发。')
                with w.if_(result, 4, 'cancelled'):
                    w.stop('本次流程已取消，余下次数不再执行；请观察摆臂位置。')
                with w.if_(result, 4, 'idle'):
                    with w.if_(variable('Operation'), 4, 'cancel'):
                        w.stop('当前没有进行中的动作；没有发送新的按压。')
                rejections = {
                    'busy': '设备正忙或冷却中，本次请求未执行，没有排队。',
                    'stale': '本次请求或会话已过期，没有自动重发。',
                    'full': '短时间请求过多，本次请求未执行，没有排队。',
                    'uncalibrated': '设备尚未保存有效校准，本次请求未执行。',
                    'fault': '设备报告控制故障，请现场查看。',
                    'invalid': '本次请求无效，没有自动重发。',
                }
                for name, explanation in rejections.items():
                    with w.if_(result, 4, name):
                        w.stop(explanation)
    w.stop('本次结果未确认，请查看设备；没有自动重发。')
    imports = [{'ActionIndex': 0, 'Category': 'Parameter',
                'ParameterKey': 'WFTextActionText',
                'Text': '个人Blynk设备令牌（只保存在本人配置，勿公开分享）',
                'DefaultValue': ''}]
    return w, w.plist(imports)


def make_wrapper(name, operation):
    w = Workflow(name)
    op = w.add('gettext', WFTextActionText=operation)
    result = w.add('runworkflow', WFInput=op,
                   WFWorkflow={'workflowName': HELPER, 'isSelf': False},
                   WFWorkflowName=HELPER)
    w.add('speaktext', WFText=text(result), WFSpeakTextWait=True,
          WFSpeakTextLanguage='zh-CN', WFSpeakTextRate=0.5)
    # Return the same Run Shortcut result, not Speak Text's empty output.
    # stop() itself creates the WFTextTokenString required by WFOutput.
    w.stop(result)
    return w, w.plist()


def schema_keys(definition):
    result = {p['Key'] for p in definition.get('Parameters', [])
              + definition.get('RuntimeParameterDefinitions', []) if 'Key' in p}
    if definition.get('Input', {}).get('ParameterKey'):
        result.add(definition['Input']['ParameterKey'])
    return result


def validate(workflows, definitions):
    # These are explicit, inspectable additions, not invented static evidence.
    extras = {
        PREFIX+'getvalueforkey': {'WFInput', 'WFDictionaryKey', 'WFGetDictionaryValueType'},
        PREFIX+'gettimebetweendates': {'WFTimeUntilFromDate', 'WFInput', 'WFTimeUntilUnit'},
        PREFIX+'delay': {'WFDelayTime'},
    }
    compatibility = {
        PREFIX+'conditional': {'WFInput','WFCondition','WFConditionalActionString',
                              'WFNumberValue','WFControlFlowMode','GroupingIdentifier'},
        PREFIX+'repeat.count': {'WFControlFlowMode','GroupingIdentifier'},
        PREFIX+'runworkflow': {'WFWorkflowName'},
    }
    counts = {}
    def attachments(value):
        if isinstance(value, dict):
            if value.get('Type') == 'ActionOutput':
                yield value
            for child in value.values():
                yield from attachments(child)
        elif isinstance(value, list):
            for child in value:
                yield from attachments(child)
    for w, data in workflows:
        seen, stack = set(), []
        write_count = 0
        for a in data['WFWorkflowActions']:
            identifier = a['WFWorkflowActionIdentifier']
            p = a['WFWorkflowActionParameters']
            assert p['UUID'] not in seen
            for attachment in attachments(p):
                assert attachment['OutputUUID'] in seen, ('Unresolved output', attachment)
            seen.add(p['UUID'])
            known = schema_keys(definitions[identifier]) if identifier in definitions else extras.get(identifier)
            assert known is not None, f'Unknown action {identifier}'
            allowed = set(known) | compatibility.get(identifier, set()) | {'UUID'}
            assert set(p) <= allowed, (identifier, set(p)-allowed)
            if identifier.endswith('.conditional') or identifier.endswith('.repeat.count'):
                mode = p['WFControlFlowMode']
                if mode == 0:
                    stack.append((identifier, p['GroupingIdentifier']))
                elif mode == 2:
                    assert stack.pop() == (identifier, p['GroupingIdentifier'])
                else:
                    raise AssertionError('Unexpected control marker')
            serialized = json.dumps(p, ensure_ascii=False)
            if '/external/api/update?' in serialized:
                write_count += 1
                assert not any(x[0].endswith('.repeat.count') for x in stack), 'Write inside repeat'
            counts[identifier] = counts.get(identifier, 0)+1
        assert not stack
        assert write_count == (1 if w.name == HELPER else 0)
        raw = plistlib.dumps(data, fmt=plistlib.FMT_XML, sort_keys=False)
        assert plistlib.loads(raw) == data
        if w.name != HELPER:
            assert TOKEN_PLACEHOLDER.encode() not in raw
        assert 'https://' not in json.dumps(data).replace('https://blynk.cloud', '')
    return {'status': 'static structure passed; editor/runtime review still required',
            'action_counts': counts,
            'compatibility_assumptions': {
                'dictionary': 'Official bundled Gallery GetStartedWithModels.wflow',
                'dynamic': ['gettimebetweendates', 'delay'],
                'legacy_if': 'ContentKit labels confirm equal=4, not=5, less=0, greater=2, no-value=101 (unary)',
                'run_workflow': 'Modern name picker plus legacy WFWorkflowName; confirm helper resolves',
                'import_question': 'Text key and ActionIndex 0; corrected after native Setup ignored Prompt',
            },
            'network': {'writes_per_command_run': 1, 'polls_max': 25,
                        'wait_seconds_per_poll': 2, 'http_errors': 'native termination; no retry',
                        'strict_50_second_wall_clock_limit': False}}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, default=WORK/'unsigned')
    parser.add_argument('--check-reference', action='store_true',
                        help='Require all five generated plist files to match committed references')
    args = parser.parse_args()
    destination = args.out.resolve()
    if destination != WORK.resolve() and WORK.resolve() not in destination.parents:
        parser.error('Generated output must stay under the ignored work/shortcuts directory')
    definitions = json.loads(SCHEMA.read_text())
    flows = [make_helper()]
    flows += [make_wrapper(name, operation) for name, operation in [
        ('暖气按一下', 'press'), ('暖气最暖', 'warmest'),
        ('暖气停止本次动作', 'cancel'), ('查询室温', 'temperature')]]
    report = validate(flows, definitions)
    args.out.mkdir(parents=True, exist_ok=True)
    manifest = {'helper': HELPER, 'credential': 'placeholder only; never sign a filled copy',
                'shortcuts': []}
    for w, data in flows:
        destination = args.out/(w.name+'.shortcut')
        destination.write_bytes(plistlib.dumps(data, fmt=plistlib.FMT_XML, sort_keys=False))
        (args.out/(w.name+'.json')).write_text(json.dumps(data, ensure_ascii=False, indent=2))
        manifest['shortcuts'].append({'name': w.name, 'file': destination.name,
                                      'action_count': len(w.actions), 'tree': w.review})
    (args.out/'manifest.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2))
    (args.out/'validation.json').write_text(json.dumps(report, ensure_ascii=False, indent=2))
    if args.check_reference:
        for w, _ in flows:
            name = w.name + '.shortcut'
            assert (args.out/name).read_bytes() == (ROOT/'unsigned'/name).read_bytes(), name
    print(json.dumps({'files': len(flows), 'helper_actions': len(flows[0][0].actions),
                      'out': str(args.out), 'validation': report['status']}, ensure_ascii=False))


if __name__ == '__main__':
    main()
