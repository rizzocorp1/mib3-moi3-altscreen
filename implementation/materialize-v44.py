"""Reproduce V44 from published V36 inputs and explicit playback-only edits."""
from pathlib import Path
import hashlib,json
root=Path(__file__).resolve().parents[1]
recipe=json.loads((root/'implementation/v44-public-patch.json').read_text(encoding='utf-8'))
sha=lambda s:hashlib.sha256(s.encode('utf-8')).hexdigest()
inputs={x['base']:(root/x['base']).read_text(encoding='utf-8') for x in recipe['outputs']}
for row in recipe['outputs']:
 s=inputs[row['base']];assert sha(s)==row['baseSha256'],row['base']
 if row['rename']:s=s.replace('v43','v44').replace('V43','V44')
 for a,b,new in reversed(row['edits']):s=s[:a]+new+s[b:]
 assert sha(s)==row['outputSha256'],row['path']
 p=root/row['path'];p.parent.mkdir(parents=True,exist_ok=True);p.write_text(s,encoding='utf-8',newline='\n')
for row in recipe['extras']:
 assert sha(row['content'])==row['outputSha256'];p=root/row['path'];p.parent.mkdir(parents=True,exist_ok=True);p.write_text(row['content'],encoding='utf-8',newline='\n')
print('Verified V44 playback adaptation:',len(recipe['outputs']),'public inputs,',len(recipe['extras']),'new playback/test/license files')
