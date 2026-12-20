# Raising the profile limit above 256

Status: **PLAN, decided, POSTPONED**, written 2026-12-20, branch `Profile_Limit` (from
`ja2master` 4ef32b1fd). **Decided by the user 2026-12-20: P1-P8 all A** (512 profiles).
The implementation waits until the free profiles (238-254) run low (the user,
2026-12-20); then the branch is brought up to the newest `ja2master` first.

## 1. The request

The user wants to add several more vehicles. Every vehicle has its own profile
(its name, its soldier on the map), and the profile numbers are running out:
the last free one is 254.

## 2. How it is now

- `ProfileID` is one byte (`typedef UINT8 ProfileID`, `JA2Types.h`).
- `NUM_PROFILES` is 256 (`Soldier_Profile_Type.h`): the table
  `gMercProfiles[NUM_PROFILES]`, the script records and the profile loading use
  it.
- `NO_PROFILE` is 200 (`Soldier_Control.h`): "no profile". 200 is therefore not
  usable as a profile.
- `mercs-profile-info.json` has 237 profiles, 0-237 without 200; **238-254 are
  free (17)**; 255 is a valid index too, but untested.
- The soldier's own field is a `ProfileID`, but many other places hold a
  profile in a plain byte (`UINT8`):
  - **structures**: `SOLDIERCREATE_STRUCT::ubProfile` (`Soldier_Create.h`, the
    maps' placements), `ROTTING_CORPSE_DEFINITION::ubProfile`, the item's
    `ubOwnerProfile` (`Item_Types.h`), `FACETYPE::ubCharacterNum`,
    `MERC_HIRE_STRUCT::ubProfileID`, the laptop's `ubMercID`, the meanwhile
    scenes' `ubNPCNumber`, `Overhead.h` `ubLastQuoteProfileNUm`, the repair
    shop's `ubOwnerProfileId`, the editor's summary, `RPCSmallFaceModel`,
    the NPC quote records `ubTriggerNPC`, `ubTriggerNPCRec`;
  - **parameters**: about 66 functions take a profile as `UINT8` (`ubProfile`,
    `ubNPC`, `ubCharNum`, `ubMercID` ...);
  - **saves**: the soldier (`LoadSaveSoldierType.cc`), the soldier's creation
    data (`LoadSaveSoldierCreate.cc`), the corpse (`LoadSaveRottingCorpse.cc`),
    the item's owner (`LoadSaveObjectType.cc`) write the profile as one byte
    (`INJ_U8` / `EXTR_U8`); the profiles themselves are saved by walking the
    whole `gMercProfiles` table, so their count follows `NUM_PROFILES`;
  - **data files**: the maps (`SOLDIERCREATE_STRUCT` placements) and the NPC
    quote files (`npcdata/*.npc`, `ubTriggerNPC`) hold one byte.
- `ProfileID` appears about 535 times, `ubProfile` about 900 times, in 112 files.
- Lua reads `SOLDIERTYPE::ubProfile` as a number (`ScriptingExtensionsLua.cc`):
  a wider type needs no change there.
- No loop counts profiles in a byte up to `NUM_PROFILES` (checked); only
  `ItemStrings.cc` loops a `ProfileID` up to `VANILLA_NUM_PROFILES`, which stays
  below 256.
- A separate, smaller limit: the face's number `ubFaceIndex` is one byte too
  (faces 0-255). A new vehicle may share a face, so it is left as it is (P8).

## 3. The change

`ProfileID` becomes two bytes (`UINT16`) and `NUM_PROFILES` grows (P1). Every
place that holds or passes a profile takes `ProfileID` instead of `UINT8`, so
the compiler finds the rest (narrowing warnings). In the saves the profile is
written as two bytes; the maps and the NPC quote files keep their one byte on
the disk, read into the wider field.

What does not change: the profiles' files (portraits by `ubFaceIndex`, speech
and quotes by the profile's number, which may have more digits), the JSON
profile data (only its range checks), the scripts.

## 4. Decisions for the user

- **P1: the new limit.** *Decided 2026-12-20: A.* Each saved profile is 995 bytes
  (`MERC_PROFILE_SIZE`) and the save holds all of them: 256 = about 249 KB, 512 = about
  498 KB (+249 KB), 1024 = about 995 KB, 65535 = about 62 MB (a save today is about
  0.4-0.6 MB).
  - A: `NUM_PROFILES` 512 (profiles 0-511; the profiles' table and the save grow
    by about twice) *(recommended: room for many vehicles and characters, small
    cost)*.
  - B: 1024.
  - C: 65535 (the type's whole range; the table and every save much bigger).
- **P2: `NO_PROFILE`.**
  - A: stays 200 *(recommended: hundreds of places and the maps use it; 200
    stays a hole)*.
  - B: moves to the type's end (65535), 200 freed; every map placement and NPC
    record read from the disk converts 200 to it.
- **P3: the maps' placements.**
  - A: the map files keep one byte, so a map can name profiles up to 254 only;
    the new vehicles and characters are made by the code and JSON, not by maps
    *(recommended: no map conversion, the editor unchanged)*.
  - B: a new map format with two bytes (all maps converted, editor work).
- **P4: the NPC quote files** (`npcdata/*.npc`, who triggers a quote).
  - A: keep one byte (only the original NPCs trigger quotes) *(recommended)*.
  - B: two bytes and the files converted.
- **P5: the saves.**
  - A: the soldier, its creation data, the corpse, the item's owner, the hiring
    and the laptop's records write two bytes; a new game is needed (the
    project's rule: no save compatibility) *(recommended)*.
- **P6: the editor's profile field.**
  - A: limited to 0-254 while the maps keep one byte (P3 A) *(recommended)*.
  - B: the whole range (only with P3 B).
- **P7: a test.**
  - A: a test vehicle with a profile above 255 (e.g. 300, a copy of an existing
    vehicle's data) under the A9 testing switch, plus unit tests of the types,
    the save round trip and the JSON range *(recommended)*.
  - B: unit tests only.
- **P8: faces.**
  - A: `ubFaceIndex` stays one byte (faces 0-255; new vehicles may share faces)
    *(recommended)*.
  - B: two bytes too.

## 5. Stages (if all A)

1. **Types.** `ProfileID` to `UINT16`, `NUM_PROFILES` 512; every structure field
   and function parameter holding a profile to `ProfileID`; the narrowing
   warnings fixed. Build and the unit tests.
2. **Saves and data files.** The saves write the profile as two bytes (P5); the
   maps and the NPC quote files read their byte into the wider field (P3, P4);
   the save round trip unit tests.
3. **Data checks.** `MercProfileInfo` / `MercProfile` range checks up to
   `NUM_PROFILES - 1`, vehicles.json and the other files that name profiles; the
   editor field 0-254 (P6).
4. **Test vehicle.** Profile 300 for a copy of a vehicle under the A9 testing
   switch (P7); game check by the user: hire / drive / save / load / destroy.
5. **Docs.** This plan's status, `docs/vehicles-current-implementation.md`
   (how to add a vehicle above 255).

About 1-2 days. A new game is needed after it (no save compatibility).
