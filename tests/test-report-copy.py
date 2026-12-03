from pathlib import Path
import subprocess,tempfile,sys
guard=str(Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);source=p/'source';dest=p/'dest';source.write_bytes(b'first report\n')
 def run():return subprocess.run([guard,'report-copy',str(source),str(dest)],capture_output=True).returncode
 assert run()==0 and dest.read_bytes()==source.read_bytes()
 source.write_bytes(b'new report\n');assert run()==0 and dest.read_bytes()==source.read_bytes()
 saved=dest.read_bytes()
 for bad in [b'',b'\0'*20407,b'a'*526337]:
  source.write_bytes(bad);assert run()!=0 and dest.read_bytes()==saved
 source.write_bytes(b'valid');pending=Path(str(dest)+'.pending');pending.write_bytes(b'interrupted')
 assert run()!=0 and dest.read_bytes()==saved;pending.unlink()
 victim=p/'victim';victim.write_bytes(b'untouched');pending.symlink_to(victim)
 assert run()!=0 and victim.read_bytes()==b'untouched' and dest.read_bytes()==saved;pending.unlink()
 dest.unlink();dest.symlink_to(victim);assert run()!=0 and victim.read_bytes()==b'untouched'
 print('PASS: complete atomic snapshots, failed/zero/oversize report preserves prior copy, pending and destination symlinks refused')
