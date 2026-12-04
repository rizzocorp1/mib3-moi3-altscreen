# V39: bounded catchup and retained reset evidence

V39 targets sender-side backlog leading to stale-queue resets. Our adaptation had re-anchored packet deadlines after a single packet's scheduling lateness, repeatedly losing throughput on a coarse scheduler. Upstream's bounded emit pump allows overdue packets to catch up. V39 now preserves at most eight datagrams of deadline credit while larger stalls extend the slot instead of dumping the entire remaining picture. The nominal16Mbps byte floor and picture ordering remain.

A deterministic below-capacity input (900pictures,36000datagrams over30seconds) produced6.173seconds of backlog using V38's actual pacer with a1ms scheduler quantum. V39 accumulated none with1ms,2ms or4ms quanta. The real kernel timestamp test received200/200datagrams,113.368ms span, peak46/25ms. These results demonstrate the repaired mechanism, not a guarantee of vehicle reliability.

A sparse event journal stores dated epoch/monotonic reset reasons, queue age/depth/bytes and30second input/output summaries. Two64KiB generations bound retention/storage; routine verbose logs remain bounded separately. Records contain no video, navigation text, keys or personal identifiers. Atomic USB report exports include both journal generations.

The two-second age guard, memory limits, complete-picture order, periodic keyframe requests, ownership lease/watchdog, scoped factory-guidance filter, fixed safe area and stock-return system are retained. Steering-wheel zoom is deferred for a focused playback test.

[All seven validation groups passed](https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/47426163561), including install/restore, upgrade, sender races, watchdog fallback, FAT32 exports, dependent-video decode and guidance interposition. Vehicle testing remains pending.

Runtime recipe commit: 006928b94cbac25bb9648d875522ae5c675fbbb9.

Upstream algorithm reference: [aslaniar's bounded emit pump](https://github.com/aslaniar/mib3-carplay-cluster/blob/942df812c43569c34270d690d62f59eed9aa3cda/src/sender/mib3clusterstream.c). No raw vehicle logs, firmware or stock backups are published.
