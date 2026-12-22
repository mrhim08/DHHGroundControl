@AGENTS.md
@TITAN_AGENTS.md

This repository is DHHGroundControl, DHH's fork of Titan Ground Control. Its own rules are in
[DHH_AGENTS.md](DHH_AGENTS.md), which wins over AGENTS.md and TITAN_AGENTS.md on remotes, sync, releases, branding,
AI, safety and outgoing data. It is long, so it is linked here rather than imported: list its sections with
`grep -n '^##' DHH_AGENTS.md` and read the ones your task touches before you edit, build, run, merge, push or release.
Record every change to a Titan or upstream file under its "Danh sách móc" section.

DHH builds send no usage statistics: `src/DhhPrivacy/TitanAnalyticsOff.cc` is compiled in place of the PostHog client
that TITAN_AGENTS.md describes. Keep it that way in every merge and feature.
