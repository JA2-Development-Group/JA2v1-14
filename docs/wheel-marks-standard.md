# Wheel marks: the standard for wheeled vehicles

Date: 2026-12-23. Branch: `Additional_Animations`. Status: **the mark decided by the user
2026-12-23: A + B + C** (section 4). No vehicle is changed yet: one more analysis comes first.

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

## 3. The standard: A + B + C

One side of the wheel dusty, as after standing in dried mud. In tyre radii (1 = the tread), so it
fits any wheel; the side wall goes from the rim's edge (0) to the tread (1):

- **side wall:** an arc of 150 degrees, from 0.08 to 0.55 of the side wall, ragged edges, narrower and
  fading towards its ends, strength 0.65;
- **rim:** the same side faintly dusty, strength 0.28, not the hub;
- **opposite side:** the rim's edge a little darker; a second, short arc of 40 degrees at 165 degrees
  from the first, nearer the rim, strength 0.45;
- **never on the tread** and never across the whole disc;
- **colour:** dust brown, linear (0.46, 0.36, 0.22). The contrast is to the vehicle's own black
  rubber, so it does not depend on the map or the light;
- each wheel starts at another angle; a double tyre is one wheel; a spare wheel gets no mark;
- **a whole turn in the phases** (16, 22.5 degrees each: about one a game step), since the mark is
  one-sided. The present files hold half a turn;
- the axles as in the Tigr-M's stage B3: the pivot on the rim's fitted centre, the tyre made round.

Needed in the game: vehicles.json `"trackLink"` is the whole circumference; its upper limit of 2
metres has to be raised (Tigr-M 3.24, a truck's about 4). No other code. The size of a file with
16 phases stays the same; the M1025's grows from 8 to 16.

## 4. Decisions

**K1. The mark. Decided 2026-12-23: A + B + C.** The others were: B (without the second arc), A, C or one of the eight.

**K2. Vehicles** (open until the analysis is done). A: the Tigr-M and the M1025 repainted first, checked in the game, then the M923A2
with it from the start *(recommended)*. B: only the M923A2 and later ones.
