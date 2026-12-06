---
title: "wimlib is downloaded in one tested version and checked by its SHA-256, no longer the newest one"
author: Zerojinny
date: 2026-12-06
branch: dev-1.3
cost: { minutes: 27, tokens: 323360 }
id: l-27f99378
scope: repo
status: active
src: agent
touches:
  - CLAUDE.en.md
  - CLAUDE.md
  - phoenixpe/WimSmith.script
  - src/version.h
  - src/tab_browse.cpp
  - src/tab_browse.h
  - src/libs.cpp
  - build.bat
---

## Decided
WimSmith downloads only the wimlib release it was tested with, and refuses the zip unless its SHA-256 matches the value in the code. The DLL is also loaded by the elevated helper, so an unchecked download ran as administrator; picking the newest link from the wimlib.net page also broke on page changes and gave different versions over time. wimlib.net publishes no hashes: the value was taken from the 1.14.5 zip, whose DLL is byte-identical to the one in use before.

## Tried and ruled out
Keeping "newest version" as a fallback when the pinned download fails: an unverified fallback undoes the check.

## Watch out
- Updating wimlib: change the version and the SHA-256 together, and txt_WimlibVersion of the PhoenixPE plugin.
- This replaces "downloaded (newest version)" of the Nov 6 learning about lib\.

In the code: src/libs.cpp WimlibTested, WimlibZipSha256, Sha256File (BCrypt; build.bat links bcrypt.lib), DownloadWimlib; text lib.bad_hash.
