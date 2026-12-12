# SENPAI PLAYER v0.3.0 — development prototype

# [▶ OPEN SENPAI PLAYER — WEB MANAGER](https://kosshii01.github.io/senpai-player/)

[![Open SENPAI Manager](https://img.shields.io/badge/OPEN%20SENPAI%20PLAYER-Web%20Manager-c8e88e?style=for-the-badge)](https://kosshii01.github.io/senpai-player/)

**[今すぐWebマネージャーを開く / Launch the player manager](https://kosshii01.github.io/senpai-player/)** · Chrome / Edge recommended. No installation required for the manager.

Your sounds. Your rules. An independent audio player for M-VAVE FM-1, derived from the LOTUS 39 codec and transport approach. No bundled music. Not affiliated with M-VAVE.

## Try the manager now

Open `docs/index.html` via a local web server (recommended for a stable IndexedDB origin):

```powershell
python -m http.server 8000 --bind 127.0.0.1 --directory docs
```

Then open http://127.0.0.1:8000/ in Chrome or Edge. The standalone HTML supplied separately can also be opened directly; persistence on file URLs is browser-dependent.

1. Add local audio files (formats supported by the browser's Web Audio decoder).
2. Select tracks with the library's + buttons; reorder by drag/drop or arrows.
3. Choose a quality per track, or apply a quality to all tracks. Convert and compare the original and decoded output. Full duration is preserved to the nearest output sample; all device audio is mono.
4. Choose Music or Soundboard. Soundboard is single voice, retriggering replaces the current sound. Preview pads show the selected 27-track page.
5. Export `.spb` when it fits the budget. This is a data bank, NOT a hardware FWSC. Do not rename it to FWSC.

The manager stores one working project (source blobs, order, settings, conversion caches) in IndexedDB. The backup exports original files and settings in a portable `.senpai` JSON file, and can be restored; conversion caches regenerate. Storage quotas and browser-data deletion can remove local projects. No network upload. The browser prototype has no device connection.

## Formats and capacity

Provisional bank ceiling 480 KiB (491,520 bytes), 128 tracks; target capacity not yet proven. Actual bank overhead = 32 + 96 bytes per track. Duration estimates below exclude metadata and partial frames. No original compressed input is copied as-is.

| Quality | Codec | Sample rate | Approximate payload / second | Total time at 480 KiB |
|---|---|---:|---:|---:|
| Tiny | sparse MDCT, 6 peaks | 6 kHz | 275 B | 29m 47s |
| Balanced | sparse MDCT, 10 peaks | 8 kHz | 600 B | 13m 39s |
| Music | sparse MDCT, 16 peaks | 12 kHz | 1350 B | 6m 04s |
| Clear | IMA ADPCM | 16 kHz | 8250 B | 59s |
| High | IMA ADPCM | 22.05 kHz | 11370 B | 43s |

Not a perceptual quality guarantee. Lossy downmix/low-pass and compression change fidelity. Tiny is appropriate for long low-fidelity material; ADPCM for brief cleaner sounds. The 12 kHz MDCT mode is heavier than LOTUS 39 and needs timing tests on real hardware.

## FM-1 source and controls (host-tested, target unverified)

- Empty bank: QR to proposed URL https://kosshii01.github.io/senpai-player/ (not deployed). GLO toggles QR for nonempty bank; HOME exits QR.
- Music: power-on starts track 1, SELECT/PRESETS/ALGORITHM or OCT ± select while preserving transport. PLAY pause/resume, HOME stop and rewind, REC rewind preserving transport. SEQ cycles once/repeat track/repeat playlist. SEL toggles Music/Soundboard and stops playback.
- Soundboard: 27 keys trigger tracks in the current 27-track page; repeated press restarts, another press cuts previous voice. SELECT or OCT ± selects; no automatic playback when switching mode. MASTER handled by platform.
- Display: dark theme, waveform overview, track title, elapsed and total time. ASCII device font (non-ASCII title characters are replaced with `?` on hardware; original UTF-8 remains in manager/bank).
- Device-side persistent settings, native QR/canvas calibration, target timing and direct browser FWSC builder are next milestones. No validated FWSC is included.

### Build candidate locally (not verified)

Requires Python, Git, Docker Desktop. Pin: Foma commit `885100f027356014b42a1d9c7d9902eb3ac41801`, toolchain digest in `tools/build_local.py`. This script has been syntax-checked but has not run a target build here. It refuses to enable an automatic installer and labels any candidate `UNVERIFIED_DO_NOT_FLASH.fwsc`. Identity `FM-1_96` / version-derived ID is provisional and must be checked for collisions before testing. Do not flash until target capacity, timing, update and recovery checks pass.

```powershell
python -m pip install qrcode
python tools/build_local.py My_Player.spb ../senpai-build
```

`src/bank_slot.h` contains a valid empty bank, not audio. The build script replaces it with the user's bank. `tests/make_fixture.js` produces synthetic test signals only; they are not a standard music collection.

### Tests

On Linux/macOS with Node and a C compiler:

```sh
sh tests/run.sh
```

The JS encoder and C decoder are compared sample-for-sample at all five quality levels; CRC rejection and transport, QR state, silent stop and retrigger are checked. Browser UI was tested with Chromium using injected standalone HTML; normal URL navigation was blocked by the test environment, so IndexedDB reload and production hosting were not verified.

## Publication

This repository is the separate SENPAI PLAYER project. GitHub Pages serves `/docs` once enabled in Settings → Pages → GitHub Actions. LOTUS 39 remains unchanged. Do not add user audio to the public repo. Public-site, FWSC assembly and one-click USB update require further development and target verification.

## Credits and license

GPL-3.0-only. Derived from the LOTUS 39 project (https://github.com/kosshii01/lotus39), using the Foma API (https://github.com/konsumer/foma). Foma and any upstream dependencies have their own notices. The user's audio is not licensed by this code license. No reference LOTUS recordings are distributed here.

## v0.2.0 browser installation

[Open SENPAI Manager](https://kosshii01.github.io/senpai-player/). Japanese/English follows browser language, with persisted manual selection. Select tracks and quality, click Install on FM-1 to auto-convert and assemble a local FWSC, check the USB device and explicitly confirm writing. Download is optional. The fixed 480 KiB bank is reserved at target link time; CI validates the assembled package with JavaScript and upstream Python. No user audio is uploaded. Empty installations show QR. Hardware timing and actual USB update remain experimental until physical testing. The firmware rewrites the application, not an independent audio-only partition. Recovery requires an exact matching package or verified official firmware. Browser Web MIDI SysEx support required (desktop Chrome/Edge recommended).

The web installer retains the exact prepared package in memory if an update fails; keep a downloaded FWSC for recovery after closing the page. The post-reboot identity check does not independently read back the bank. First-generation hardware build; physical testing is still required. No direct bank-only update yet.

## v0.3.0: Compact MDCT

Tiny, Balanced and Music use sorted combinatorial ranks for spectral indices and a gain/quantizer search that includes the legacy coefficient solution. Fixed frame payloads are 10, 15 and 23 bytes (previously 11, 18 and 27); same sample rates, duration and peak counts. Clear/High IMA ADPCM are unchanged. Legacy banks still decode; cached older conversions are regenerated. The new encoder optimizes squared spectral error, not a perceptual guarantee. See the benchmark and CI. Hardware CPU timing remains unverified.
