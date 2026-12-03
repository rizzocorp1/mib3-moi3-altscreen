"""Prove first-DT_NEEDED interposition against an imported two-pointer C ABI."""
from pathlib import Path
import subprocess,tempfile,sys
handler=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as t:
 p=Path(t)
 (p/'original.c').write_text('int iAp2AppStartRouteGuidance(const void*a,const void*b){(void)a;(void)b;return 42;}\nint iAp2AppStopRouteGuidance(const void*a,const void*b){(void)a;(void)b;return 19;}\n')
 (p/'main.c').write_text('#include <assert.h>\nint iAp2AppStartRouteGuidance(const void*,const void*);\nint iAp2AppStopRouteGuidance(const void*,const void*);\nint main(void){int a,b;assert(iAp2AppStartRouteGuidance(&a,&b)==0);assert(iAp2AppStartRouteGuidance(0,&b)==42);assert(iAp2AppStopRouteGuidance(&a,&b)==19);return 0;}\n')
 subprocess.run(['gcc','-shared','-fPIC',str(p/'original.c'),'-o',str(p/'original.so')],check=True)
 subprocess.run(['gcc',str(p/'main.c'),'-Wl,--no-as-needed',str(handler),str(p/'original.so'),'-Wl,-rpath,'+str(p),'-o',str(p/'probe')],check=True)
 subprocess.run([str(p/'probe')],check=True,capture_output=True)
 print('PASS: actual shared-library loader intercepts imported StartRouteGuidance; native invalid-input and StopRouteGuidance paths preserved')
