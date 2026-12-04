"""Reproduce the V36 test tree from the already-public V35 source.
The public recipe exposes only the versioning edits, factory-marker delta and
synthetic tests; no new crypto implementation, firmware or vehicle data.
Every input and generated output is SHA256 checked before compilation.
"""
from pathlib import Path
import hashlib,json
root=Path(__file__).resolve().parents[1]
recipe=json.loads((root/'implementation/v36-public-patch.json').read_text(encoding='utf-8'))
digest=lambda b:hashlib.sha256(b).hexdigest()
def path(name):
 p=(root/name).resolve();assert p.is_relative_to(root) and not p.is_symlink();return p
# Snapshot inputs before overwriting shared paths, including the main handler.
inputs={entry['base']:path(entry['base']).read_bytes() for entry in recipe['outputs']}
pending={}
for entry in recipe['outputs']:
 original=inputs[entry['base']];assert digest(original)==entry['baseSha256'],entry['base']
 text=original.decode('utf-8')
 if entry['kind']=='rename':text=text.replace('v35','v36').replace('V35','V36')
 for start,end,replacement in reversed(entry['edits']):
  assert 0<=start<=end<=len(text);text=text[:start]+replacement+text[end:]
 data=text.encode('utf-8');assert digest(data)==entry['outputSha256'],entry['path'];pending[entry['path']]=data
for entry in recipe['extras']:
 data=entry['content'].encode('utf-8');assert digest(data)==entry['outputSha256'];pending[entry['path']]=data
for name,data in pending.items():
 p=path(name);p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
(root/'.v36-generated-source.json').write_text(json.dumps({name:digest(data) for name,data in pending.items()},indent=2),encoding='utf-8')
print('Verified',len(inputs),'already-public inputs and',len(pending),'generated V36 source/test files')
