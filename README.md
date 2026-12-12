# SENPAI PLAYER v1.1.4

# [▶ OPEN SENPAI PLAYER — WEB MANAGER](https://kosshii01.github.io/senpai-player/)

[![Open SENPAI Manager](https://img.shields.io/badge/OPEN%20SENPAI%20PLAYER-Web%20Manager-c8e88e?style=for-the-badge)](https://kosshii01.github.io/senpai-player/)

**[今すぐWebマネージャーを開く / Launch the player manager](https://kosshii01.github.io/senpai-player/)** · Chrome / Edge recommended. No installation required for the manager.

## Player display / 表示例

![SENPAI PLAYER display example — playing and stopped](assets/hub-preview.png)

*Illustrative display mockup based on the preserved firmware framebuffer. The fictional title and time labels are promotional examples, not actual playback data; real playback uses normal mm:ss. No recording is distributed. [Original firmware framebuffer](assets/lcd-preview.png).*

Your sounds. Your rules. An independent audio player for M-VAVE FM-1, derived from the LOTUS 39 codec and transport approach. No bundled music. Not affiliated with M-VAVE.

## Download and hardware verification

- [Web Manager](https://kosshii01.github.io/senpai-player/) — prepare and install your own audio bank.
- [v1.1.4 release](https://github.com/kosshii01/senpai-player/releases/tag/v1.1.4) — empty-bank FWSC, QR startup, no bundled music.
- [Hardware verification record](docs/FIRMWARE-HUB.md) — owner-tested on a physical FM-1 on 2026-12-12, including V15 and SLOOP 2.8.5 transitions, music playback, last-track persistence, empty-bank QR and interrupted USB-update recovery.

The tested release asset has SHA-256 `be424fb5605630a2e5ef426e2309c28b1a12a26866b15a4e53f6751f5c6c025f`. Testing every hardware revision is not claimed. Back up before writing and keep USB connected during the update.

## Try the manager now

Open `docs/index.html` via a local web server (recommended for a stable IndexedDB origin):

```powershell
python -m http.server 8000 --bind 127.0.0.1 --directory docs
```

Then open http://127.0.0.1:8000/ in Chrome or Edge. The public Web Manager is recommended for normal use. A local source checkout also needs the matching template files to install firmware.

1. Add local audio files (formats supported by the browser's Web Audio decoder).
2. Select tracks with the library's + buttons; reorder by drag/drop or arrows.
3. Choose a quality per track, or apply a quality to all tracks. Convert and compare the original and decoded output. Full duration is preserved to the nearest output sample; all device audio is mono.
4. Choose Music or Soundboard. Soundboard is single voice, retriggering replaces the current sound. Preview pads show the selected 27-track page.
5. Click Install on FM-1 to generate and write a personalized FWSC, or save the FWSC for later. Export `.spb` only when a separate data bank is needed; it is not a flashable firmware.

The manager stores one working project (source blobs, order, settings, conversion caches) in IndexedDB. The backup exports original files and settings in a portable `.senpai` JSON file, and can be restored; conversion caches regenerate. Storage quotas and browser-data deletion can remove local projects. No network upload. The browser manager generates a checked FWSC locally and can write it over Web MIDI with explicit confirmation.

## Formats and capacity

Bank ceiling 480 KiB (491,520 bytes), 128 tracks; validated at target link time. Bank overhead includes the 32-byte header, 96-byte entries and optional title bitmaps. Duration estimates below exclude metadata and partial frames. No original compressed input is copied as-is.

| Quality | Codec | Sample rate | Approximate payload / second | Total time at 480 KiB |
|---|---|---:|---:|---:|
| Tiny | Compact MDCT, 6 peaks | 6 kHz | 250 B | 32m 46s |
| Balanced | Adaptive MDCT | 8 kHz | ~642 B | ~12m 46s |
| Music | Compact MDCT, 16 peaks | 12 kHz | 1150 B | 7m 07s |
| Natural | 2-bit predictive | 8 kHz | 2125 B | ~3m 51s |
| Smart VBR | Variable-rate MDCT | 12 kHz | Variable | Depends on audio |
| Smart VBR+ | Variable-rate MDCT | 12 kHz | Variable | Depends on audio |
| Clear | IMA ADPCM | 16 kHz | 8250 B | 59s |
| High | IMA ADPCM | 22.05 kHz | 11370 B | 43s |

Not a perceptual quality guarantee. Lossy downmix/low-pass and compression change fidelity. Tiny is appropriate for long low-fidelity material; ADPCM for brief cleaner sounds. Actual audio quality and real-time load depend on the chosen codec and material; not every quality or hardware revision has been physically benchmarked.

## FM-1 source and controls

- Empty bank: QR to https://kosshii01.github.io/senpai-player/. GLO toggles QR for nonempty bank; HOME exits QR.
- Music: power-on starts stopped at the last selected track for the same validated bank (or track 1). SELECT/PRESETS/ALGORITHM or OCT ± select while preserving transport; KNOB1 seeks. PLAY pause/resume, HOME stop and rewind, REC rewind preserving transport. SEQ cycles once/repeat track/repeat playlist. SEL toggles Music/Soundboard and stops playback.
- Soundboard: 27 keys trigger tracks in the current 27-track page; repeated press restarts, another press cuts previous voice. SELECT or OCT ± selects; no automatic playback when switching mode. MASTER handled by platform.
- Display: dark theme, waveform overview, track title, elapsed and total time. Proportional antialiased labels and Unicode title bitmaps; long titles scroll. Full names remain available in the manager.
- The device retains the last selected track for the same validated bank. An empty installation displays the Web Manager QR code.

### Advanced: build a new custom package locally

Requires Python, Git, Docker Desktop. Pin: Foma commit `885100f027356014b42a1d9c7d9902eb3ac41801`, toolchain digest in `tools/build_local.py`. This optional development tool generates a fresh package, not the hardware-tested release asset. It deliberately disables automatic installation and labels its output `UNVERIFIED_DO_NOT_FLASH.fwsc`. Normal users should use the tested release or Web Manager instead. The fixed identity is `FM-1_114514`.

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

The JS encoder and C decoder are compared sample-for-sample at all five quality levels; CRC rejection and transport, QR state, silent stop and retrigger are checked. Browser UI, IndexedDB reload, language selection and actual FWSC generation are checked on a real localhost Chromium origin by CI.

## Publication

This repository is the separate SENPAI PLAYER project. GitHub Pages serves `/docs` after successful CI build and verification. LOTUS 39 remains unchanged. Do not add user audio to the public repo. Public site and FWSC assembly are tested. The owner verified v1.1.4 on a physical FM-1; see the test record.

## Credits and license

GPL-3.0-only. Derived from the LOTUS 39 project (https://github.com/kosshii01/lotus39), using the Foma API (https://github.com/konsumer/foma). Foma and any upstream dependencies have their own notices. The user's audio is not licensed by this code license. No reference LOTUS recordings are distributed here.

## Development history (v0.2.0–v0.9.2)

The following entries document the features, benchmarks and verification status at the time of each earlier release. Statements about pending hardware tests refer to those historical versions, not v1.1.4. See the current hardware record above.

### v0.2.0 browser installation

[Open SENPAI Manager](https://kosshii01.github.io/senpai-player/). Japanese/English follows browser language, with persisted manual selection. Select tracks and quality, click Install on FM-1 to auto-convert and assemble a local FWSC, check the USB device and explicitly confirm writing. Download is optional. The fixed 480 KiB bank is reserved at target link time; CI validates the assembled package with JavaScript and upstream Python. No user audio is uploaded. Empty installations show QR. Hardware timing and actual USB update remain experimental until physical testing. The firmware rewrites the application, not an independent audio-only partition. Recovery requires an exact matching package or verified official firmware. Browser Web MIDI SysEx support required (desktop Chrome/Edge recommended).

The web installer retains the exact prepared package in memory if an update fails; keep a downloaded FWSC for recovery after closing the page. The post-reboot identity check does not independently read back the bank. First-generation hardware build; physical testing is still required. No direct bank-only update yet.

### v0.3.0: Compact MDCT

Tiny, Balanced and Music use sorted combinatorial ranks for spectral indices and a gain/quantizer search that includes the legacy coefficient solution. Fixed frame payloads are 10, 15 and 23 bytes (previously 11, 18 and 27); same sample rates, duration and peak counts. Clear/High IMA ADPCM are unchanged. Legacy banks still decode; cached older conversions are regenerated. The new encoder optimizes squared spectral error, not a perceptual guarantee. See the benchmark and CI. Hardware CPU timing remains unverified.

### Measured v0.3.0 benchmark

Six deterministic synthetic signals per profile (harmonic, sweep, polyphonic, percussion, speech-like and noise). Same resampled PCM compared against the two decoded outputs; SNR is waveform reconstruction accuracy, not a subjective listening score.

| Profile | Payload reduction | Mean SNR gain | Largest measured gain |
|---|---:|---:|---:|
| Tiny | 9.09% | +0.392 dB | +1.659 dB |
| Balanced | 16.67% | +0.821 dB | +3.130 dB |
| Music | 14.81% | +1.119 dB | +4.124 dB |

All 18 comparisons in this test set improved. Reproduce with `node tests/benchmark_codec.js`. Actual tracks may behave differently. The fixed-point rank decoder adds code/table overhead; target app 564,916 bytes / 581,564 bytes. Physical playback timing still needs validation.

### v0.4.0: post-link bank loading and transfer verification

The bank lives in a separate translation unit and the runtime reads it through an opaque volatile pointer, preventing compile-time empty-bank specialization. CI patches a compiled native executable and tests empty, populated, 205-second Music, bad CRC and invalid rank banks. The LCD distinguishes a valid empty bank from bank validation failure (E1 header, E2 bounds, E3 CRC, E4 entry/codec, E5 trailing data). USB MIDI bank-status query reports validated track count and payload CRC32; the installer requires them to match the prepared bank before displaying success. Progress counts unique requested flash.bin bytes, not estimated elapsed time or repeated requests; 100% only after reboot and bank status verification. This is transfer coverage, not a direct flash-write meter. Physical hardware validation remains necessary. Identity FM-1_964.

### v0.5.0: LCD parity and Natural audio

The Web LCD and device share a 240×240 pixel layout, black background and high-contrast RGB565 lime palette, bitmap ASCII labels and per-track 216×20 monochrome Unicode title bitmap (540 bytes, counted in bank capacity). Long titles are visually ellipsized on the LCD, full names remain scrollable in the manager. Playback waveform colors change with position; elapsed, duration, count and state share the same layout. New banks include the optional bitmap flag; existing SPB1 banks remain readable. Actual physical panel black level and color cannot be guaranteed from a photograph. Natural (8 kHz, 2-bit predictive waveform coding, 2,125 B/s) is an alternative to sparse MDCT for reducing tonal artifacts, with narrower bandwidth and possible quantization noise; existing Compact MDCT now uses a gentle 3-tap smoothing filter in both preview and device. The user should A/B the two on their actual audio. No source duration is changed. Hardware listening and timing are still unverified. FM-1_965.

Natural v0.5.0 also chooses among four predictor coefficients independently per block, keeping the same 68-byte block size; mode 0 decodes the previous first-order format. Benchmarks report both first-order and adaptive predictor SNR without promising universally higher subjective quality.

### v0.6.0: restore original LCD design

The original v0.4.0 Canvas typography, colors and layout are restored on the Web. Hardware preserves the improved black/lime palette, uses antialiased proportional labels, matches the original waveform panel and progress coordinates, and shows the gray track count and mode/rate below the title. A long Unicode title is stored as a variable-width 2-bit alpha bitmap (2 + 6 × width bytes, counted in capacity), scrolls automatically at 25 px/s after a one-second dwell, with a 36px gap and repeats even when stopped. Short titles stay fixed. Legacy 540-byte title bitmaps remain readable. The player starts stopped in both modes; PLAY starts music, and soundboard keys still trigger immediately. Static hardware font is generated with Pillow + DejaVu Sans (install both for local builds), no font binaries distributed. Physical LCD color/typography cannot be pixel-identical to an arbitrary browser/monitor. No codec change in this version. FM-1_966.

### v0.7.0: transport and display polish

KNOB1 seeks in Music mode (one second per encoder step), preserving play/pause state. The decoder seeks by block index and primes MDCT overlap history rather than decoding the entire preceding song. SEQ cycles ONCE / REPEAT / ALL; Soundboard shows ONESHOT. Larger orange brand, orange STOPPED, saturated lime PLAYING, two-digit track count, and lower controls. The font atlas and new scrolling title bitmaps use 16 alpha levels (2 + 12 × width bytes per title, counted in capacity); old bitmaps remain supported. Physical LCD resolution remains 240×240. Silent startup and existing audio codecs retained. FM-1_967.

### v0.8.0: adaptive audio and encoder migration

Balanced now allocates 6/10/16 coefficients per frame using exact fixed-budget dynamic programming across eight frames. It reserves 154 bytes per packet (about 642 B/s at 8 kHz, versus 500 B/s previously). The advanced track dialog selects adaptive or fixed MDCT, 2-bit predictive or 4-bit IMA, rate, allocation, optional low-pass cutoff, mono/left/right and input gain. Audio is encoded from the original source. Encoder-revision and full settings are part of the cache key; previously converted selected tracks are automatically re-encoded after an engine upgrade. Versioned template URLs and script cache keys guard deployment mismatch; CRC and SHA checks remain mandatory. No LCD layout change. Physical audio quality and realtime load require testing. FM-1_968.

### v0.9.0: Smart VBR and instant A/B tuning

Codec 6 uses variable-length Rice-coded spectral position gaps, up to 32 nonzero coefficients per frame, globally optimized allocation across a whole track, and 24-bit seek offsets every eight frames. Smart VBR and Smart VBR+ use 12 kHz with 12 and 16 bytes/frame ceilings plus seek metadata respectively. Actual size is shown after encoding. This is not a guarantee of equal perceptual quality to Music on all material. Settings dialog previews the exact encoded audio before applying, retains playback position when changing settings, and reuses the preview conversion on Apply. KNOB1 uses LOTUS 39-style detent-normalized acceleration. Orange hardware palette is saturated (RGB 255,92,0). No change to the 480 KiB audio reservation. All new/old banks are validated before flashing. FM-1_969; physical timing and listening require testing.

The VBR encoder also considers a packet-local dictionary of repeated spectral positions; it is used only when estimated savings exceed its metadata cost. Earlier Rice VBR packets remain decodable. This shares frequency positions, not audio samples or copyrighted source files.

Music / fixed 16-peak MDCT now attempts lossless re-packing of the exact original quantized spectral data using Rice coding and packet dictionaries. The browser keeps the old format if re-packing would not save bytes. This guarantees no additional reconstruction loss relative to the original Music encoder, but the savings depend on the source. `node tests/benchmark_vbr.js` checks bit-exact output for six synthetic signals.

### v0.9.2: last track and preserved display reference
Hardware waveform panel is darker (`0x18C3`); waveform colors, hardware orange, typography and geometry are unchanged. Music remembers the last selected track for the same validated bank and boots stopped at the beginning of that track. Flash saves occur only on changed, settled selections or at Music track boundaries, not on seek or every loop; soundboard saves when idle. An interrupted or invalid save falls back to track 01; physical flash behavior and timing require verification. The Web LCD restores its original `#FFA542` orange; new tracks default to Music, and clicking the track row outside controls selects it. Short titles no longer repeat. The README reference image is preserved except for the stray letter; screenshot generation is manual, artifact-only.

## Firmware Hub publication preparation
The [submission checklist](docs/FIRMWARE-HUB.md) records the planned release and physical verification requirements. Use the dedicated Web Manager to prepare a personalized audio bank. The Hub listing is pending; see the owner-reported physical verification results.

## v1.1.4 release
Fixed package/app identity FM-1_114514. No changes to playback, codec, display colors or layout from v0.9.2. Back up before switching. Owner-reported physical tests passed: V15 → SENPAI → SLOOP 2.8.5 → SENPAI, populated-bank playback, track retention, empty-bank QR and USB identity, and interrupted USB-update recovery in the Web Manager. See [test record](docs/FIRMWARE-HUB.md). The release contains no music. For personalized audio use the Web Manager. Both supported flash IDs are accepted by the pinned upstream source; physical testing of every hardware revision is not claimed.
