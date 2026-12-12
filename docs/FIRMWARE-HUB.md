# Firmware Hub submission preparation

Status: not submitted. Owner-reported physical testing of v1.1.4 with a populated bank passed the main installation, playback, persistence and firmware-switching paths; the empty-bank release candidate also passed owner testing; interrupted-update recovery remains untested.

## Public listing
- Name: SENPAI PLAYER
- Maker: kosshii01
- Category: other
- Intended release: v1.1.4
- Intended fixed identity: FM-1_114514 (confirm availability with the Hub before submission).
- Dedicated installer: https://kosshii01.github.io/senpai-player/
- License: GPL-3.0; no distributed music, samples or ROMs.
- Card: docs/card.png, 240×240. It is an illustrative mockup derived from the original firmware framebuffer, not a physical screenshot. The fictional title ISLANDERS.wav and labels 08/10, 1:14, 5:14 are display-only; actual time formatting is unchanged. If the Hub requests a literal screenshot, use a verified capture instead.
- The original assets/lcd-preview.png is preserved.

## Before publishing the candidate
Build the exact candidate package from source, verify its SHA-256, package identity, app/loader and bank validation. The public installer must match the final release. Do not claim real-hardware verification based on CI.
Test the exact release on a real FM-1:
- Back up projects/settings; keep a known-good firmware and recovery procedure. Installing SENPAI replaces the previous firmware and its embedded audio; other firmware settings may be incompatible or overwritten.
- Install from official V15; record USB name and reported identity.
- Install from another custom firmware; record source version and result.
- Leave SENPAI for another firmware; confirm that it can start the update loader normally.
- Check populated-bank playback, power-cycle persistence, silent startup, seek, repeat and bank verification.
- Check interrupted-update recovery only with a known-good recovery path and the exact package; do not claim this test if not performed.
- Record chip revision, tested package SHA-256 and date; support for both JEDEC IDs exists upstream but the new chip has not been physically verified here.

## Submission
https://thefirmwarehub.com/submit/
Use the dedicated installer rather than the Hub's one-click installation: users need to prepare an audio bank; a standalone release package contains no audio and shows the manager QR. Request "Install on its page".
The owner must submit, confirm the email and supply the actual ownership verification code for fmhub.json. Do not invent the code or test results.

## Candidate build artifacts
On the hub-release branch, GitHub Actions builds and tests v1.1.4 without deploying it to the public site. Download the FWSC candidate artifact and its SHA256SUMS.txt from the successful workflow run. It contains an empty audio bank and is for owner verification only until the checklist is complete.
For populated-bank tests, download the local-manager artifact, extract it, open a terminal in the extracted folder containing index.html and run `python -m http.server 8100 --bind 127.0.0.1`. Open http://127.0.0.1:8100/ in Chrome or Edge and prepare an audio bank there. The live public Manager remains v0.9.2 until the new identity has been verified.
For the Hub listing, use the exact empty-bank package and record its SHA-256; separately verify a personally populated package. The public GitHub release and Pages deployment must use the same candidate source after real-device verification.

## Owner-reported hardware tests (2026-12-12)
The owner confirmed an earlier successful v0.9.2 installation, playback and switch to another custom firmware (other firmware version unspecified).

For v1.1.4, the owner reports the following results on a physical FM-1:
- PASS: official V15 installed.
- PASS: V15 to SENPAI PLAYER v1.1.4.
- PASS: USB reports FM-1_114514.
- PASS: normal music playback with a populated bank.
- PASS: selected track retained after a power cycle.
- PASS: SENPAI PLAYER v1.1.4 to SLOOP 2.8.5.
- PASS: SLOOP 2.8.5 to SENPAI PLAYER v1.1.4.
- PASS (owner-reported): installation of the downloaded empty-bank release candidate, QR display, scanning the QR to open the manager, USB identity FM-1_114514, and switching to another custom firmware.
- NOT TESTED: recovery after an interrupted update.

Reported by the device owner; not independently witnessed. Physical chip revision, USB port name and tested package SHA-256 are not yet recorded. The owner reports testing the empty-bank candidate; its SHA-256 and the starting/return firmware versions have not yet been supplied. No claim of interrupted-update recovery testing. The populated-bank and empty-bank test paths are recorded separately. The candidate artifact is available at https://github.com/kosshii01/senpai-player/actions/runs/48961417673/artifacts/16611072108 ; retain the exact tested file and its SHA256SUMS.txt for the release. See https://thefirmwarehub.com/kb/ and https://thefirmwarehub.com/submit/ for the publication requirements.
