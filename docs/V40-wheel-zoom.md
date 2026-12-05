# V40: direct steering-wheel zoom test

V40 adapts [aslaniar's MIB3 wheel watcher](https://github.com/aslaniar/mib3-carplay-cluster/blob/main/src/wheel/mib3wheel.c) (blob c10be6cdd2715685802ed0c278906dcc548fe8c4) and the cluster-scoped changeMapZoomLevel command. The watcher is embedded in the existing CarPlay process, avoiding a separate root helper, socket mailbox permissions or firewall/SMACK policy changes.

It uses read-only subscriptions to localhost49500 maprenderer resources plus4Hz renderer GET fallback, scoped to the kombi renderer. Manual scale changes are forwarded as zoom in/out; speed-based auto-scale and auto/manual transitions are ignored. The first press may only establish manual mode. Discrete input events are matched to the kombi renderer's advertised input URI. A bounded16-entry mailbox expires inputs after500ms; retained asynchronous jobs use the current session generation and are canceled after disconnect.

The watcher starts only for an active authenticated cluster session. Unknown/unavailable input paths remain inactive and log status. The phone/app may ignore an accepted zoom command; actual MU0841 permissions and app response remain unverified until the vehicle test. OK-button auto zoom is not implemented. Factory input handling remains present; zoom is mirrored rather than consumed.

Pacing, queue, media-clock and guidance-filter headers are unchanged from V39 except version naming. This is not another dropout repair. Existing bounded event diagnostics remain and now include wheel input/command-submission records without raw RSI or route payloads.

[All seven validation groups passed](https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/47474596211). Added checks cover actual scoped in/out request construction, stale session/object failures, mailbox bounds/expiry, automatic-scale filtering, and real localhost HTTP responses through the production watcher fallback. Install/restore, upgrade, watchdog, thread-race, FAT32 and dependent-video decode suites also passed. Native AArch64 compile and paired package verification passed; vehicle testing remains pending.

Source recipe: 3f8ade08c5416d6d580a25c67ea34e8a40e41b88. Full corresponding source is kept alongside the private packages. Public recipe contains no raw vehicle logs, proprietary firmware, location information or backups.
