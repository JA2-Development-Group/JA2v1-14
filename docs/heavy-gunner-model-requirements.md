# Heavy minigun character: requirements for the 3D models

Date: 2026-12-12. Branch: `Additional_Animations`. Status: **requirements**,
stage 2 of docs/heavy-gunner-character-analysis.md (variant C).

Three separate models: the **body in its armoured suit** (the only rigged
part), the **ammunition backpack** and the **M134 minigun** (rigid props).
The ammunition belt is made by us in Blender (section 5). The models may be
made by hand, bought, or generated (image-to-3D, section 7); the
requirements are the same.

What we do ourselves in Blender, not needed from the model's author:
decimation, the rig and weights, the animations, cutting the barrel cluster
off a welded gun, the marker points (empties) if missing, the belt, the
scale in the game.

## 1. All models

- **Files**: `.blend` (Blender 5.x) preferred, else `.glb` (glTF with the
  textures inside) or `.fbx` with the textures beside it. One file per model
  or one file with the three as separate, named objects.
- **Units and axes**: real metres; Z up; the character and its props face
  **-Y** (front), so the character's right hand is at -X and its left
  hand at +X (Blender's front view looks from -Y: the character's right
  hand on the viewer's left).
  Transforms applied (scale 1, no rotation). Another orientation is not a
  problem, only to be named in the hand-over.
- **Origin**: body: on the ground between the feet; backpack: the middle of
  its face that touches the back; gun: on the barrels' axis at the gun's
  balance point (where it is held at the hips).
- **Materials**: PBR (base colour, roughness, metallic, normal map) is fine;
  **no lighting or shadows baked into the base colour** (our render lights
  the model; baked light doubles the shading); no emission, except the
  optional lamps or indicators, kept as separate materials.
- **Textures**: 2048-4096 px (4096 for the body); 8192 gains nothing.
- **Detail that survives**: the character is about 80-150 pixels high in
  the game (1.3-2.0 times a big male); a detail smaller than about 1/80 of
  the height (2.5 cm) disappears. What reads: big shapes, armour plates,
  strong contrast between parts (dark suit, lighter plates, black gun,
  olive backpack), clear outlines. Fine stencils, small labels, thin wires
  and antennas only cost polygons.
- **Polygons**: as delivered, any (we decimate); after our clean-up the
  body 50-200 k triangles, each prop 20-80 k.
- **Clean mesh**: no hidden inner geometry, no duplicate shells, no loose
  floating bits (each thin strap, cable or pouch joined to the surface it
  lies on), normals outward.

## 2. Body in the armoured suit (rigged)

- **One mesh**: the suit is the body; no man under the armour, no separate
  helmet or plates floating on top (joined into the one mesh; pieces that
  must move rigidly with one bone, e.g. the helmet, may stay separate
  objects, named).
- **Pose: A-pose**: arms about 45 degrees down from horizontal, elbows
  straight or slightly bent, **hands open**, fingers together, palms down;
  legs straight, **feet about shoulder width apart**, toes forward; head
  straight forward. Symmetric left / right.
- **No weapon, no backpack** in the model; the harness or straps the
  backpack hangs on belong to the body (they move with the torso); the
  back leaves a flat place where the backpack sits.
- **Joints readable**: armour plates must not bridge a joint (shoulder,
  elbow, hip, knee): they end before it, with a softer gap (cloth, rubber)
  over the joint, so bending does not tear or pierce the plates. Between
  the legs and under the arms a clear gap in the A-pose.
- **Size and build**: a big, heavily armoured soldier, real height about
  1.95-2.10 m with the helmet, broad shoulders, as the game's big male
  build; the game's size is set later at packing (1.3-2.0 times, tests in
  the game), not by the model.
- **Front and back consistent**: the back fully modelled (it is seen in
  half of the 8 directions), not a guess of a single front picture.
- **Colours**: plain areas per part (suit, plates, helmet, visor, gloves,
  boots), few strong tones; the visor dark or tinted, not a mirror.

## 3. Ammunition backpack (rigid prop)

- A separate model, real size about 0.55-0.65 m high, 0.40-0.50 m wide,
  0.25-0.35 m deep (a box-like drum container), fitting the body's back.
- No straps of its own crossing the body (they are on the body).
- **Marker points** (empties, or we place them): `pack_mount` (the middle of
  the face on the back), `belt_out` (where the ammunition belt leaves it,
  usually low on the side of the gun's hand).

## 4. M134 minigun (rigid prop)

- A separate model, real size: the gun about 0.80 m long with the barrels,
  **three thick barrels in triangular clamps** (user's choice, 2026-12-12,
  from three concept versions: six barrels, three in triangular clamps,
  three in round clamps). At 30-50 pixels six barrels merge into one
  cylinder; three thick ones show as two lines with a gap, and the
  triangular clamps turn with them, so the outline changes every frame and
  the spin is visible. The pattern repeats every 120 degrees: a step of
  about 20-30 degrees per frame (under 60, no strobe effect). The cluster
  is rebuilt in Blender from simple shapes (three cylinders, the clamps),
  so the barrels' thickness, spacing, length and the clamps are numbers,
  tried on test renders at the game's scale; a handheld version: a rear spade or pistol grip and a front
  vertical handle (or a carry handle on top), a feed chute on the side.
- **Parts as separate objects** (if the model is welded, we cut them):
  `gun_body` (receiver, motor, grips) and `barrels` (the six barrels with
  their clamps, its origin **on the rotation axis**, the axis along the
  barrels), so the cluster can spin in the firing animation.
- **Orientation**: the barrels along -Y (forward, as the body faces),
  level.
- **Marker points** (empties, or we place them): `grip_R` and `grip_L`
  (where each hand holds it: the hands are posed to them by IK), `muzzle`
  (the middle of the barrels' ends: bullets and the flash start there),
  `feed` (where the belt enters), `mount` (the point held at the right hip).
- Colours: black / dark grey metal, a lighter or brass detail (the feed,
  rounds) for contrast.
- **The feed is on the gun's right side** (the brass module; the concept's
  top view had it mirrored at first, fixed): with the gun at the right hip
  it faces outwards, so the belt runs from the backpack's right exit along
  the right hip straight to it, not between the body and the gun.

## 5. Ammunition belt (optional, made by us)

- In Blender: a curve from the backpack's `belt_out` to the gun's `feed`,
  with one link (a cartridge in its link) repeated along it (array along
  the curve), so it follows the gun and the backpack by itself.
- From the model's author at most **one link** as a small model (a
  cartridge in its link, real size about 7.62 x 51 mm); otherwise we make
  it.

## 6. What we add in Blender (for planning)

- Rig: rig.py (decimation, armature from the measured joints, automatic
  weights) or an auto-rigger (Mixamo / the generator's) retargeted to our
  armature; a gun bone at the right hip; IK hand targets on `grip_R` /
  `grip_L`; the backpack parented to the spine (Child Of).
- Animations: idle (breath, small sway, 8-12 frames, looping), walk (heavy,
  short steps, 10-12 frames as big male's 12), fire (braced, recoil shake,
  barrels spinning, flash, 6-8 frames, looping).
- Render: 8 directions, the game's character camera, 4 times the biggest
  size to be tried; colour, shadow and flash passes; muzzle points per
  frame.

## 7. Generating the models (image-to-3D)

- **Three generations, three pictures**: the armoured body alone (A-pose,
  open hands, no gun, no backpack), the backpack alone, the minigun alone.
  A generator welds everything in a picture into one mesh: a gun in the
  hands would be fused with them (the hardest case for rigging,
  docs/heavy-gunner-character-analysis.md, variant A).
- Pictures: the whole object on a plain background, even light, no strong
  shadows; for the body several views (front, side, back) if the tool takes
  them, else the back is guessed.
- Settings as for the M1A2 (2026-12-12): PBR textures, the highest mesh
  quality, textures on, no low-poly, texture 4096 (2048 enough); a
  de-lighting / remove-lighting option if offered.
- Expect and allow for: one welded mesh per generation (we cut the barrels
  and place the points), too many polygons (we decimate), proportions to
  check against the real sizes above, thin parts (straps, antennas) broken.

## 8. Checklist before handing a model over

- [ ] Body: A-pose, open hands, feet apart, no gun, no backpack, back
      modelled, plates not bridging joints, about 2 m tall, faces -Y.
- [ ] Backpack: separate, real size, fits the back.
- [ ] M134: separate, about 0.8 m, barrels along -Y; barrels a separate
      object if possible; grips, muzzle and feed recognisable.
- [ ] No lighting baked into the textures; textures 2048-4096.
- [ ] Metres, Z up, transforms applied; files named.
- [ ] Reference pictures (front, side, back) of the intended look beside
      the files.
