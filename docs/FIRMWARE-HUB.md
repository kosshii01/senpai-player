# Firmware Hub submission preparation

Status: listed at https://thefirmwarehub.com/firmware/senpaiplayer/. Owner-reported physical testing of v1.1.4 with a populated bank passed the main installation, playback, persistence and firmware-switching paths; the empty-bank release candidate also passed owner testing; controlled interrupted USB-update recovery also passed on the owner's FM-1.

## Public listing
- Name: SENPAI PLAYER
- Maker: kosshii01
- Category: other
- Published release: v1.1.4 (https://github.com/kosshii01/senpai-player/releases/tag/v1.1.4)
- Fixed identity: FM-1_114514 (Hub registration pending).
- Dedicated installer: https://kosshii01.github.io/senpai-player/
- License: GPL-3.0; no distributed music, samples or ROMs.
- Card: docs/card.png, 960×960 (owner-approved high-resolution redraw; original 240×240 preserved at assets/hub-card-240.png). It is an illustrative mockup derived from the original firmware framebuffer, not a physical screenshot. The fictional title ISLANDERS.wav and labels 08/10, 1:14, 5:14 are display-only; actual time formatting is unchanged. If the Hub requests a literal screenshot, use a verified capture instead.
- The original assets/lcd-preview.png is preserved.

## Verification procedure (reference for future releases)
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

## Archived candidate build artifacts
On the hub-release branch, GitHub Actions builds and tests v1.1.4 without deploying it to the public site. Download the FWSC candidate artifact and its SHA256SUMS.txt from the successful workflow run. It contains an empty audio bank and was used for owner verification. The verified release is now published.
For populated-bank tests, download the local-manager artifact, extract it, open a terminal in the extracted folder containing index.html and run `python -m http.server 8100 --bind 127.0.0.1`. Open http://127.0.0.1:8100/ in Chrome or Edge and prepare an audio bank there. The public Manager is promoted using the exact previously tested template artifact, with a checksum gate before deployment.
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
- PASS: interrupted USB update detected, update loader recognized after reconnect, same-tab recovery resumed, 100% completion, QR display and FM-1_114514 USB identity confirmed.

Reported by the device owner; not independently witnessed. Physical chip revision, USB port name, populated-bank package SHA-256 and the starting/return firmware versions for the empty-bank test are not yet recorded. The owner supplied the empty-bank candidate checksum from SHA256SUMS.txt (see below); the release workflow independently checked the binary and the GitHub release asset digest matches that checksum. The owner also confirmed every step of the controlled interrupted USB-update test; no external programmer was required in that reported test. The populated-bank and empty-bank test paths are recorded separately. The candidate artifact is available at https://github.com/kosshii01/senpai-player/actions/runs/48961417673/artifacts/16611072108 ; retain the exact tested file and its SHA256SUMS.txt for the release. See https://thefirmwarehub.com/kb/ and https://thefirmwarehub.com/submit/ for the publication requirements.

## Fixed empty-bank release asset
- Artifact run: 48961417673, artifact 16611072108, source commit 67d1b070408e151aea056fd19f270f42d9a10ba7.
- File: SENPAI-PLAYER-v1.1.4.fwsc
- SHA-256 (owner-supplied checksum file): `be424fb5605630a2e5ef426e2309c28b1a12a26866b15a4e53f6751f5c6c025f`.
- The published release asset matches this hash. Do not substitute a subsequent rebuild unless its hash matches; otherwise retest.

## Completed interrupted USB-update test (owner-reported)
Fully charge the FM-1; back up projects and retain a known-good V15 and the existing recovery environment. Use the local-manager artifact from the same run (16610862920), a clean browser profile and an empty audio bank in Music mode. Confirm its prepared package SHA-256 matches the above before writing. Start a normal update from working firmware. For the controlled Hub-required test, disconnect USB once only after the update loader is active and Writing is in progress; keep device power on. Wait for the installer to report interruption, reconnect, leave the same browser tab open, detect the OTA device again, explicitly consent to resuming the same package and retry. Confirm successful restart, FM-1_114514, empty-bank QR and verified bank status. If resume fails, use the documented USB rescue and then the known-good recovery setup only as needed; record recovery separately from normal resume. See https://thefirmwarehub.com/kb/ and https://thefirmwarehub.com/tools/rescue/. Result: all seven checks reported successful on 2026-12-12. The exact hash of the package used in this interruption test was not separately supplied.
