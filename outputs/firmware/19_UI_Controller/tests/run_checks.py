#!/usr/bin/env python3
"""Run offline checks. No serial, network, credentials, or hardware operations."""
from pathlib import Path
import argparse
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--blynk',type=Path,default=root.parent/'.dependencies/Blynk-1.4.0/src',help='Blynk 1.4.0 src directory')
args=parser.parse_args()
if not (args.blynk/'Blynk/BlynkParam.h').is_file():
    parser.error('Blynk 1.4.0 src directory not found; pass --blynk')
with tempfile.TemporaryDirectory(prefix='esp32-v12-checks-') as td:
    for name in ('control_test','batch_control_test','confirmed_profile_test','request_test','voice_command_test','temperature_rules_test','auto_resume_test','integration_test','temperature_test','temperature_history_test','cloud_buffer_test'):
        binary=Path(td)/name
        command=['c++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-pthread']
        if name=='cloud_buffer_test':command+=['-I',str(args.blynk)]
        subprocess.run(command+[str(root/'tests'/f'{name}.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
    subprocess.run(['python3',str(root/'tests/main_flow_test.py')],check=True)
    subprocess.run(['python3',str(root/'tests/temperature_settings_flow_test.py')],check=True)
    subprocess.run(['python3',str(root/'tests/history_flow_test.py')],check=True)
    subprocess.run(['python3',str(root/'tests/asset_packaging_test.py')],check=True)
    subprocess.run(['node',str(root/'tests/page_behavior_test.mjs')],check=True,cwd=root)
print('All offline checks passed. No device or cloud actions were sent.')
