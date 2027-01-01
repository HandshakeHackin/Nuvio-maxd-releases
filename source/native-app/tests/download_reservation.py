"""Regress the reporter's launch-allocation metadata, not just the image size."""
import ast,json,re
from pathlib import Path
r=Path(__file__).resolve().parents[1]
params=[json.loads((r/'app/sce_sys/param.json').read_text()),
        json.loads((r.parents[1]/'sce_sys/param.json').read_text())]
for p in params:
    assert p['downloadDataSize']==512
    assert p['contentVersion']=='07.001.020'
tree=ast.parse((r/'tools/build_info.py').read_text())
node=next(n.value for n in tree.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='info' for t in n.targets))
info={ast.literal_eval(k):ast.literal_eval(v) for k,v in zip(node.keys,node.values) if isinstance(k,ast.Constant) and k.value in ('appStorageCapacity','downloadReservation')}
assert info['appStorageCapacity']['declaredMiB']==512
assert info['downloadReservation']['profileQuotaAllocatesStorage'] is False
assert info['downloadReservation']['automaticResize'] is False
assert info['downloadReservation']['hardwareVerified'] is False
adapter=(r/'gl/download_app_storage.cpp').read_text()
assert not re.search(r'sceAppContent(?:DownloadData(?:Format|Expand|Mount|Unmount)|TemporaryDataFormat)',adapter)
print('Launch reservation: both package metadata copies request 512 MiB; quota cannot allocate/resize/format storage')
