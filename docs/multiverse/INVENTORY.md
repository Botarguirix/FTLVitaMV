# Multiverse 5.5.1: inventory and stages

Counted from the mod's own data (not included in this repository). `hyperspace.xml` has 66 sections and 695 distinct
tag names. The difficulty grades are a judgement from the tag names and counts, not from having built any of it.

## Load test (engine without Hyperspace support, Vita3K only)

The patched data converts to a ~1.03 GB PAK, loads in about 1 s and plays a fight with a stock ship.

## Sections by weight

| Section | Distinct tags | Uses | What it asks of the engine |
|---|---|---|---|
| ships | 217 | 12083 | ship list, room art and animations, icons, unlocks, hidden augments, crew limits |
| crew | 246 | 10635 | new races: stats, sounds, activated powers, temporary stat boosts |
| store | 30 | 6885 | custom stores and categories |
| augments | 190 | 6172 | stat boosts (shared with crew), crew and drone targeting |
| events | 48 | 3206 | requirements and variables, extra ships and fleets |
| achievements | 14 | 2139 | custom achievements |
| others (60) | | | drones, boss, custom systems (temporal), victories, many one-line UI options and fixes |

## Proposed stages

| Stage | Content | Difficulty |
|---|---|---|
| A | Read `hyperspace.xml`; custom ship list in the hangar, unlocks, hidden augments, crew limits | medium |
| B | Event variables and requirements (`variable`, `metaVariable`, `req`) | medium |
| C | Custom stores | medium |
| D | New races, without powers: stats, art, sounds | medium |
| E | Stat boosts and activated powers (crew and augments) | high |
| F | Custom systems, drones and boss | high |
| G | Lua: 50 files, ~7000 lines, 37 `Hyperspace.*` objects, 28 internal event hooks | very high |

A to D already change what a player sees. E to G decide whether Multiverse plays as intended.

## Conversion leftovers

Six menu images of the tutorial button (the art is different in the mod), two `.ogg` files that fail to decode, and
56 files skipped by type (fonts sources, scripts).
