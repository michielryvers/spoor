"""Bundle the station picker offline for Pebble, and make the browser demo."""
from pathlib import Path
import json
import sys
from zipfile import ZipFile

root = Path(__file__).parent
stations = json.loads((root / 'stations.json').read_text())
html = (root / 'src/config.template.html').read_text()
html = html.replace('/*STATIONS*/[]', json.dumps(stations, ensure_ascii=False).replace('<', '\\u003c'))
(root / 'config.html').write_text(html)
(root / 'mobile').mkdir(exist_ok=True)
(root / 'mobile/index.html').write_text(html.replace('const demo=false;', 'const demo=true;'))
if '--publish' in sys.argv:
    temp=root/'build/spoor-release.pbw'
    with ZipFile(root/'build/spoor.pbw') as bundle, ZipFile(temp,'w') as release:
        if bundle.read('config.html')!=html.encode():
            raise SystemExit('Rebuild with pebble build before publishing')
        for item in bundle.infolist():
            if not item.filename.endswith('.map'):
                release.writestr(item,bundle.read(item))
    temp.replace(root/'mobile/spoor.pbw')
