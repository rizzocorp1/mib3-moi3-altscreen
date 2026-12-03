param(
    [Parameter(Mandatory=$true)][string]$Container,
    [Parameter(Mandatory=$true)][string]$Sysroot,
    [Parameter(Mandatory=$true)][string]$HandlerSource,
    [Parameter(Mandatory=$true)][string]$Zig,
    [Parameter(Mandatory=$true)][string]$Python,
    [Parameter(Mandatory=$true)][string]$Inspector,
    
    [Parameter(Mandatory=$true)][string]$PriorPackages,
    [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$utf8=[Text.UTF8Encoding]::new($false)
function Digest([byte[]]$Bytes) { [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Bytes)).ToLowerInvariant() }
function File-Digest([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant() }
$containerPath=(Resolve-Path -LiteralPath $Container).Path
if ((File-Digest $containerPath) -ne '763a85698771ef2bb69fb29eb6a1e8b0a32b063aee1910194865f70ea6c1005d') {throw 'Unexpected engineering source container'}
$sysrootPath=(Resolve-Path -LiteralPath $Sysroot).Path
$factoryBinary=Join-Path $sysrootPath 'lge/app_rw/smartlink/carplay/carplay'
$factoryScript=Join-Path $sysrootPath 'lge/app_rw/smartlink/carplay/carplay.sh'
$osRelease=Join-Path $sysrootPath 'etc/os-release'
$expected=@{
    CARPLAY_SHA='d9c06c9f0aff2a098ec9da09a63d4339de40e4f57e7f46a173706ccd04d15e2b'
    STARTUP_SHA='aca72269589a14c38ceef28bd8d1a316964b7baf3490365ea2b85ea2528c7325'
    OS_SHA='97d0b16193a2ef43a0e10138127e05376644ec36be4d199b9c059032eee89284'
}
if ((File-Digest $factoryBinary) -ne $expected.CARPLAY_SHA -or (File-Digest $factoryScript) -ne $expected.STARTUP_SHA -or (File-Digest $osRelease) -ne $expected.OS_SHA) {throw 'Factory baseline differs from the confirmed vehicle probe'}
$outputPath=[IO.Path]::GetFullPath($Output)
if (Test-Path -LiteralPath $outputPath) {throw 'Output exists; do not overwrite a reviewed package'}
$work=Join-Path (Split-Path -Parent $outputPath) ('oneshot-build-'+[Guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $work
$recovery=Join-Path $PSScriptRoot '../firmware-audit/v33-baseline-diagnostics/recovery'
$guardSource=(Resolve-Path -LiteralPath (Join-Path $recovery 'file-guard-v33.c')).Path
$guard=Join-Path $work 'file-guard'
$handler=Join-Path $work 'altscreen_handler.so'
$patched=Join-Path $work 'carplay-managed'
& (Join-Path $PSScriptRoot 'build-target-windows.ps1') -Zig $Zig -Source $HandlerSource -Sysroot $Sysroot -Inspector $Inspector -Output $handler
if ($LASTEXITCODE -ne 0) {throw 'Handler build failed'}
$probeInfo=& node $Inspector $handler | ConvertFrom-Json
$mapExports=@('AES_CBCFrame_Init','AirPlayCopyServerInfo','AirPlayReceiverSessionSetHomeKitSecurityContext','AirPlayReceiverSessionSetSecurityInfo','AirPlayReceiverSessionSetup','AirPlayReceiverSessionTearDown','ScreenStreamCreate','ScreenStreamSetWidthHeight','ScreenStreamStop')
if ((@($probeInfo.exports.name | Sort-Object) -join ',') -cne (($mapExports | Sort-Object) -join ',')) {throw 'Unexpected map handler exports'}
& $Zig cc -target aarch64-linux-musl -static -O2 -Wall -Wextra -Werror -fno-sanitize=all $guardSource -o $guard
if ($LASTEXITCODE -ne 0) {throw 'Metadata helper build failed'}
$guardInfo=& node $Inspector $guard | ConvertFrom-Json
if ($LASTEXITCODE -ne 0 -or $guardInfo.architecture -ne 'AArch64' -or @($guardInfo.needed).Count -ne 0) {throw 'Helper is not standalone AArch64'}

$dependency='/lge/app_rw/smartlink/carplay/.moi3-altscreen-managed-v33/altscreen_handler.so'
$patchInfo=& $Python (Join-Path $PSScriptRoot 'add-handler-dependency.py') $factoryBinary $patched $dependency | ConvertFrom-Json
if($LASTEXITCODE -ne 0 -or $patchInfo.sourceSha256 -ne $expected.CARPLAY_SHA){throw 'Executable-copy preparation failed'}
$copyInfo=& node $Inspector $patched | ConvertFrom-Json
if($LASTEXITCODE -ne 0 -or $copyInfo.needed[0] -cne $dependency){throw 'Unexpected executable dependencies'}
$expected.GUARD_SHA=File-Digest $guard
$expected.HANDLER_SHA=File-Digest $handler
$expected.PATCH_SHA=File-Digest $patched
function Render([string]$Name,[hashtable]$Values){
 $text=[IO.File]::ReadAllText((Join-Path $recovery $Name)).Replace("`r`n","`n").Replace('@ROOT@','')
 foreach($key in $Values.Keys){$text=$text.Replace("@$key@",[string]$Values[$key])}
 if($text -match '@[A-Z_]+@'){throw "Unrendered token: $Name"}
 return ,$utf8.GetBytes($text)
}
$controller=Render 'managed-v33-controller.sh.in' $expected
$expected.CONTROLLER_SHA=Digest $controller
$boot=Render 'managed-v33-boot.sh.in' $expected
$expected.BOOT_SHA=Digest $boot
$priorPath=(Resolve-Path -LiteralPath $PriorPackages).Path
$priorInstall=Join-Path $priorPath 'INSTALL_ALTSCREEN'
$priorRestore=Join-Path $priorPath 'RESTORE_STOCK'
$priorManifest=Get-Content -LiteralPath (Join-Path $priorInstall 'build-manifest.json') -Raw | ConvertFrom-Json
$priorRestoreManifest=Get-Content -LiteralPath (Join-Path $priorRestore 'build-manifest.json') -Raw | ConvertFrom-Json
if($priorManifest.format -ne 'moi3-altscreen-managed-v31' -or $priorRestoreManifest.operation -ne 'restore'){throw 'Expected matched V31 source packages'}
foreach($property in $priorManifest.factoryHashes.psobject.Properties){if($property.Name -ne 'MODE' -and $priorRestoreManifest.factoryHashes.($property.Name) -cne $property.Value){throw 'Prior install/restore baselines differ'}}
foreach($dir in @($priorInstall,$priorRestore)){
 $m=Get-Content -LiteralPath (Join-Path $dir 'build-manifest.json') -Raw|ConvertFrom-Json
 foreach($property in $m.files.psobject.Properties){if((File-Digest (Join-Path $dir $property.Name)) -cne $property.Value){throw 'Prior package payload changed'}}
}
$priorGuard=[IO.File]::ReadAllBytes((Join-Path $priorInstall 'payload/file-guard'))
$priorEntry=[IO.File]::ReadAllText((Join-Path $priorRestore 'fix_hw_partnumber.sh')).Replace("`r`n","`n")
$priorEntry=$priorEntry.Replace('restore) MARKER=ALTSCREEN_MANAGED_RESTORE.txt','restore) MARKER=ALTSCREEN_MANAGED_INSTALL.txt').Replace('$USB/payload/file-guard','$USB/payload/v31-file-guard')
$oldStop="  systemctl stop moi3-altscreen-managed-v31.service || { echo 'RESTORE PENDING: stock startup restored; controller stop failed; reboot before retry';return 1; }"
$absentStop=[IO.File]::ReadAllText((Join-Path $recovery 'managed-stop-absent.sh.in')).Replace("`r`n","`n").TrimEnd().Replace('@VERSION@','v31')
foreach($key in $priorManifest.factoryHashes.psobject.Properties){$absentStop=$absentStop.Replace("@$($key.Name)@",[string]$key.Value)}
if(!$priorEntry.Contains($oldStop)){throw 'Prior stop sequence differs; no blind patch permitted'}
$priorEntry=$priorEntry.Replace($oldStop,$absentStop)
$oldNative=@'
  if ! systemctl is-active --quiet multi-display.service;then
   "$GUARD" port-free || { echo 'RESTORE PENDING: output port still busy';return 1; }
   systemctl start multi-display.service || { echo 'RESTORE PENDING: factory sender start failed';return 1; }
  fi
  systemctl is-active --quiet multi-display.service || return 1
'@
$oldNative=$oldNative.Replace("`r`n","`n").TrimEnd()
$newNative=[IO.File]::ReadAllText((Join-Path $recovery 'managed-native-start.sh.in')).Replace("`r`n","`n").TrimEnd()
if(!$priorEntry.Contains($oldNative)){throw 'Prior native restart sequence differs; no blind patch'}
$priorEntry=$priorEntry.Replace($oldNative,$newNative)
$priorEntryBytes=$utf8.GetBytes($priorEntry)
$null=New-Item -ItemType Directory -Path $outputPath
$sourceHashes=[ordered]@{}
foreach($item in @((Get-ChildItem -LiteralPath (Split-Path $HandlerSource) -File), (Get-Item -LiteralPath $guardSource), (Get-Item -LiteralPath (Join-Path $recovery 'file-guard.c')), (Get-Item -LiteralPath (Join-Path $recovery 'resource-audit-v17.h')), (Get-Item -LiteralPath (Join-Path $recovery 'video-export-v16.h')), (Get-ChildItem -LiteralPath $recovery -Filter 'managed-v33-*.sh.in'), (Get-Item -LiteralPath (Join-Path $recovery 'managed-stop-absent.sh.in')), (Get-Item -LiteralPath (Join-Path $recovery 'managed-native-start.sh.in')), (Get-Item -LiteralPath (Join-Path $PSScriptRoot 'add-handler-dependency.py'))) | ForEach-Object {$_}){
 if($item.Extension -in '.c','.h','.in','.py'){$sourceHashes[$item.Name]=File-Digest $item.FullName}
}
foreach($mode in @('install','restore')){
 $label=if($mode -eq 'install'){'INSTALL_ALTSCREEN'}else{'RESTORE_STOCK'}
 $expected.MODE=$mode
 $files=[ordered]@{
  'fix_hw_partnumber.sh'=(Render 'managed-v33-entry.sh.in' $expected)
  'payload/file-guard'=[IO.File]::ReadAllBytes($guard)
  'payload/factory-carplay.sh'=[IO.File]::ReadAllBytes($factoryScript)
  'payload/factory-carplay'=[IO.File]::ReadAllBytes($factoryBinary)
 }
 if($mode -eq 'install'){
  $files['payload/managed-install.sh']=$files['fix_hw_partnumber.sh']
  $files.Remove('fix_hw_partnumber.sh')
  $files['payload/v31-file-guard']=$priorGuard
  $files['payload/restore-v31-for-upgrade.sh']=$priorEntryBytes
  $files['payload/carplay-managed']=[IO.File]::ReadAllBytes($patched)
  $files['payload/altscreen_handler.so']=[IO.File]::ReadAllBytes($handler)
  $files['payload/managed-controller.sh']=$controller
  $files['payload/managed-boot.sh']=$boot
 }
 $marker=if($mode -eq 'install'){'ALTSCREEN_MANAGED_INSTALL.txt'}else{'ALTSCREEN_MANAGED_RESTORE.txt'}
 $files[$marker]=$utf8.GetBytes($label+"`n")
 $instructions=@"
V33 $label - MOI3 LG 0841 only. Private vehicle package; do not publish.

Copy the CONTENTS of this folder to the USB root. Use exactly one operation
marker, never both install and restore. Keep managed-v33-stock-backup safe.
Select only MIB3OI_POST_SCRIPT in the engineering update; complete Resume and
return to normal mode. Keep USB connected through the update's reboot.

INSTALL: A matching V31 installation or a stock0841 system is required. Keep the phone disconnected (including wireless CarPlay) during the update. This package first returns a recognized V31 installation to stock, then installs V33. Disconnect CarPlay before starting. It verifies firmware and originals, saves factory bytes
and metadata on the unit and USB, and enables persistent startup. Reboot
normally to activate; the USB is not required afterward. Check the USB
managed-v33-setup.txt for OPERATION COMPLETE. Validate a second normal boot.
RESTORE: Use this set via the same update process. It disables autostart,
restores the saved factory startup and unmounts our own verified RAM copy.
Complete the update and normal reboot, then verify factory maps, CarPlay and
factory turn-by-turn. Unknown or changed files are preserved; a pending/error
report requires inspection. Verified factory backups remain inactive.

A 12-second renewable RAM permission and independent 20-second watchdog
protect encoder ownership. No ten-minute test cutoff. Diagnostics are bounded
512 KiB per log. No continuous video capture or packet-audit process is added.
V33 restores V31 playback policy with focused failure/startup diagnostics only.
Safe area x464,y56,width352,height368; showETA=yes. V31 video rate, burst,
75ms send deadline,100ms presentation lead and guidance behavior are unchanged.
There is NO V32 timing-rebase or route-guidance subscription hook in this build.
Factory phone guidance remains enabled. Zoom/OK continue to operate the native
map; no adaptive safe-area change is included. Startup metadata is capped64KiB;
event log512KiB. This is a baseline recovery/diagnostic build, not a Waze fix.
The known V31 stage is cleaned up before reinstalling. An absent runtime unit
is accepted only when systemd reports not-found, RAM/unit paths are absent,
and exact factory executable bytes are verified. Unexpected failures abort.
Test Waze as the first app at connection; keep USB for logs and return it after
normal driving. Preserve reports and versioned stock backups.

RESTORATION SCOPE: This removes our managed map integration. It is NOT a full
vehicle/firmware image backup. The signed engineering trigger's previously
accepted four speech-data resets occur before our scripts and are not covered
by the saved originals. Uninstall before changing the factory firmware.
V33 preserves V31 playback semantics; new recovery handling and diagnostics require vehicle confirmation.
A matched V33 RESTORE_STOCK package is provided; V31 backups remain archived.
If any priority behavior regresses, use the matching stock-return package.
Keep USB through updater reboot/Resume and return to normal mode before testing.
Do not run a full firmware update; select only MIB3OI_POST_SCRIPT.
"@
 if($mode -eq 'install'){
  $checks=@();foreach($name in $files.Keys){$checks+=($name+'|'+(Digest $files[$name]))}
  $expected.PAYLOAD_CHECKS=$checks -join "`n"
  $files['fix_hw_partnumber.sh']=Render 'managed-v33-upgrade.sh.in' $expected
  $expected.Remove('PAYLOAD_CHECKS')
 }
 $files['READ-ME-FIRST.txt']=$utf8.GetBytes($instructions.Replace("`r`n","`n"))
 $hashes=[ordered]@{};foreach($name in $files.Keys){$hashes[$name]=Digest $files[$name]}
 $manifest=[ordered]@{
  format='moi3-altscreen-managed-v33';operation=$mode;software='0841';persistentAutostart=($mode -eq 'install')
  factoryHashes=$expected.Clone();files=$hashes;sourceHashes=$sourceHashes
  layoutPolicy=@{safeX=464;safeY=56;safeWidth=352;safeHeight=368;showETA=$true;factoryGuidanceSuppression=$false}
  transportBaseline='V31-unchanged-playback';presentationLeadMilliseconds=100;pictureDeadlineMicroseconds=75000;phoneGuidanceSubscriptionSuppressed=$false;guidanceSuppressionScope='none';zoomControlsImplemented=$false;auxiliaryMaxFPS=30;packetBurstPacing=@{bitsPerSecond=40000000;maximumBatchDatagrams=4;maximumAccessUnitSendMicroseconds=75000}
  runtimePolicy=@{leaseSeconds=12;watchdogSeconds=20;fixedSessionCutoff=$false;logBytes=524288;startupLogBytes=65536;continuousPacketAudit=$false;videoCapture=$false;factoryExecutableOverwritten=$false}
  upgradeFrom=@{format=$priorManifest.format;factoryHashes=$priorManifest.factoryHashes;originalRestoreEntrySha256=(File-Digest (Join-Path $priorRestore 'fix_hw_partnumber.sh'));derivedRestoreEntrySha256=(Digest $priorEntryBytes)}
  containerSha256=(File-Digest $containerPath);hardwareValidated=$false;knownSpeechResets=$true;completeVehicleRollback=$false
 }
 $files['build-manifest.json']=$utf8.GetBytes(($manifest|ConvertTo-Json -Depth 10))
 $zipPath=Join-Path $outputPath ($label+'.zip')
 $sourceZip=[IO.Compression.ZipFile]::OpenRead($containerPath);$outZip=[IO.Compression.ZipFile]::Open($zipPath,[IO.Compression.ZipArchiveMode]::Create)
 try{
  foreach($e in $sourceZip.Entries){
   if($e.FullName -eq 'fix_hw_partnumber.sh'){continue}
   if($e.FullName -notmatch '^(Data|Meta)/' -or $e.FullName -match '(^|/)\.\.(/|$)'){throw 'Unexpected carrier path'}
   $target=$outZip.CreateEntry($e.FullName);$a=$e.Open();$b=$target.Open();try{$a.CopyTo($b)}finally{$a.Dispose();$b.Dispose()}
  }
  foreach($name in $files.Keys){$target=$outZip.CreateEntry($name);$stream=$target.Open();try{$stream.Write($files[$name],0,$files[$name].Length)}finally{$stream.Dispose()}}
 }finally{$sourceZip.Dispose();$outZip.Dispose()}
 [IO.Compression.ZipFile]::ExtractToDirectory($zipPath,(Join-Path $outputPath $label))
 Get-FileHash -LiteralPath $zipPath -Algorithm SHA256
}
Write-Output 'Private paired packages built. Verify before USB deployment. No vehicle activation occurred.'
