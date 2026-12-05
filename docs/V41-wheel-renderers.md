# V41: upstream renderer selection for wheel input

V40's returned diagnostics showed the watcher reached the renderer endpoint (HTTP200), but recorded no accepted wheel steps and no CarPlay zoom submissions. This localizes the observed failure before command submission; it does not establish that the phone rejected zoom.

V40 had added an exact kombi-name check and discrete-input URI restriction beyond the upstream watcher's defaults. The actual on-unit renderer name and response shape were not established by that capture. V41 removes those assumptions, follows upstream manual-renderer/discrete-step selection, and records response shape and renderer name/mode/scale metadata. Unknown zoom modes and automatic speed scaling are ignored. No raw RSI or route payload is logged.

This is a plausible input-path correction, not a confirmed explanation for the V40 failure. The localhost network regression now uses an instrumentCluster renderer name to verify that zoom events are not tied to kombi. Native AArch64 build and paired package verification passed. Vehicle behavior remains unvalidated.

V39 pacing, queue and clocks plus scoped guidance filtering are retained. There is no additional loading-screen repair or OK-button auto zoom support in this build. Commands still use the current cluster UUID, bounded/expiring input, retained asynchronous session objects and generation cancellation.

Runtime recipe: 808bc5d44a2db2237065f897cbe2dce89afed54e. Validation run: https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/47476003563.

No raw vehicle reports, firmware, personal identifiers or backups are published.
