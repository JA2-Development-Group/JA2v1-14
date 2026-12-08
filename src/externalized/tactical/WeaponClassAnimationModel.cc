#include "WeaponClassAnimationModel.h"

#include "Exceptions.h"
#include "WeaponModels.h"

#include <string_theory/format>

#include <algorithm>
#include <map>
#include <set>


uint8_t WeaponClassAnimationModel::weaponTypeFromName(ST::string const& name)
{
	static std::map<ST::string, uint8_t> const types =
	{
		{ "PISTOL",   GUN_PISTOL   },
		{ "M_PISTOL", GUN_M_PISTOL },
		{ "SMG",      GUN_SMG      },
		{ "RIFLE",    GUN_RIFLE    },
		{ "SN_RIFLE", GUN_SN_RIFLE },
		{ "ASRIFLE",  GUN_AS_RIFLE },
		{ "LMG",      GUN_LMG      },
		{ "SHOTGUN",  GUN_SHOTGUN  },
		{ "LAW",      GUN_LAW      },
	};
	auto const it = types.find(name);
	return it == types.end() ? uint8_t{ NOT_GUN } : it->second;
}


std::vector<WeaponClassAnimationModel> WeaponClassAnimationModel::deserializeAll(JsonValue const& json)
{
	std::vector<WeaponClassAnimationModel> classes;
	std::map<uint8_t, ST::string> classOfType[2];   // normal classes, fallback classes
	std::set<ST::string> names;
	for (JsonValue const& element : json.toVec())
	{
		JsonObject const obj = element.toObject();
		WeaponClassAnimationModel c;
		c.name = obj.GetString("name");
		if (!names.insert(c.name).second)
		{
			throw DataError(ST::format("weapon-class-animations.json: the class `{}` is there twice", c.name));
		}

		c.fallback = obj.getOptionalBool("fallback", false);
		auto& classOfThisKind = classOfType[c.fallback ? 1 : 0];
		for (JsonValue const& t : obj["weaponTypes"].toVec())
		{
			ST::string const typeName = t.toString();
			uint8_t const type = weaponTypeFromName(typeName);
			if (type == NOT_GUN)
			{
				throw DataError(ST::format("weapon-class-animations.json: class `{}`: unknown weapon type `{}`", c.name, typeName));
			}
			auto const other = classOfThisKind.find(type);
			if (other != classOfThisKind.end())
			{
				throw DataError(ST::format("weapon-class-animations.json: the weapon type `{}` is in the {}classes `{}` and `{}`",
					typeName, c.fallback ? "fallback " : "", other->second, c.name));
			}
			classOfThisKind[type] = c.name;
			c.weaponTypes.push_back(type);
		}

		if (obj.has("files"))
		{
			JsonObject const files = obj["files"].toObject();
			for (ST::string const& base : files.keys())
			{
				JsonValue const value = files[base.c_str()];
				ST::string file;
				unsigned extra = 0;
				if (value.isObject())
				{
					JsonObject const o = value.toObject();
					file  = o.GetString("file");
					extra = o.getOptionalUInt("extraFrames");
					if (extra > MAX_EXTRA_FRAMES)
					{
						throw DataError(ST::format("weapon-class-animations.json: class `{}`: {}: extraFrames must be 0-{}",
							c.name, file, MAX_EXTRA_FRAMES));
					}
				}
				else
				{
					file = value.toString();
				}
				for (ST::string const& path : { base, file })
				{
					if (path.empty() || path.size() > MAX_FILE_NAME)
					{
						throw DataError(ST::format("weapon-class-animations.json: class `{}`: the file name `{}` must have 1-{} characters",
							c.name, path, MAX_FILE_NAME));
					}
				}
				for (auto const& f : c.files)
				{
					if (f.first.compare_i(base) == 0)
					{
						throw DataError(ST::format("weapon-class-animations.json: class `{}`: the base file `{}` is there twice", c.name, base));
					}
				}
				c.files.emplace_back(base, file);
				c.extraFrames.push_back(static_cast<uint8_t>(extra));
			}
		}
		classes.push_back(std::move(c));
	}
	return classes;
}


std::vector<WeaponClassAnimationModel> WeaponClassAnimationModel::enabledClasses(
	std::vector<WeaponClassAnimationModel> const& all, bool const enabled, std::map<ST::string, bool> const& classes)
{
	for (auto const& [name, on] : classes)
	{
		bool const known = std::any_of(all.begin(), all.end(),
			[&](WeaponClassAnimationModel const& c) { return c.name == name; });
		if (!known)
		{
			throw DataError(ST::format("game.json: weapon_class_animations names class {}, which weapon-class-animations.json does not have", name));
		}
	}
	std::vector<WeaponClassAnimationModel> out;
	for (bool const fallback : { false, true })
	{
		if (!fallback && !enabled) continue;
		for (WeaponClassAnimationModel const& c : all)
		{
			if (c.fallback != fallback) continue;
			auto const it = classes.find(c.name);
			if (it == classes.end() || it->second) out.push_back(c);
		}
	}
	return out;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(WeaponClassAnimationModel, deserialize)
{
	auto const classes = WeaponClassAnimationModel::deserializeAll(JsonValue::deserialize(R"([
		{ "name": "SMG", "weaponTypes": ["SMG", "M_PISTOL"],
		  "files": { "anims/s_merc/s_sr_aim.sti": "anims/s_merc/s_sr_aim_smg.sti" } },
		{ "name": "LMG", "weaponTypes": ["LMG"] }
	])"));
	ASSERT_EQ(classes.size(), 2u);
	EXPECT_EQ(classes[0].weaponTypes, (std::vector<uint8_t>{ GUN_SMG, GUN_M_PISTOL }));
	ASSERT_EQ(classes[0].files.size(), 1u);
	EXPECT_EQ(classes[0].files[0].first, "anims/s_merc/s_sr_aim.sti");
	EXPECT_EQ(classes[0].files[0].second, "anims/s_merc/s_sr_aim_smg.sti");
	EXPECT_TRUE(classes[1].files.empty());
	EXPECT_EQ(classes[0].extraFrames, std::vector<uint8_t>{ 0 });

	// a file with extra frames (docs/dual-burst-simultaneous-plan.md)
	auto const pairs = WeaponClassAnimationModel::deserializeAll(JsonValue::deserialize(R"([
		{ "name": "M_PISTOL", "weaponTypes": ["M_PISTOL"],
		  "files": { "anims/s_merc/s_dblsht.sti": { "file": "anims/s_merc/s_dblsht_mpistol.sti", "extraFrames": 2 },
		             "anims/s_merc/s_n_shot.sti": "anims/s_merc/s_n_shot_mpistol.sti" } }
	])"));
	ASSERT_EQ(pairs[0].files.size(), 2u);
	EXPECT_EQ(pairs[0].files[0].second, "anims/s_merc/s_dblsht_mpistol.sti");
	EXPECT_EQ(pairs[0].extraFrames, (std::vector<uint8_t>{ 2, 0 }));

	EXPECT_EQ(WeaponClassAnimationModel::weaponTypeFromName("ASRIFLE"), GUN_AS_RIFLE);
	EXPECT_EQ(WeaponClassAnimationModel::weaponTypeFromName("SN_RIFLE"), GUN_SN_RIFLE);
	EXPECT_EQ(WeaponClassAnimationModel::weaponTypeFromName("LAW"), GUN_LAW);
	EXPECT_EQ(WeaponClassAnimationModel::weaponTypeFromName("BLADE"), NOT_GUN);
}

TEST(WeaponClassAnimationModel, errors)
{
	auto const load = [](char const* const json)
	{
		return WeaponClassAnimationModel::deserializeAll(JsonValue::deserialize(json));
	};
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": ["BLADE"] }])"), DataError);
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": ["SMG"] }, { "name": "B", "weaponTypes": ["SMG"] }])"), DataError);
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": [] }, { "name": "A", "weaponTypes": [] }])"), DataError);
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": [],
		"files": { "anims/a.sti": "anims/1234567890123456789012345678901234567890.sti" } }])"), DataError);
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": [],
		"files": { "anims/a.sti": "anims/b.sti", "ANIMS/A.STI": "anims/c.sti" } }])"), DataError);
	EXPECT_NO_THROW(load(R"([{ "name": "A", "weaponTypes": [],
		"files": { "anims/a.sti": "anims/123456789012345678901234567890123456789.sti" } }])"));
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": [],
		"files": { "anims/a.sti": { "file": "anims/b.sti", "extraFrames": 11 } } }])"), DataError);
	EXPECT_THROW(load(R"([{ "name": "A", "weaponTypes": [],
		"files": { "anims/a.sti": { "file": "anims/1234567890123456789012345678901234567890.sti", "extraFrames": 2 } } }])"), DataError);
}

TEST(WeaponClassAnimationModel, enabledClasses)
{
	auto const all = WeaponClassAnimationModel::deserializeAll(JsonValue::deserialize(R"([
		{ "name": "SMG", "weaponTypes": ["SMG"] }, { "name": "LMG", "weaponTypes": ["LMG"] },
		{ "name": "LAW", "weaponTypes": ["LAW"] }
	])"));
	auto const names = [](std::vector<WeaponClassAnimationModel> const& v)
	{
		std::vector<ST::string> out;
		for (auto const& c : v) out.push_back(c.name);
		return out;
	};
	using Names = std::vector<ST::string>;
	EXPECT_EQ(names(WeaponClassAnimationModel::enabledClasses(all, true, {})), (Names{ "SMG", "LMG", "LAW" }));
	EXPECT_TRUE(WeaponClassAnimationModel::enabledClasses(all, false, {}).empty());
	EXPECT_TRUE(WeaponClassAnimationModel::enabledClasses(all, false, { { "SMG", true } }).empty());
	EXPECT_EQ(names(WeaponClassAnimationModel::enabledClasses(all, true, { { "LMG", false }, { "SMG", true } })),
		(Names{ "SMG", "LAW" }));
	EXPECT_THROW(WeaponClassAnimationModel::enabledClasses(all, true, { { "PISTOL", false } }), DataError);
	EXPECT_THROW(WeaponClassAnimationModel::enabledClasses(all, false, { { "smg", true } }), DataError);

	// a fallback class: after the normal ones, on when "enabled" is false, off by its own entry
	auto const withFallback = WeaponClassAnimationModel::deserializeAll(JsonValue::deserialize(R"([
		{ "name": "DUAL_BURST", "weaponTypes": ["SMG", "M_PISTOL"], "fallback": true },
		{ "name": "SMG", "weaponTypes": ["SMG"] }, { "name": "M_PISTOL", "weaponTypes": ["M_PISTOL"] }
	])"));
	EXPECT_TRUE(withFallback[0].fallback);
	EXPECT_FALSE(withFallback[1].fallback);
	EXPECT_EQ(names(WeaponClassAnimationModel::enabledClasses(withFallback, true, {})), (Names{ "SMG", "M_PISTOL", "DUAL_BURST" }));
	EXPECT_EQ(names(WeaponClassAnimationModel::enabledClasses(withFallback, false, {})), (Names{ "DUAL_BURST" }));
	EXPECT_TRUE(WeaponClassAnimationModel::enabledClasses(withFallback, false, { { "DUAL_BURST", false } }).empty());
	EXPECT_THROW(WeaponClassAnimationModel::deserializeAll(JsonValue::deserialize(R"([
		{ "name": "A", "weaponTypes": ["SMG"], "fallback": true }, { "name": "B", "weaponTypes": ["SMG"], "fallback": true }
	])")), DataError);
}

#endif
