# Wheel marks: the standard for wheeled vehicles

Date: 2026-12-23. Branch: `Additional_Animations`. Status: **the marks decided by the user
2026-12-23: A + B + C (section 4) and D, mud in the tread (section 5), for all wheeled vehicles.**
Made on the Tigr-M, the M1025 (section 6) and the M923A2, checked in the game by the user 2026-12-24.

The user: the four marks of the Tigr-M (and the two of the M1025) look like a propeller or snow
chains in some light. Eight other marks proposed (a picture, 2026-12-23); one of them to be chosen as the
standard for every wheeled vehicle, the M923A2 truck next.

## 1. Why the present marks look like a propeller

- they run from the hub over the rim **and** the tyre to the tread, so the whole disc turns as blades;
- they repeat every 90 (Tigr-M) or 180 degrees (M1025), as blades do;
- they change about 3 times as many pixels a step as a one-sided mark (table).

A second finding: the game draws a new wheel picture every 3/13 m, for the Tigr-M every **25.6
degrees** of the wheel. A mark that repeats after an angle P jumps by 25.6 / P of its own pattern;
near one half the eye cannot tell forward from backward. So a **one-sided** mark is best.

## 2. The trial

All eight and the present ones on the Tigr-M's wheels, at the game's size, 16 phases of a whole turn,
3 directions, on grass, sand and in the dark (`E:/ToBeMerged/Animations/VEHICLES/wheel_marks/`:
`marks.py`, `trial.py`, `sheet.py`, `panel.py`). "Change": the mean change of a wheel pixel from one
phase to the next. "Step": the game's step as a part of the pattern (small is good, 0.5 is the worst).

| Mark | Change | Step | In the game's size |
|---|---|---|---|
| present, four | 15.8 | 0.28 | propeller |
| 1 crescent | 6.2 | 0.07 | the clearest turning, but like a white-wall tyre |
| 2 bolts | 4.6 | 0.36 | points of one pixel, they flicker |
| 3 two wedges | 6.5 | 0.14 | still a propeller, a small one |
| 4 broken ring | 7.4 | 0.28 | a ring from afar, the gaps flicker |
| 5 tread | 6.0 | 0.07 | natural, but vanishes for a third of a turn |
| 6 arc | 4.3 | 0.07 | clear and calm, a little thin |
| 7 uneven fields | 5.7 | 0.07 | readable, reads as damaged paint, partly a propeller |
| 8 dashes | 4.3 | 0.07 | clear, but looks painted on |
| A: arc of dust | 4.6 | 0.07 | 6 with ragged edges and fading ends |
| **B: A and faint dust on the same side of the rim** | 5.1 | 0.07 | **natural and readable** |
| C: A and a short second mark opposite | 5.3 | 0.07 | busier, turning less smooth |
| **A + B + C** (the user's idea) | 6.1 | 0.07 | natural as B, turns the most visibly of the three |

(The step of 3 is that of its two nearly opposite wedges. A + B + C was measured in a second run, in which A had 4.7, B 5.3, C 5.5.)

## 3. The standard: A + B + C + D

One side of the wheel dusty, as after standing in dried mud. In tyre radii (1 = the tread), so it
fits any wheel; the side wall goes from the rim's edge (0) to the tread (1):

- **side wall:** an arc of 150 degrees, from 0.08 to 0.55 of the side wall, ragged edges, narrower and
  fading towards its ends, strength 0.65;
- **rim:** the same side faintly dusty, strength 0.28, not the hub;
- **opposite side:** the rim's edge a little darker; a second, short arc of 40 degrees at 165 degrees
  from the first, nearer the rim, strength 0.45;
- **tread (D):** one patch of dried mud over the whole width at the arc's angle, about 110 degrees, ragged
  and fading ends, and a second one of 40 degrees at 165, 0.7 of its strength; strength 0.45 in the
  grooves, 0.18 on the blocks' tops;
- the outer side wall between the arc and the tread stays black; never across the whole disc;
- **colour:** dust brown, linear (0.46, 0.36, 0.22). The contrast is to the vehicle's own black
  rubber, so it does not depend on the map or the light;
- each wheel starts at another angle; a double tyre is one wheel; a spare wheel gets no mark;
- **a whole turn in the phases** (16, 22.5 degrees each: about one a game step), since the mark is
  one-sided. The present files hold half a turn;
- the axles as in the Tigr-M's stage B3: the pivot on the rim's fitted centre, the tyre made round.

In the game vehicles.json `"trackLink"` is the whole circumference; its upper limit was raised from 2
to 6 metres (Tigr-M 3.22, M1025 2.57, a truck's about 4). No other code. The size of a file with
16 phases stays the same; the M1025's grows from 8 to 16.

## 4. Decisions

**K1. The mark. Decided 2026-12-23: A + B + C.** The others were: B (without the second arc), A, C or one of the eight.

**K2. Vehicles. Decided 2026-12-23: A,** the Tigr-M and the M1025 repainted first (section 6), checked in the
game, then the M923A2 with it from the start. The other was: only the M923A2 and later ones.

## 5. Marks on the tread (analysis, 2026-12-23)

The user: eight more proposals (a picture), only on the tread's top; do they help, over a part or the
whole width, on the M923A2 and on the small wheels, together with A + B + C? Trial:
`E:/ToBeMerged/Animations/VEHICLES/wheel_marks/tread/`, three vehicles (M923A2, M1025, Tigr-M), 8
directions, 16 phases, at the game's size; a simulation, not checked in the game.

**Why the tread matters.** Seen exactly from the front or the back only the tread is left of a wheel, and there A + B + C
adds almost nothing. A step's mean change of a wheel pixel, straight from the back / from the front:

| | M923A2 | M1025 | Tigr-M |
|---|---|---|---|
| no marks | 2.6 / 2.4 | 1.7 / 2.3 | 3.3 / 4.0 |
| A + B + C | 2.6 / 2.5 | 2.2 / 2.5 | 4.1 / 4.3 |
| **A + B + C + tread (Ga)** | **5.6 / 6.4** | **3.5 / 5.3** | **5.8 / 8.6** |

**The eight patterns alone,** the change a step they add to the bare wheel, mean of the 8 directions
and 3 vehicles, a part of the width and the whole of it. "Repeat": after how many degrees the pattern
repeats; the game's step is 22.4 degrees of the wheel (M923A2), 25.6 (Tigr-M), 30.9 (M1025). A repeat
near the step or its half stands still or runs backwards.

| Pattern | Part | Whole | Repeat | In the game's size |
|---|---|---|---|---|
| **1 blotch** | 0.9 | 1.8 | none | **natural; the whole patch travels, no false turning** |
| 2 slants | 0.9 | 2.2 | 16 | the strongest, but a painted stripe; jumps |
| 3 centre line | 0.3 | 1.5 | 24 | on the truck runs slowly backwards |
| 4 segments | 0.7 | 1.5 | uneven | readable, looks like paint |
| 5 steps | 0.4 | 0.8 | 22 | on the truck stands still |
| 6 two streaks | 0.6 | 1.1 | none | clear only at the ends |
| 7 zigzag | 0.6 | 0.7 | 20 | falls apart into points |
| 8 dashes | 0.5 | 1.3 | 10 | melts into one spot |

The whole width does about twice as much as a part (1.3 to 5 times): a part is 2-4 pixels wide.

**With A + B + C,** mean of the 8 directions (M923A2 / M1025 / Tigr-M): A + B + C 4.1 / 4.2 / 5.1;
with the tread patch Ga 5.8 / 5.5 / 6.9; stronger (Gb) 6.5 / 6.1 / 7.4; the whole tread covered (Nd) 6.9 / 6.4 / 7.0.
The stronger ones make a part of the wheel as bright as the ground: the round outline looks bitten.

**The addition D, "mud in the tread" (Ga):** pattern 1 over the whole width, at the same angle as
the arc A, so it reads as one patch of dried mud:

- about 110 degrees, ragged and fading ends, and a second, short one (40 degrees, 0.7 of the strength) at 165;
- strength 0.45 in the grooves, 0.18 on the blocks' tops, which wear clean; same dust brown;
- the outer part of the side wall between the arc and the tread stays black, so the outline stays round.

No code, no more files: the same wheel pictures, painted at the render. The night was not tried here;
to be looked at in the game.

**K3. The tread. Decided 2026-12-23: A,** A + B + C + D for all wheeled vehicles. The others were: D only
on the big wheels; without D.

## 6. The Tigr-M and the M1025 (made 2026-12-23, checked in the game 2026-12-24)

- `tools/blender/wheel_marks.py` paints A + B + C + D on the wheels (`wheel_*`) of any vehicle prepared
  for `render_tank_32.py --gear`: rim and tyre radius given, each wheel its own starting angle, the phase
  a whole turn, `--round` for tyres off their axles. Then `--gear 16`, `pack_gear.py`, `"trackLink"`.
- **Tigr-M:** `--rim 0.1195 --radius 0.1925`, trackLink 3.22; new `tigr_trk` and `tigr_dark_trk`. The older
  marks `tigr_equal`, `tigr_dark_equal` are half a turn a cycle: they need trackLink 1.62.
- **M1025:** `--rim 0.1 --radius 0.1765 --round`, trackLink 2.57, now 16 phases; new `m1025_trk`. Its classic
  palette makes everything about half as bright, so its dust is painted twice as bright (`--dust
  0.92,0.72,0.44`); with the plain dust the turning was hardly seen. `m1025_strong` keeps the older marks:
  trackLink 1.29.
- Only the wheel pictures changed, the hulls stay as they were. Checked on the packed pictures: the
  wheels' outline moves by 1-3 pixels over all phases, but for a sliver of the M1025's wheel behind the
  body in one direction, as in its old pictures.
- Work files: `E:/ToBeMerged/Animations/VEHICLES/hummers/` (`std_run.sh`, `std_pack.py`, `std_check.py`,
  `tigr/std`, `m1025_std`); the former wheels in `E:/JA2_Release1/backup_wheels_before_new_marks_2026-12-23`.
