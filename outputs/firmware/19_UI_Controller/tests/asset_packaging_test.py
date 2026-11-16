from pathlib import Path
import re,json,gzip,hashlib
root=Path(__file__).resolve().parents[1]
source=(root/'web_page.h').read_text();packed=(root/'web_page_packed.h').read_text();header=(root/'web_assets.h').read_text()
record=json.loads((root/'ui-asset-manifest.json').read_text());manifest=record['assets'];version='/assets/v16/'
assert hashlib.sha256(source.encode()).hexdigest()==record['canonical_page_sha256']
css=re.search(r'<style>([\s\S]*?)</style>',source).group(1)
script=re.search(r'<script>([\s\S]*?)</script>',source).group(1)
bootstrap="const token='{{TOKEN}}',session='{{SESSION}}';"
assert script.count(bootstrap)==1 and bootstrap in packed
assert gzip.decompress((root/'assets/ui.css.gz').read_bytes()).decode()==css.replace('/assets/',version)
assert gzip.decompress((root/'assets/ui.js.gz').read_bytes()).decode()==script.replace(bootstrap,'').replace('/assets/',version)
assert '{{TOKEN}}' not in gzip.decompress((root/'assets/ui.js.gz').read_bytes()).decode()
assert 'FPSTR(PAGE)' in (root/'main.cpp').read_text() and '#include "web_page_packed.h"' in (root/'main.cpp').read_text()
for path in re.findall(r'(?:src|href)="(/assets/[^"\s]+)"',packed):
 assert path.startswith(version),path
 assert path[len(version):] in manifest,path
for path in re.findall(r"url\(['\"]?(/assets/[^)'\"]+)",gzip.decompress((root/'assets/ui.css.gz').read_bytes()).decode()):
 assert path.startswith(version) and path[len(version):] in manifest,path
arrays={int(i):bytes(int(x) for x in values.split(',') if x.strip()) for i,values in re.findall(r'ui_asset_(\d+)\[\] PROGMEM=\{([\s\S]*?)\};',header)}
for name,m in manifest.items():
 path=root/'assets'/(name+'.gz' if m['gzip'] else name);data=path.read_bytes()
 assert len(data)==m['bytes'] and hashlib.sha256(data).hexdigest()==m['sha256']
 raw=gzip.decompress(data) if m['gzip'] else data
 assert hashlib.sha256(raw).hexdigest()==m['source_sha256']
 block=re.search(re.escape('if(uri=="'+m['path']+'")')+r'\{([\s\S]*?)return true;',header).group(1)
 i=int(re.search(r'sizeof ui_asset_(\d+)',block).group(1));assert arrays[i]==data
 assert ('"Content-Encoding","gzip"' in block)==m['gzip']
assert record['packed_html_bytes']<26000
assert record['total_wire_asset_bytes']<100000
print('UI packaging: canonical JS/CSS equivalence, all offline routes and embedded gzip bytes verified;',len(manifest),'assets')
