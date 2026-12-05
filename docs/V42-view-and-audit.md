# V42: view-dependent layout and read-only resource audit

Vehicle validation is pending. This build retains the V41 wheel zoom path and V39 sender pacing; it is not another dropout fix.

## Layout experiment

Circular gauges retain the centered safe area (464,56,352x368 on 1280x480). Expanded view requests a wider safe area (56,56,1168x368), `maneuverLayout=leftAligned`, and `showETA=yes`. ETA positioning remains controlled by the iPhone and app; independent placement is not established.

The watcher calibrates from the initial circular view and requires three stable relative viewport-width samples from carsor1 before switching. Whether zoomAreaWidth/Height follows this cluster's VIEW setting is not yet verified. Missing or ambiguous geometry keeps the centered layout. VIEW_STATE and VIEW_COMMAND distinguish observed geometry from command submission; submission is not phone acknowledgement.

## Resource audit

Bounded read-only inventory covers project-named stages, videos, logs and backup metadata, filesystem availability, memory/load, and selected CarPlay/navigation process RSS, thread and CPU counters. It does not read backup contents or delete files. Separate background snapshots are entry/depth/time limited and exported to USB. Baseline, approximately 30-second active, and optional approximately 10-minute active samples are supported.

## Parked test

Install the matched package using the existing POST_SCRIPT/Resume procedure. Start with circular gauges before connecting wired CarPlay. Start an Apple Maps route, leave circular view for 35 seconds, switch to expanded view for 5 seconds, then return for 5 seconds. Repeat once and record card and ETA placement. Check Apple/Google wheel zoom. Keep USB connected and return it unchanged after disconnecting CarPlay and waiting for the factory map plus 15 seconds.

Matched INSTALL_ALTSCREEN and RESTORE_STOCK packages retain the scoped original-file and metadata restoration path. This is not a full vehicle image and does not reverse earlier signed-trigger speech-data resets. No vehicle logs, personal identifiers, captured route text, firmware or stock backups are published.
