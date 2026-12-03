---
title: "Browse edits are kept in an open wimlib handle until Save, not mirrored in the tree"
author: Zerojinny
date: 2026-12-03
branch: dev-1.3
cost: { minutes: 35, tokens: 1181503 }
id: l-af65930d
scope: repo
status: active
src: agent
touches:
  - MANUAL.md
  - CLAUDE.en.md
  - CLAUDE.md
  - phoenixpe/WimSmith.script
  - src/version.h
  - lang/en.ini
  - lang/ko.ini
  - src/net.cpp
  - src/net.h
  - MANUAL.en.md
---

## Decided
The browse tab no longer writes each edit. The first edit opens the WIM with write access and keeps that WIMStruct; every edit is wimlib_update_image on it in memory, and the listing / extract / open read from it, so the user sees exactly wimlib's result (merge, replace) without our own tree bookkeeping. [Save] is one wimlib_overwrite; the elevated case replays the collected commands in the helper.

## Tried and ruled out
Mirroring pending edits in the Node tree and sending all commands at save: needs a PC folder scan for added folders, path fix-ups on rename, and pending files could not be opened or extracted.

## Watch out
- A failed wimlib_overwrite may leave the WIMStruct unusable: SaveEdits reopens the file and replays `pending`.
- If another program changed the file after the first edit (write time != editedStamp), saving onto it is refused: the in-memory image points at the old file layout.
- Anything that shows another WIM / image, closes the window or restarts must call DropEdits first.

In the code: src/tab_browse.cpp RunUpdate / SaveEdits / SaveElevated / DropEdits, src/mainwin.cpp dropEdits.
