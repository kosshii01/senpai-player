# Audio research / 容量・品質の限界

FM-1 uses JieLi AC791N, 1 MiB physical flash. Current Foma app slot is 581,564 bytes, including the 480 KiB user bank. No claim that another CPU's benchmark is transferable. Three 205-second tracks in 480 KiB allow at most 6.39 kb/s for all data before titles and metadata. Typical fullband mono Opus music recommendation is 48–64 kb/s (RFC 6716); 6 kb/s is the bottom of the Opus range, not a high-fidelity music target.

## Implemented
- Independent lapped transform frames, fixed-point target decoder, 6/10/16 coefficient adaptive allocation.
- Codec 6: 0–32 nonzero coefficients, Rice-coded sorted frequency gaps, optional shared dictionary per eight frames, global rate-distortion search, bounded seek offsets.
- Exact Music re-packing: retains every quantized nonzero coefficient. Uses the old format whenever re-packing would be larger. PCM equality tests are mandatory.
- Detailed preview uses the actual encoder/decoder and no uploaded private material.

## Other candidates
- CELT/Opus: energy/shape coding, band allocation, prediction and entropy coding are highly relevant. A full fixed-point decoder has not been cross-compiled or timed on PI32v2. An external Opus reference at 6 kb/s is included in the recording benchmark, not in firmware.
- QOA/ADPCM: simple, fast waveform prediction; QOA needs 3.2 bits/sample (25.6 kb/s at 8 kHz), so the capacity target is difficult.
- Codec2: excellent for narrow-band speech but its speech model is not a general music solution.
- Harmonic + noise/transient coding (HILN/SSC), noise substitution, short-window switching, spectral envelope quantization: promising for the next codec experiment. They are not implemented here; they can create new perceptual artifacts.
- Neural codecs: model storage and realtime inference are unresolved on this target.
- Lossless PCM compression cannot promise a fixed extreme bitrate. Exact Music re-packing is lossless only relative to the already-lossy Music stream.

## Evidence and reproducibility
- RFC 6716: https://www.rfc-editor.org/rfc/rfc6716.html
- CELT paper: https://arxiv.org/abs/1602.05526
- QOA specification: https://qoaformat.org/
- EBU SQAM: https://tech.ebu.ch/publications/sqamcd
- FM-1 platform: https://github.com/math0ne/fm1-chord/blob/main/spec/docs/01-fm1-platform.md
- Librosa recordings: https://librosa.org/doc/dev/recordings.html ; source and per-recording license at https://github.com/librosa/data/tree/6bdf74f2f0e5b1d3de450e52fe2a0b53e3d34a77/audio
- Run node tests/benchmark_vbr.js for synthetic tests. Real-recording workflow downloads only temporary public research inputs and reports 20-second excerpt results; no audio is committed or distributed. SNR is sample-domain accuracy, not a listening panel. The Opus reference includes Ogg overhead, unlike SENPAI payload sizes.
- For personal recordings, use the same local benchmark with a folder of Ogg files (requires FFmpeg), or compare in the Web Manager. Never upload personal audio to CI.
