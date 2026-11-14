#!/usr/bin/env python3
"""Validate committed token-free templates; optionally sign copies using Apple CLI.

No configured shortcut is exported from the user's library. Signing is opt-in
because Apple's service receives the unsigned template. Outputs stay in work/.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
WORK = ROOT.parents[1] / 'work' / 'shortcuts'
PLACEHOLDER = 'YOUR_BLYNK_DEVICE_TOKEN'
FIXTURE = '暖气语音离线检查.shortcut'
FIXTURE_SHA256 = '35015c5db1c27d13763ef90b36170abdea182279e9bfa26c337aee129c2baea4'
NAMES = ('暖气语音入口.shortcut', '暖气按一下.shortcut', '暖气最暖.shortcut',
         '暖气停止本次动作.shortcut', '查询室温.shortcut')
FORBIDDEN_FIXTURE_ACTIONS = ('downloadurl', 'runworkflow', 'runshellscript',
                             'runapplescript', 'openurl', 'url', 'sendmessage',
                             'sendemail')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def validate_source(path, reference, fixture=False):
    """Reject filled or unreviewed files before any signing subprocess starts."""
    if path.read_bytes() != reference.read_bytes():
        raise ValueError('Source differs from reviewed token-free reference: ' + path.name)
    workflow = plistlib.loads(path.read_bytes())
    actions = workflow['WFWorkflowActions']
    text = json.dumps(workflow, ensure_ascii=False)
    if fixture:
        if digest(path) != FIXTURE_SHA256:
            raise ValueError('Offline fixture differs from the reviewed reference')
        if actions[0]['WFWorkflowActionParameters'].get('WFTextActionText') != 'FIXTURE_NO_DEVICE_KEY':
            raise ValueError('Fixture key marker is missing')
        for action in actions:
            if action['WFWorkflowActionIdentifier'].rsplit('.', 1)[-1] in FORBIDDEN_FIXTURE_ACTIONS:
                raise ValueError('Unsafe action in offline fixture')
        if 'https://' in text or 'http://' in text:
            raise ValueError('URL found in offline fixture')
    elif path.name == '暖气语音入口.shortcut':
        if actions[0]['WFWorkflowActionParameters'].get('WFTextActionText') != PLACEHOLDER:
            raise ValueError('The helper credential field is not the public placeholder')
    elif PLACEHOLDER in text:
        raise ValueError('Unexpected credential field in wrapper')
    return len(actions)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, default=WORK/'unsigned')
    parser.add_argument('--out', type=Path, default=WORK/'signed')
    parser.add_argument('--fixtures-only', action='store_true')
    parser.add_argument('--sign', action='store_true',
                        help='Send the validated token-free files to Apple for signing')
    args = parser.parse_args()
    destination = args.out.resolve()
    if destination != WORK.resolve() and WORK.resolve() not in destination.parents:
        parser.error('Signed output must stay under the ignored work/shortcuts directory')
    sources = []
    if not args.fixtures_only:
        sources += [(args.source/name, ROOT/'unsigned'/name, False) for name in NAMES]
    sources.append((ROOT/'fixtures'/FIXTURE, ROOT/'fixtures'/FIXTURE, True))
    checked = [(p, fixture, validate_source(p, reference, fixture))
               for p, reference, fixture in sources]
    if not args.sign:
        print('Validated ' + str(len(checked)) + ' token-free files. Dry run: nothing sent to Apple.')
        return
    if sys.platform != 'darwin' or shutil.which('shortcuts') is None:
        parser.error('Apple shortcuts CLI on macOS is required for signing')
    if args.out.resolve() == (ROOT.parents[1]/'outputs'/'shortcuts').resolve():
        parser.error('Refusing to overwrite accepted outputs/shortcuts artifacts')
    args.out.mkdir(parents=True, exist_ok=True)
    manifest = {}
    for source, fixture, count in checked:
        target_dir = args.out/'fixtures' if fixture else args.out
        target_dir.mkdir(parents=True, exist_ok=True)
        target = target_dir/source.name
        if source.resolve() == target.resolve():
            parser.error('Signed output cannot overwrite the unsigned source')
        subprocess.run(['shortcuts', 'sign', '--mode', 'anyone', '--input', str(source),
                        '--output', str(target)], check=True)
        manifest[str(target.relative_to(args.out))] = {
            'unsigned_sha256': digest(source), 'signed_sha256': digest(target),
            'actions': count, 'offline_fixture': fixture}
        print('Signed ' + source.name)
    (args.out/'signed-manifest.json').write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')


if __name__ == '__main__':
    main()
