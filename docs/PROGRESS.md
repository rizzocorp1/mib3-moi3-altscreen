# Development progress

Updated November 19, 2026. This report separates vehicle observations, offline validation and unimplemented research. Follow [issue #5](https://github.com/rizzocorp1/mib3-moi3-altscreen/issues/5) for the work tracker.

## Vehicle observations

On one LG MOI3 MU0841 development configuration, Apple Maps, Google Maps and Waze have produced live cluster video alongside working main-screen CarPlay. Earlier temporary builds returned to stock operation after reboot, and factory turn-by-turn was subsequently confirmed working.

V29 packet pacing materially improved the earlier intermittent-motion behavior. V30 enabled ETA and a taller maneuver card. V31 moved the fixed safe area down eight source pixels, producing a centered rectangle at x=464, y=56, width=352, height=368 in a 1280x480 auxiliary surface. This leaves equal 56-pixel top and bottom margins. App rendering and physical gauge overlays can still affect the visible result.

V31 added managed persistent startup. Returned reports confirm a successful install, verified backup export and active managed startup. An independently observed subsequent cold boot without the install USB and a vehicle test of persistent uninstall remain open. Earlier temporary-build recovery is not evidence that persistent uninstall has been vehicle-tested.

Remaining brief interruptions show the factory starting-map screen and recover automatically, usually within five seconds. They have been reported particularly with Waze. The reports do not justify claiming that Waze alone is responsible or that every visible interruption corresponds to one recorded fault.

## Playback investigation

The retained report contains nine packet-pacing failures and two timing resynchronizations; a session's cumulative pacing-abort counter reaches 39. A completed session summary reports 65,237 received/authenticated records, zero invalid records and zero UDP send errors. The bounded log retained only the session tail. Send success does not establish decoder receipt or exclude downstream packet loss.

The implementation stops a picture if packet sending exceeds 75 ms, then waits for a fresh reference picture and signals a discontinuity. This is a concrete recovery path that can explain the brief loading screens; synchronized observations would be needed to match individual screen events.

A deterministic test of the exact V31 pacer sends 100 datagrams under different simulated per-sleep scheduling delays:

| Extra delay per sleep | Packets accepted | Elapsed send time | Result |
| --- | ---: | ---: | --- |
| 0 ms | 100/100 | 21.888 ms | Complete |
| 1 ms | 100/100 | 45.888 ms | Complete |
| 2 ms | 100/100 | 69.888 ms | Complete |
| 3 ms | 80/100 | 78.240 ms | Deadline abort |
| 10 ms | 28/100 | 76.384 ms | Deadline abort |

This reproduces deadline sensitivity, not the head unit's exact scheduler behavior. Existing maximum-lateness telemetry excludes wake delays of 10 ms or more, which can hide the worst stalls. Next work is to distinguish frame size, scheduling delay and source-timing failures before changing the successful packet-burst settings.

The V31 source advertises up to 30 auxiliary frames per second; this is not a measured guarantee. The 40 Mbit/s pacing ceiling and four-datagram maximum batch are experimental settings, not a claimed MIB3 decoder limit. Its tested transport uses program 1, TSID 100, PMT PID 1000, video/PCR PID 17 and 1140-byte RTP datagrams. These findings are scoped to this fork's development target and may differ from upstream assumptions.

## Recovery and validation

The [V31 source](https://github.com/rizzocorp1/mib3-moi3-altscreen/tree/fix/v31-managed) includes matched install/stock-return tooling, verified factory-file backups with metadata, a RAM executable bind mount, a renewable 12-second RAM lease, and a 20-second watchdog. Normal operation has no fixed ten-minute test cutoff. Diagnostic logs are bounded and continuous video capture is disabled.

[Passing validation](https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/42949189206) includes 19 install/restore fixture scenarios, repeated simulated boots, real Linux bind mounts, metadata preservation, failure handling, systemd watchdog/lease recovery, packet pacing, video/crypto regressions and dependent-picture decoding. The real systemd tests run on the CI host, not the head unit; fixtures do not emulate all vehicle behavior.

The returned factory startup and executable backups matched the expected baseline hashes. Neither those backups nor raw reports are published. Stock-return scope is removal of this integration, not a complete firmware reflash or reversal of the signed carrier's earlier speech-data resets.

## Next milestones

1. Correct the remaining pacing/recovery interruptions and improve diagnostic coverage of large scheduler stalls.
2. Validate auxiliary-only `changeMapZoomLevel`, then bridge decoded factory wheel events while preserving native control behavior outside the CarPlay map.
3. Establish a reliable cluster-view signal and choose conservative circular-gauge or wider full-map safe areas accordingly. A VIEW-button press alone is not sufficient evidence of actual view state.
4. Suppress native route-guidance strips only while the CarPlay map is active, restoring native guidance afterward.

MU0841 exports route-guidance start/stop functions in the iAP2 application framework, which the CarPlay executable links. This is a candidate interception/control point only. Argument layouts, session ownership, existing-strip clearing and restoration behavior still require investigation. No unverified call is presented as a working feature.

Extra speed-limit and compass overlays are not in the current scope. Steering-wheel zoom, adaptive layout and guidance suppression are not implemented in V31.

## Upstream activity checked

As of November 19, the main lipedesign code branch remains at [455658b](https://github.com/lipedesign/mib3-moi3-altscreen/commit/455658b005d1544ab1f6d6e5c42f529c0381235f), committed October 20. Recent activity includes compatibility requests for [a CUPRA Formentor](https://github.com/lipedesign/mib3-moi3-altscreen/issues/1) and [a Skoda Kodiaq](https://github.com/lipedesign/mib3-moi3-altscreen/issues/2). Neither request establishes compatibility with this fork's MU0841 target.

The fork's existing upstream watcher checks code changes and companion repository heads. It does not monitor every issue or discussion; GitHub Watch notifications are the separate mechanism for that activity.
