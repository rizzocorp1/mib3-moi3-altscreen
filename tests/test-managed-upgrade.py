from pathlib import Path
import os,sys,subprocess,tempfile,shutil,socket
from managed_fixture import digest,render
assert os.geteuid()==0 and os.stat('/proc/self/ns/mnt').st_ino!=os.stat('/proc/1/ns/mnt').st_ino
assert os.stat('/proc/self/ns/net').st_ino!=os.stat('/proc/1/ns/net').st_ino
subprocess.run(['ip','link','set','lo','up'],check=True)
guard31,guard32,templates=map(lambda x:Path(x).resolve(),sys.argv[1:4])
def call(*a,**k):return subprocess.run(a,check=True,capture_output=True,text=True,**k)
def meta(p):return (p.stat().st_uid,p.stat().st_gid,p.stat().st_mode&0o7777,{n:os.getxattr(p,n) for n in os.listxattr(p)})
for scenario in ['success','corrupt-new-library','corrupt-prior-helper','unknown-startup','unknown-executable','missing-old-backup','new-stage-conflict','updater-unit-absent','updater-residue','updater-stop-denied']:
 with tempfile.TemporaryDirectory() as tmp:
  root=Path(tmp);base=root/'lge/app_rw/smartlink/carplay';base.mkdir(parents=True);data=root/'data/lge/smartlink/carplay';data.mkdir(parents=True);(root/'run').mkdir();(root/'etc').mkdir();(root/'etc/os-release').write_text('fixture-os')
  (base/'carplay.sh').write_text('#!/bin/sh\nexit 0\n');(base/'carplay.sh').chmod(0o755);os.setxattr(base/'carplay.sh','user.original',b'factory-startup');(base/'carplay').write_text('original binary');(base/'carplay').chmod(0o755);os.setxattr(base/'carplay','user.original',b'factory-executable');original_start=(base/'carplay.sh').read_bytes();original_binary=(base/'carplay').read_bytes();original_meta=meta(base/'carplay.sh');binary_meta=meta(base/'carplay')
  (root/'lge/app_rw/lib64').mkdir(parents=True);(root/'lge/app_rw/lib64/libAirPlay.so').write_text('lib-reference');(root/'lge/app_rw/lib64/libiAP2AppFramework-3.0.so').write_text('guidance framework')
  usb=root/'tmp/USB/PORT1/PART1';payload=usb/'payload';payload.mkdir(parents=True);(usb/'ALTSCREEN_MANAGED_INSTALL.txt').write_text('INSTALL')
  tools=root/'tools';tools.mkdir();(root/'native-active').write_text('yes')
  mock=r'''#!/usr/bin/python3
from pathlib import Path
import sys,socket,os
r=Path(ROOT);a=sys.argv[1:];unit=a[-1];version='v31' if 'v31' in unit else 'v33';flag=r/(version+'-active')
if a[0]=='show':
 print('LoadState='+('loaded' if os.environ.get('SCENARIO')=='updater-stop-denied' or flag.exists() else 'not-found'));sys.exit(0)
if a[0]=='stop' and 'managed' in unit and os.environ.get('SCENARIO','').startswith('updater-') and not flag.exists():sys.exit(5)
if a[0]=='is-active':sys.exit(0 if (flag if 'managed' in unit else r/'native-active').exists() else 3)
if a[0]=='stop' and 'managed' in unit:flag.unlink(missing_ok=True)
if a[0]=='start' and 'managed' in unit:flag.write_text('active');(r/'run'/('moi3-altscreen-map-'+version)/'ready').write_text('READY')
if a[0]=='start' and unit=='multi-display.service':
 if os.environ.get('SCENARIO','').startswith('updater-') and not (r/'native-active').exists():(r/'unsafe-start').write_text('updater native start');sys.exit(1)
 s=socket.socket(socket.AF_INET6,socket.SOCK_DGRAM)
 try:s.bind(('::',42989))
 except OSError:(r/'unsafe-start').write_text('bad');sys.exit(1)
 s.close();(r/'native-active').write_text('yes')
'''.replace('ROOT',repr(str(root)))
  (tools/'systemctl').write_text(mock);(tools/'systemctl').chmod(0o755);env=dict(os.environ,SCENARIO=scenario,PATH=str(tools)+':'+os.environ['PATH'])
  def prepare(version,guard):
   for p in payload.iterdir():
    if p.is_file():p.unlink()
   shutil.copyfile(guard,payload/'file-guard');(payload/'carplay-managed').write_text('patched-'+version);(payload/'altscreen_handler.so').write_text('library-'+version);(payload/'factory-carplay.sh').write_bytes(original_start);(payload/'factory-carplay').write_bytes(original_binary)
   values={'GUIDANCE_FRAMEWORK_SHA':digest(root/'lge/app_rw/lib64/libiAP2AppFramework-3.0.so'),'ROOT':str(root),'MODE':'install','OS_SHA':digest(root/'etc/os-release'),'STARTUP_SHA':__import__('hashlib').sha256(original_start).hexdigest(),'CARPLAY_SHA':__import__('hashlib').sha256(original_binary).hexdigest(),'GUARD_SHA':digest(guard),'PATCH_SHA':digest(payload/'carplay-managed'),'HANDLER_SHA':digest(payload/'altscreen_handler.so')}
   ctl=templates/('managed-'+version+'-controller.sh.in');boot=templates/('managed-'+version+'-boot.sh.in')
   (payload/'managed-controller.sh').write_text(render(ctl.read_text(),values));values['CONTROLLER_SHA']=digest(payload/'managed-controller.sh');(payload/'managed-boot.sh').write_text(render(boot.read_text(),values));values['BOOT_SHA']=digest(payload/'managed-boot.sh')
   return values
  old_stage=base/'.moi3-altscreen-managed-v31';new_stage=base/'.moi3-altscreen-managed-v33'
  try:
   old=prepare('v31',guard31);entry=root/'old-install';entry.write_text(render((templates/'managed-v31-entry.sh.in').read_text(),old));call('sh',entry,env=env);assert (old_stage/'ENABLED').exists();call('sh',payload/'managed-boot.sh',env=env);assert digest(base/'carplay')==old['PATCH_SHA']
   new=prepare('v33',guard32);(payload/'managed-install.sh').write_text(render((templates/'managed-v33-entry.sh.in').read_text(),new));prior=render((templates/'managed-v31-entry.sh.in').read_text(),dict(old,MODE='restore')).replace('restore) MARKER=ALTSCREEN_MANAGED_RESTORE.txt','restore) MARKER=ALTSCREEN_MANAGED_INSTALL.txt').replace('$USB/payload/file-guard','$USB/payload/v31-file-guard');old_stop="  systemctl stop moi3-altscreen-managed-v31.service || { echo 'RESTORE PENDING: stock startup restored; controller stop failed; reboot before retry';return 1; }";fixed_stop=render((templates/'managed-stop-absent.sh.in').read_text().rstrip().replace('@VERSION@','v31'),old);assert old_stop in prior;prior=prior.replace(old_stop,fixed_stop);native_start=prior.index('  if ! systemctl is-active --quiet multi-display.service;then');native_end=prior.index('  # Remove only exact installed code.',native_start);prior=prior[:native_start]+(templates/'managed-native-start.sh.in').read_text().rstrip()+'\n'+prior[native_end:];(payload/'restore-v31-for-upgrade.sh').write_text(prior);shutil.copyfile(guard31,payload/'v31-file-guard')
   check_paths=[str(p.relative_to(usb)) for p in payload.iterdir() if p.is_file()]+['ALTSCREEN_MANAGED_INSTALL.txt'];checks='\n'.join(n+'|'+digest(usb/n) for n in check_paths);wrapper=root/'upgrade';wrapper.write_text(render((templates/'managed-v33-upgrade.sh.in').read_text(),dict(new,PAYLOAD_CHECKS=checks)));call('sh','-n',wrapper)
   if scenario=='corrupt-new-library':(payload/'altscreen_handler.so').write_text('corrupt')
   if scenario=='corrupt-prior-helper':(payload/'v31-file-guard').write_text('corrupt')
   if scenario=='unknown-startup':(base/'carplay.sh').write_text('unrecognized startup')
   if scenario=='unknown-executable':(base/'carplay').write_text('unrecognized executable')
   if scenario=='missing-old-backup':(old_stage/'factory-carplay.sh').unlink()
   if scenario=='new-stage-conflict':new_stage.mkdir()
   if scenario.startswith('updater-'):
    call('/usr/bin/umount',base/'carplay');shutil.rmtree(root/'run');(root/'run').mkdir();(root/'v31-active').unlink();(base/'carplay.sh').write_bytes(original_start);(old_stage/'ENABLED').unlink();(root/'native-active').unlink()
    if scenario=='updater-residue':(root/'run/moi3-altscreen-map-v31').mkdir()
   call('sh',wrapper,env=env);report=(usb/'managed-v33-upgrade.txt').read_text()
   if scenario not in ('success','updater-unit-absent'):
    assert 'FAILED/PENDING' in report
    if scenario=='unknown-startup':assert (base/'carplay.sh').read_text()=='unrecognized startup'
    elif scenario=='unknown-executable':assert (base/'carplay').read_text()=='unrecognized executable'
    elif scenario in ('new-stage-conflict','updater-residue','updater-stop-denied'):assert (base/'carplay.sh').read_bytes()==original_start and (base/'carplay').read_bytes()==original_binary
    else:assert digest(base/'carplay.sh')==old['BOOT_SHA'] and digest(base/'carplay')==old['PATCH_SHA']
    print('PASS: upgrade '+scenario+' refuses safely without arming incomplete V33');continue
   assert 'OPERATION COMPLETE' in report and not old_stage.exists() and (new_stage/'ENABLED').exists();assert digest(base/'carplay.sh')==new['BOOT_SHA'] and (base/'carplay').read_bytes()==original_binary;assert meta(base/'carplay.sh')==original_meta
   assert list(base.glob('.moi3-altscreen-managed-v31-backup-*'));assert (usb/'managed-v31-stock-backup/factory-carplay').read_bytes()==original_binary and (usb/'managed-v33-stock-backup/factory-carplay').read_bytes()==original_binary
   (root/'native-active').write_text('normal boot factory sender')
   call('sh',payload/'managed-boot.sh',env=env);assert digest(base/'carplay')==new['PATCH_SHA']
   (usb/'ALTSCREEN_MANAGED_INSTALL.txt').unlink();(usb/'ALTSCREEN_MANAGED_RESTORE.txt').write_text('RESTORE');restore=root/'new-restore';restore.write_text(render((templates/'managed-v33-entry.sh.in').read_text(),dict(new,MODE='restore')));call('sh',restore,env=env)
   assert 'OPERATION COMPLETE' in (usb/'managed-v33-setup.txt').read_text();assert (base/'carplay.sh').read_bytes()==original_start and (base/'carplay').read_bytes()==original_binary and meta(base/'carplay.sh')==original_meta and meta(base/'carplay')==binary_meta;assert not new_stage.exists() and not (root/'unsafe-start').exists()
   print('PASS: actual V31 install/bind -> V31 stock return -> V33 install/bind -> V33 stock return; exact originals/metadata and both offline backups retained')
  finally:subprocess.run(['/usr/bin/umount',str(base/'carplay')],capture_output=True)
