#!/usr/bin/env python3
"""Run only the manually imported, renamed offline fixture in Apple's engine.

This runner has no live-device, helper, wrapper, cloud or serial mode. It never
exports configured shortcuts or reads credentials. Default invocation is dry.
"""
from __future__ import annotations

import argparse
import datetime
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from sign_templates import FIXTURE, ROOT, WORK, validate_source

TARGET = 'Vita Heater 离线检查'
EXPECT = {
    'press': r'^按压流程完成，请确认暖气响应。$',
    'warmest': r'^四次按压流程完成，请确认暖气实际档位。$',
    'cancel': r'^本次流程已取消，余下次数不再执行；请观察摆臂位置。$',
    'temperature': r'^最近上报室温20\.5摄氏度，测量于\d+秒前。$',
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--run', action='store_true',
                        help='Run the four fake scenarios in the manually imported fixture')
    parser.add_argument('--out', type=Path, default=WORK/'native-fixture-results.json')
    args = parser.parse_args()
    destination = args.out.resolve()
    if WORK.resolve() not in destination.parents:
        parser.error('Results must stay under the ignored work/shortcuts directory')
    source = ROOT/'fixtures'/FIXTURE
    validate_source(source, source, fixture=True)
    if not args.run:
        print('Offline fixture validated. Dry run: no shortcut was invoked.')
        print('Import the fake fixture and rename it exactly: ' + TARGET)
        return
    if sys.platform != 'darwin' or shutil.which('shortcuts') is None:
        parser.error('Apple shortcuts CLI on macOS is required')
    results = []
    with tempfile.TemporaryDirectory(prefix='vita-heater-offline-') as td:
        for operation, expected in EXPECT.items():
            input_path=Path(td)/(operation+'-input.txt')
            output_path=Path(td)/(operation+'-output.txt')
            input_path.write_text(operation, encoding='utf-8')
            output_path.write_text('', encoding='utf-8')
            input_path.chmod(0o600);output_path.chmod(0o600)
            try:
                process = subprocess.run(
                    ['shortcuts', 'run', TARGET, '--input-path', str(input_path),
                     '--output-path', str(output_path), '--output-type', 'public.plain-text'],
                    capture_output=True, text=True, timeout=40)
                output = output_path.read_text(encoding='utf-8').strip()
                item = {'operation': operation, 'exit_code': process.returncode,
                        'output': output, 'error': process.stderr.strip(),
                        'passed': process.returncode == 0 and re.fullmatch(expected, output) is not None}
            except subprocess.TimeoutExpired:
                item = {'operation': operation, 'timeout': True, 'passed': False}
            results.append(item)
            print(json.dumps(item, ensure_ascii=False), flush=True)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    report = {'utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
              'offline_only': True, 'real_actions_sent': 0,
              'fixture_library_name': TARGET, 'results': results}
    args.out.write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    raise SystemExit(0 if all(item['passed'] for item in results) else 1)


if __name__ == '__main__':
    main()
