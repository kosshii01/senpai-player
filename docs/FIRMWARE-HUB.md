# Firmware Hub submission preparation

Status: not submitted, not physically verified for the proposed release.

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

## Owner-reported hardware test (2026-12-12)
The owner reports successfully installing SENPAI PLAYER on a real FM-1, running it, and switching to another custom firmware. Exact SENPAI version/package identity and the starting/return firmware versions remain to be confirmed. This is not yet a verified test of the v1.1.4 release candidate or all Hub-required paths.
