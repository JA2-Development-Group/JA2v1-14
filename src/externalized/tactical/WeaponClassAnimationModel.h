#pragma once

#include "Json.h"

#include <string_theory/string>

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

// One weapon class of weapon-class-animations.json (docs/weapon-class-animations-plan.md,
// A4-A7): the weapon types it covers and the animation files it replaces. A
// character holding a weapon of the class gets the class file instead of the
// base file, in every state using the base file; a file without a replacement
// stays (the rifle files, A5).
struct WeaponClassAnimationModel
{
	ST::string name;
	std::vector<uint8_t> weaponTypes; // GUN_* (WeaponModels.h)
	// base file -> class file, as the paths of the animation files ("anims/s_merc/s_sr_aim.sti")
	std::vector<std::pair<ST::string, ST::string>> files;
	// per file of files (same order): the frames per direction the class file
	// has after the base file's ones, 0 for none (docs/dual-burst-simultaneous-plan.md, D2:
	// the pair frames of a dual burst)
	std::vector<uint8_t> extraFrames;
	// a fallback class (docs/dual-burst-simultaneous-plan.md, original look):
	// its file is used for a weapon type only where no normal class of the type
	// in use replaces the same base file; a weapon type may be in one normal
	// and one fallback class; "enabled": false in game.json leaves it on
	bool fallback = false;

	// The longest path of an animation file (AnimationSurfaceType::Filename).
	static constexpr size_t MAX_FILE_NAME = 49;
	// The most extra frames per direction of a class file.
	static constexpr unsigned MAX_EXTRA_FRAMES = 10;

	// The whole file; a DataError for an unknown weapon type, a weapon type in
	// two classes, a class name twice, a path too long, a base file twice in
	// one class or extra frames over MAX_EXTRA_FRAMES. A file is the class file's
	// path, or { "file": path, "extraFrames": N }.
	static std::vector<WeaponClassAnimationModel> deserializeAll(JsonValue const& json);

	// GUN_* of a weapon type name as in weapons.json's "internalType" (SMG,
	// SHOTGUN, RIFLE, ASRIFLE, SN_RIFLE, LMG, PISTOL, M_PISTOL; LAW: GUN_LAW, every
	// rocket launcher); 0 (NOT_GUN) if unknown.
	static uint8_t weaponTypeFromName(ST::string const& name);

	// The classes in use (game.json weapon_class_animations), the normal
	// classes first, then the fallback ones: a class set to false in classes
	// is off; if not enabled, every normal class is off too (fallback classes
	// stay); a DataError for a name in classes that is no class of all.
	static std::vector<WeaponClassAnimationModel> enabledClasses(std::vector<WeaponClassAnimationModel> const& all,
		bool enabled, std::map<ST::string, bool> const& classes);
};
