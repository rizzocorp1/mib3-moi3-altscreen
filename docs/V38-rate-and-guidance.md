# V38 rate ceiling and local guidance filtering

V38 corrects a unit conversion error in our V37 adaptation of aslaniar's sender. Its 2000 bytes/ms rate floor was being used as microseconds. The corrected expression converts to microseconds before applying the floor. It retains complete-picture buffering, adaptive pacing and the media clock from V37. This is a plausible explanation for short output bursts; the vehicle report cannot be mapped conclusively to a receiver reset.

The returned V37 capture had no authentication failures, queue drops, picture aborts or transport resets. That establishes sender-side continuity, not that the cluster decoded every picture. New bounded packet-density telemetry helps detect burst patterns without capturing route or video payloads.

Upstream reviewed: aslaniar/mib3-carplay-cluster at 942df812c43569c34270d690d62f59eed9aa3cda, including pacing and supervisor history. Relevant source: [sender](https://github.com/aslaniar/mib3-carplay-cluster/blob/942df812c43569c34270d690d62f59eed9aa3cda/src/sender/mib3clusterstream.c) and [guidance shim](https://github.com/aslaniar/mib3-carplay-cluster/blob/942df812c43569c34270d690d62f59eed9aa3cda/src/shim/mib3navtext.c). No newer sender revision was found during this review.

MU0841 static analysis confirms CarPlay sends 1000-byte records with technology1 and event100/101 to the Simple_Socket channel. V38 interposes send only for that exact record type and verifies the actual UNIX peer on every candidate. Unknown records, other technologies, short records, other peers and reused descriptors pass through. This filters the local guidance forwarding path; it does not disable iPhone iAP2 subscriptions or alter native VW navigation.

Validation includes independent UDP receive timestamps, unknown-record and descriptor-reuse tests, and the existing install/restore, watchdog, upgrade, thread-race, FAT32 and video decode suites. Vehicle dropout improvement and guidance suppression remain unvalidated until the next test. No zoom or safe-area changes are included.

Source recipe commit: fcd6775d9a41749e6f4ac8a21843e2325e721ff1. No raw vehicle reports, location data, firmware or backups are published.

[All seven validation groups passed](https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/47273038773), including actual first-DT_NEEDED interposition and a 200-datagram network test (115.612ms span, peak45 packets/25ms). Hardware validation remains pending.
