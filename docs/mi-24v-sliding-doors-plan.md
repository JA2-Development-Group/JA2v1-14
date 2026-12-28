# Mi-24V: sliding doors, the cabin with its operator and the winch

Analysis and plan, 2026-12-27, on `Additional_Animations_Airplanes`. It follows stage G3 of
docs/mi-24v-hind-e-pipeline-plan.md (soldiers go down ropes out of the helicopter itself).

The user wants the soldiers to leave through side doors, not from under the hull: doors that slide as a van's on both
sides, behind them the cabin with an operator, the rope from a winch over the door. That the real Mi-24V has other
doors is known and accepted.

## 1. Result of the analysis

It can be done with the model fragment "Only Soldier, winch, door" and our present Mi-24V. Tried in Blender on both sides:

- The fragment is one welded mesh of 2.6 million triangles. Door, cabin, operator and winch cannot be picked as parts, but
  they can be cut out by region, as nothing of the door reaches into the opening.
- Our hull has the seams of a door with two windows on both sides, ahead of two more windows. The opening fits these seams;
  the open door covers the rear two windows and ends at the wing.
- The door is our hull's own panel, cut out along its seams and moved back. Its camouflage matches by itself, and closed
  it is the hull as it is now. From the fragment come the opening's frame, the cabin, the operator and the winch,
  mirrored for the left side. They are stretched by about 15 % in length; at the game's size this cannot be seen.
- The colours go through the same grade as the hull (`standard-e`). In the hull's shade the cabin is nearly black at the
  game's size, so it needs some light of its own.
- The opening is about 40 x 35 pixels in the game, the operator about 30 high.

## 2. Nothing is rendered again

The drop uses two directions of the hull only (`HELI_DROP_HULLS`, since the MH-47E `"dropDirections"` of vehicles.json), and only the side towards the viewer is seen: the right
door when it faces right, the left one when it faces left. One new layer `<hull>_dor` is enough: 2 directions x 8 phases,
small pictures of the door's surroundings, drawn right over the hull (made with 16 phases, it moves more smoothly). The hull, wheels, rotors, gun, missiles and shadows
stay as they are. While the doors are shut the layer is not drawn.

## 3. The rope and the soldiers

- The original animation (`HELIDROP`) has the soldier and 100 pixels of rope in one picture. The hull is drawn over it now;
  with the doors he has to be drawn over the hull, under the main rotor.
- At the lowest hover allowed (55 pixels) the winch is higher above his spot than this rope is long, by an estimated 35
  pixels (to be measured on the final model). The game draws the missing rope, and the soldier's picture starts that much
  higher and comes down to its place while he slides.
- `"ropePoint"` in vehicles.json moves to the winch's hook; as the visible side changes, its distance to the side follows
  the hull's direction.

Order: it hovers over the first spot, the door opens (about 0.8 s), the operator is seen, the rope goes down, the soldier
crouches in the doorway, goes onto the rope and slides down; the next one follows. After the last the rope goes up, the
door shuts, it climbs. ESC and the loss of the helicopter end it at once, as now. Skyrider's drop stays as it is.

## 4. Decisions

| | Question | Options | Recommended |
|---|---|---|---|
| D1 | The door | A: our hull's own panel. B: the fragment's door, its camouflage differs from the hull's | A |
| D2 | Light in the cabin | 1: none. 2: medium. 3: strong | 2 |
| D3 | How a soldier comes out | A: crouches in the doorway, then goes onto the rope. B: comes down from under the winch at once | A |
| D4 | Where the doors open | A: only during the drop, 2 directions. B: also on the ground when soldiers get in and out, 32 directions | A |

**Decided 2026-12-27:** all as recommended.

## 5. Stages

1. **D-B1** the final cut: clean edges, the winch's brackets, the end of the door's way at the wing.
2. **D-B2** the pictures: 2 directions x 8 phases, the layer `mi24_dor`.
3. **D-G1** the game: the layer, the doors' state, the soldier over the hull, the longer rope, the order of it all; tests and
   a run without a window; then the user's check in the game.

## 6. As built

All stages done and verified in the game by the user, 2026-12-27.

- **Pictures:** `mi24_dor.png` + `.png.json`, 32 small frames: the hull's direction 4 (its right door), then 20 (its left
  one), x 16 phases, the last one open. `d1/door.py` builds the model, `d1_run.sh` renders it, `d1_pack.sh` packs it
  (`pack_helicopter.py --doors`): only what differs from the shut hull is kept, with the hull's grade and palette. The winch
  comes out of the hull while the door opens; the hook and the operator's hand stay inside until the door is past them.
- **Data:** `"ropePoint"` [3.26, 1.1, 2.03] is the winch's hook on the right side, mirrored by the game for the left one;
  `"doorway"` [0.05, 0.79, 0.5, 0.53] the opening around it, [back, front, down, up] metres.
- **Order:** it hovers, moves the last few pixels so that the rope is exactly over the spot, the door opens in 1 s, the rope
  goes down 1.1 s while the soldier comes from behind the door and crouches beside the operator, then he slides down. That
  time is the start of the animation `HELIDROP`, in which he would only appear from an edge; nothing of it is changed.
- **The rope:** the soldier's picture starts at the winch and comes down to its own place until he jumps (frame 54); the rest
  of the rope is a line from the hook to the rope in his picture. The rope is up before the helicopter moves on; up to 5
  tiles it slides with an open door, for a longer way the door shuts first.
- **Drawing:** he is drawn with the helicopter, after its hull and missiles and before the main rotor, so also over things on the
  ground that stand in front of him, until he stands up.
- **End:** rope up, door shut, then it climbs. ESC, the helicopter's loss and the 45 s limit end it at once; the door shuts on the
  way up. Nothing of it is saved (the save version stays 124). Without `_dor` a helicopter lets them down as before (G3).
- **With the crew alone** the box above enemies has its two drops greyed out: both pilots stay aboard, since a helicopter flies
  only with its whole crew (docs/helicopter-standard.md, section 1).

Trial files: `E:/ToBeMerged/Animations/VEHICLES/helicopters/mi24/d1/` (`door_try.py`, `film.py`). The film in it is put
together from the trial's pictures and the game's own frames; nothing has been run in the game.
