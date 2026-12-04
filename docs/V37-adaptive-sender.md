# V37 adaptive sender experiment

V37 adapts the pacing, jitter-buffer and media-clock algorithms from [aslaniar/mib3-carplay-cluster](https://github.com/aslaniar/mib3-carplay-cluster/tree/942df812c43569c34270d690d62f59eed9aa3cda) to the managed MU0841 integration.

The motivating failure was an interrupted picture: an ordinary scheduler delay could cross the old 75 ms limit, discard the remaining packets, and force reference recovery. V37 buffers a picture before release, spreads its datagrams, and extends the release window for ordinary overruns. It also adapts queue depth/release cadence and uses a steady 90 kHz media timeline.

The integration retains bounded memory, explicit overflow recovery, exclusive output ownership, renewable leases, teardown cancellation, and the paired stock-return installer. Source authentication, primary-screen CarPlay, layout, factory guidance, and wheel controls are retained. No continuous video capture is enabled.

## Validation and limits

[Seven integration groups passed](https://github.com/rizzocorp1/mib3-moi3-altscreen/actions/runs/47269071338), covering scheduler-stall tests, direct and queued synthetic video decoding, encrypted reception, queue/thread ownership, lease expiry, actual install/restore/upgrade fixtures and mounted FAT32 report exports.

This is a vehicle-test candidate, not a demonstrated cure for Waze or all cluster reloads. MU0841 vehicle behavior remains to be established. The source changes are based on public implementation research; they do not make a firmware from another unit interchangeable.

## Review the source

On `fix/v37-adaptive-sender`, reproduce the code from the already-public base:

```sh
python3 implementation/materialize-v36.py
python3 implementation/materialize-v37.py
```

The materializers verify input and output hashes. The generated sender is under `deploy-usb/payload/`; synthetic tests are under `tests/`. The validated source revision is `a304294f1825a62b3a42beeacd6fc13e431550f4`.

The sender adaptations carry GPL-3.0-or-later attribution; retained lipedesign-derived components originally carry MIT terms. See the generated GPL license and source notices. Proprietary firmware, personal vehicle logs, backups and photos are not published.

The USB installer and matching stock-return set are private. Stock return covers the integration's backed-up files and metadata; it is not a full vehicle image or a reversal of earlier carrier actions.

