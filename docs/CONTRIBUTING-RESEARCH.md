# Contributing research

Use [the progress report](PROGRESS.md) and [the work tracker](https://github.com/rizzocorp1/mib3-moi3-altscreen/issues/5) to distinguish implemented behavior from research leads.

## Useful contributions

- Reproducible pacing tests and measurements separating sender scheduling, source timing and decoder recovery.
- Verified LG MOI3 decoded steering-wheel zoom events and active cluster-view notifications.
- Auxiliary-only map zoom commands with session teardown and context handling.
- iAP2 route-guidance start/stop lifecycle analysis, including restoration and existing-strip clearing.
- Source review and regression tests that preserve the working main CarPlay display and factory fallback.

The current managed source is on `fix/v31-managed`. The default branch is an index and maintenance branch; older experimental PRs and deployment scripts are not the current working baseline. Start code changes from the relevant implementation branch and explain the tested firmware scope.

## Share evidence safely

For a public report, include the firmware family/version, relevant source commit, navigation app and wired/wireless mode, reproduction steps, observed behavior and a small manually reviewed technical summary. Generic model or hardware information is optional; unique identifiers are not required.

Do not upload firmware containers or extracted executables, VINs, serial numbers, device/network identifiers, authentication material, raw vehicle logs, route coordinates, personal dashboard photos or recovery backups. Review diagnostic excerpts before posting. Aggregate counters and original source/tests are usually sufficient to discuss an issue.

An untested firmware request is a compatibility investigation, not permission to install a package for another unit. MIB2 event hooks and offsets require independent verification on LG MOI3.

## Validation boundaries

Label results as source inspection, deterministic host test, Linux integration test or vehicle observation. A successful API submission is not evidence that the phone acted on the command. A function name is not a proven calling convention. Preserve original author credits and check source licenses before incorporating reference-project code.

No public firmware-derived USB archive is distributed by this fork. Keep installation and stock-return artifacts private and matched to the target firmware. Never claim complete vehicle rollback from an integration-only backup.
