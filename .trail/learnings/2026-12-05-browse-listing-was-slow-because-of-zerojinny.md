---
title: "Browse listing was slow because of our own tree building, not wimlib"
author: Zerojinny
date: 2026-12-05
branch: dev-1.3
cost: { minutes: 25, tokens: 285404 }
id: l-fba618da
scope: repo
status: active
src: agent
touches:
  - CLAUDE.en.md
  - CLAUDE.md
  - phoenixpe/WimSmith.script
  - src/version.h
  - lang/en.ini
  - lang/ko.ini
  - MANUAL.en.md
  - MANUAL.md
  - src/mainwin.cpp
  - src/mainwin.h
---

## Decided
Measured on a 197,044-entry install.wim: wimlib open 31 ms, wimlib reading and walking the image ~0.3-0.4 s, our per-entry callback 4.5 s. The callback now finds a parent folder in a hash map by its path and adds a folder without searching its siblings (wimlib lists every folder once, parents first), and keeps the write time and attributes as numbers, turned into text only for the rows drawn. The callback now takes 0.27 s; the whole listing went from about 5 s to 0.6 s.

## Tried and ruled out
Blaming wimlib or the file size: wimlib's own part was under half a second.

## Watch out
- Node::Child scans the siblings with a case-insensitive compare: fine for one lookup, quadratic when used for every entry (WinSxS has tens of thousands of folders).
- Formatting dates per entry (time zone conversion + swprintf) costs seconds on big images; format in LVN_GETDISPINFO.

In the code: src/tab_browse.cpp OnEntry / ListContext::dirs, Row::Time / Attr and Node::Time / Attr in src/tab_browse.h.
