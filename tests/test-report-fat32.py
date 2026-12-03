"""Real FAT32 replacement: inspect both allocation tables and file data after
each helper return while the volume is still mounted. Synthetic inputs only."""
from pathlib import Path
import sys,os,struct,subprocess,tempfile
guard=str(Path(sys.argv[1]).resolve())
def call(*args):return subprocess.run(args,check=True,capture_output=True,text=True)
assert os.geteuid()==0
def verify(image,expected):
 with image.open('rb',buffering=0) as f:
  boot=f.read(512);u16=lambda o:struct.unpack_from('<H',boot,o)[0];u32=lambda o:struct.unpack_from('<I',boot,o)[0]
  bps=u16(11);spc=boot[13];reserved=u16(14);copies=boot[16];fat_sectors=u32(36);root=u32(44)
  assert bps==512 and copies==2 and fat_sectors
  f.seek(reserved*bps);fat=f.read(fat_sectors*bps);other=f.read(fat_sectors*bps);assert fat==other
  data_sector=reserved+copies*fat_sectors;cluster_size=bps*spc
  def chain(start):
   blocks=[];seen=set();c=start
   while 2<=c<0xffffff0:
    assert c not in seen and len(seen)<128 and c*4+4<=len(fat);seen.add(c)
    f.seek((data_sector+(c-2)*spc)*bps);blocks.append(f.read(cluster_size))
    c=struct.unpack_from('<I',fat,c*4)[0]&0xfffffff
   assert c>=0xffffff8,'file/directory chain must terminate, never name free clusters'
   return b''.join(blocks)
  directory=chain(root);parts={};found={}
  for i in range(0,len(directory),32):
   e=directory[i:i+32]
   if not e[0]:break
   if e[0]==0xe5:parts={};continue
   if e[11]==15:parts[e[0]&31]=(e[1:11]+e[14:26]+e[28:32]).decode('utf-16-le');continue
   name=''.join(parts[k] for k in sorted(parts)).split('\0')[0].replace('\uffff','') if parts else ''
   parts={}
   if name not in expected:continue
   start=(struct.unpack_from('<H',e,20)[0]<<16)|struct.unpack_from('<H',e,26)[0];size=struct.unpack_from('<I',e,28)[0]
   found[name]=chain(start)[:size]
  assert found==expected
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);image=p/'fat.img';mount=p/'usb';mount.mkdir();source=p/'source'
 with image.open('wb') as f:f.truncate(64*1024*1024)
 call('mkfs.fat','-F','32',str(image));call('mount','-o','loop',str(image),str(mount))
 try:
  expected={}
  for i in range(12):
   for suffix in ['boot-status.txt','handler.log','startup.log']:
    name='managed-v35-'+suffix;payload=(f'synthetic report generation={i} kind={suffix}\n'.encode()* (100+i*40))
    source.write_bytes(payload);call(guard,'report-copy',str(source),str(mount/name));expected[name]=payload
   verify(image,expected)
  print('PASS:36 atomic report replacements on mounted FAT32; both FATs, long names, allocation chains and payloads coherent before unmount')
 finally:call('umount',str(mount))
