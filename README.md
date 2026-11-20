# MIB3 MOI3 LG: CarPlay maps in the instrument cluster

**An experimental fork with live on-vehicle navigation results.** Apple Maps, Google Maps and Waze have displayed their CarPlay cluster maps while the main CarPlay screen remains usable. Development has been exercised on one LG MOI3 MU0841 configuration; other hardware and firmware combinations are unverified.

**Start here:** [Progress and limitations](docs/PROGRESS.md) | [Public work tracker](https://github.com/rizzocorp1/mib3-moi3-altscreen/issues/5) | [Current V31 source](https://github.com/rizzocorp1/mib3-moi3-altscreen/tree/fix/v31-managed) | [Passing V31 checks](https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/42949189206)

## What works, and what remains

| Area | Current evidence |
| --- | --- |
| Live cluster map | Apple Maps, Google Maps and Waze observed on vehicle hardware |
| Video playback | Substantially improved after packet pacing; brief loading-screen interruptions remain, particularly reported with Waze |
| Guidance layout | Centered maneuver card and ETA in a fixed safe area for circular gauges |
| Managed startup | V31 install completed and reported active startup; independent subsequent cold-boot confirmation remains open |
| Stock return | Matched restore tooling and Linux failure/recovery tests; persistent uninstall still needs vehicle confirmation |
| Steering-wheel zoom | Planned; command and input paths need validation on this platform |
| View-dependent safe areas | Planned; reliable cluster-view detection remains to be established |
| Duplicate factory guidance strips | Planned; route-guidance API leads identified, suppression not implemented |

## Find the code

- [`fix/v31-managed`](https://github.com/rizzocorp1/mib3-moi3-altscreen/tree/fix/v31-managed) contains the current managed implementation, tests and paired package tooling. It is a development baseline, not a certified release.
- [`fix/v29-packet-pacing`](https://github.com/rizzocorp1/mib3-moi3-altscreen/tree/fix/v29-packet-pacing) contains the packet-pacing milestone.
- [`fix/v30-eta-layout`](https://github.com/rizzocorp1/mib3-moi3-altscreen/tree/fix/v30-eta-layout) adds the ETA/taller-card layout milestone.
- `development`, this default branch, is the public documentation and maintenance entry point. Its legacy deployment files are not the current V31 installer.
- `main` is reserved for tracking the original upstream project. The [upstream maintenance notes](UPSTREAM.md) explain the update workflow.

**There is no public, universal plug-and-play USB release.** Firmware-derived executables, signed engineering containers and vehicle-specific backup files are not distributed here. Do not treat an old `deploy-usb` script or a different firmware version as a compatible installer. The [research contribution guide](docs/CONTRIBUTING-RESEARCH.md) explains how to help without sharing private or proprietary files.

## Recovery scope

The managed implementation keeps the original executable on disk, uses a verified RAM executable copy, saves factory startup files with Linux metadata, and provides matched install/stock-return operations. A renewable RAM lease and watchdog protect output ownership. Offline checks do not substitute for hardware validation.

This is not a full firmware or vehicle image backup. The signed engineering entry carrier resets four speech-data paths before our own script can run; those earlier changes are outside the saved integration backup. See [the progress report](docs/PROGRESS.md#recovery-and-validation) for the exact validation boundary.

## Help move this forward

Follow or comment on [the progress tracker](https://github.com/rizzocorp1/mib3-moi3-altscreen/issues/5). Contributions are especially useful for scheduling/pacing, LG MOI3 steering-wheel zoom events, active cluster-view events and the iAP2 route-guidance lifecycle. Use a [sanitized research report](https://github.com/rizzocorp1/mib3-moi3-altscreen/issues/new?template=research-report.md) for reproducible findings. Compatibility is not established by a matching MIB3 name alone.

## Credits and upstream

This fork builds on [lipedesign/mib3-moi3-altscreen](https://github.com/lipedesign/mib3-moi3-altscreen), [moi3-cluster-pipeline-re](https://github.com/lipedesign/moi3-cluster-pipeline-re) and [mib3-moi3-lg-research](https://github.com/lipedesign/mib3-moi3-lg-research). Existing licenses and author credits remain applicable. MIB2 projects inform protocol research; their platform hooks are not assumed interchangeable with LG MOI3.

The [original upstream README](README-UPSTREAM.md) is preserved as historical research context. Its bench-only status and platform parameters describe upstream, not all later work in this fork.
