#include "DefaultGamePolicy.h"
#include "Exceptions.h"
#include "Types.h"

#include <string_theory/format>

#include <algorithm>
#include <iterator>

namespace {

// docs/enemy-equipment-progress-plan.md, E7-E9: defaults are the decided values
GamePolicy::OffsetRange ReadOffsetRange(JsonObject const& obj, char const* name, int8_t min, int8_t max)
{
	if (obj.has(name))
	{
		auto const v = obj[name].toVec();
		if (v.size() != 2) throw DataError(ST::format("game.json: enemy_equipment {} needs [min, max]", name));
		min = static_cast<int8_t>(v[0].toInt());
		max = static_cast<int8_t>(v[1].toInt());
		if (min > max) throw DataError(ST::format("game.json: enemy_equipment {}: min {} is above max {}", name, min, max));
	}
	return { min, max };
}

void ReadEnemyEquipment(GamePolicy& p, JsonObject const& gp)
{
	JsonObject const ee = gp.has("enemy_equipment") ? gp["enemy_equipment"].toObject() : JsonObject();

	JsonObject const lvl = ee.has("level_offsets") ? ee["level_offsets"].toObject() : JsonObject();
	p.enemy_equipment_level_offsets[0] = ReadOffsetRange(lvl, "bad",     -20, -10);
	p.enemy_equipment_level_offsets[1] = ReadOffsetRange(lvl, "poor",    -10,   0);
	p.enemy_equipment_level_offsets[2] = ReadOffsetRange(lvl, "average", -10,  10);
	p.enemy_equipment_level_offsets[3] = ReadOffsetRange(lvl, "good",      0,  10);
	p.enemy_equipment_level_offsets[4] = ReadOffsetRange(lvl, "great",    10,  20);

	JsonObject const typ = ee.has("type_offsets") ? ee["type_offsets"].toObject() : JsonObject();
	p.enemy_equipment_type_offsets[0] = ReadOffsetRange(typ, "admin", -20, -10);
	p.enemy_equipment_type_offsets[1] = ReadOffsetRange(typ, "army",  -10,  10);
	p.enemy_equipment_type_offsets[2] = ReadOffsetRange(typ, "elite",   0,  20);

	JsonObject const dif = ee.has("difficulty_offsets") ? ee["difficulty_offsets"].toObject() : JsonObject();
	p.enemy_equipment_difficulty_offsets[0] = static_cast<int8_t>(dif.getOptionalInt("easy", -10));
	p.enemy_equipment_difficulty_offsets[1] = static_cast<int8_t>(dif.getOptionalInt("experienced", 0));
	p.enemy_equipment_difficulty_offsets[2] = static_cast<int8_t>(dif.getOptionalInt("expert", 10));
}

// docs/enemy-elite-heavy-plan.md, section 3; left out = off
void ReadEnemyEliteHeavy(GamePolicy& p, JsonObject const& gp)
{
	JsonObject const eh = gp.has("enemy_elite_heavy") ? gp["enemy_elite_heavy"].toObject() : JsonObject();
	p.enemy_elite_heavy_enabled = eh.getOptionalBool("enabled", false);
	int const per = eh.getOptionalInt("elites_per_heavy", 5);
	if (per < 1 || per > 100) throw DataError(ST::format("game.json: enemy_elite_heavy elites_per_heavy must be 1-100, not {}", per));
	p.enemy_elite_heavy_elites_per_heavy = static_cast<uint8_t>(per);

	JsonObject const mod = eh.has("difficulty_modifiers") ? eh["difficulty_modifiers"].toObject() : JsonObject();
	p.enemy_elite_heavy_difficulty_modifiers[0] = static_cast<int8_t>(mod.getOptionalInt("easy", -1));
	p.enemy_elite_heavy_difficulty_modifiers[1] = static_cast<int8_t>(mod.getOptionalInt("experienced", 0));
	p.enemy_elite_heavy_difficulty_modifiers[2] = static_cast<int8_t>(mod.getOptionalInt("expert", 1));
}

// docs/enemy-ammo-chances-plan.md, section 3; defaults = the decided table
void ReadEnemyAmmo(GamePolicy& p, JsonObject const& gp)
{
	static uint8_t const defaults[10][4] = {
		{ 80, 20,  0,  0 }, { 40, 60,  0,  0 }, { 20, 80,  0,  0 }, { 10, 40, 50,  0 },
		{  0, 30, 70,  0 }, {  0, 20, 80,  0 }, {  0, 10, 80, 10 }, {  0,  0, 70, 30 },
		{  0,  0, 50, 50 }, {  0,  0, 30, 70 }
	};
	std::copy(&defaults[0][0], &defaults[0][0] + 40, &p.enemy_ammo_type_chances[0][0]);

	JsonObject const ea = gp.has("enemy_ammo") ? gp["enemy_ammo"].toObject() : JsonObject();
	if (ea.has("type_chances"))
	{
		auto const rows = ea["type_chances"].toVec();
		if (rows.size() != 10) throw DataError(ST::format("game.json: enemy_ammo type_chances needs 10 rows, not {}", rows.size()));
		for (size_t r = 0; r < 10; ++r)
		{
			auto const row = rows[r].toVec();
			if (row.size() != 4) throw DataError(ST::format("game.json: enemy_ammo type_chances row {} needs 4 values (REGULAR, HP, AP, SUPER_AP)", r + 1));
			int sum = 0;
			for (size_t c = 0; c < 4; ++c)
			{
				int const v = row[c].toInt();
				if (v < 0 || v > 100) throw DataError(ST::format("game.json: enemy_ammo type_chances row {}: {} is not 0-100", r + 1, v));
				p.enemy_ammo_type_chances[r][c] = static_cast<uint8_t>(v);
				sum += v;
			}
			if (sum != 100) throw DataError(ST::format("game.json: enemy_ammo type_chances row {} adds up to {}, not 100", r + 1, sum));
		}
	}

	auto const share = [&](char const* name, int def)
	{
		int const v = ea.getOptionalInt(name, def);
		if (v < 0 || v > 100) throw DataError(ST::format("game.json: enemy_ammo {} must be 0-100, not {}", name, v));
		return static_cast<uint8_t>(v);
	};
	p.enemy_ammo_buckshot_chance = share("buckshot_chance", 50);
	p.enemy_ammo_he_chance       = share("he_chance", 70);
}

// docs/weapon-reload-ap-plan.md, section 2; defaults = the decided table. The section
// replaces the defaults as a whole when it is there.
void ReadWeaponReloadAP(GamePolicy& p, JsonObject const& gp)
{
	p.weapon_reload_ap = {
		{ "PISTOL", 2 }, { "M_PISTOL", 3 }, { "SMG", 5 }, { "SHOTGUN", 10 }, { "ASRIFLE", 8 },
		{ "RIFLE", 10 }, { "SN_RIFLE", 12 }, { "LMG", 15 }, { "HEAVY_WEAPON", 15 }
	};
	if (!gp.has("weapon_reload_ap")) return;

	p.weapon_reload_ap.clear();
	JsonObject const table = gp["weapon_reload_ap"].toObject();
	for (ST::string const& type : table.keys())
	{
		int const v = table.GetInt(type.c_str());
		if (v < 0 || v > 255) throw DataError(ST::format("game.json: weapon_reload_ap {} must be 0-255, not {}", type, v));
		p.weapon_reload_ap[type] = static_cast<uint8_t>(v);
	}
}

// docs/shop-chances-plan.md; the defaults are the values of the original game
void ReadShopChances(GamePolicy::ShopChances& c, JsonObject const& chances, char const* const list, int const bobbyRay, int const other, int const staple)
{
	// in the order of ArmsDealerID
	static char const* const names[] =
	{
		"tony", "franz", "keith", "jake", "gabby", "devin", "howard", "sam", "frank",
		"herve", "peter", "alberto", "carlo", "micky", "arnie", "fredo", "perko", "elgin", "manny"
	};
	static_assert(std::size(names) == NUM_ARMS_DEALERS);

	JsonObject const table = chances.has(list) ? chances[list].toObject() : JsonObject();
	auto const read = [&](char const* const name, int const fallback)
	{
		int const v = table.getOptionalInt(name, fallback);
		if (v < 0 || v > 100) throw DataError(ST::format("game.json: shop_chances {} {} must be 0-100, not {}", list, name, v));
		return static_cast<uint8_t>(v);
	};
	for (ST::string const& key : table.keys())
	{
		if (key == "bobby_ray" || key == "default" || key == "staple") continue;
		if (std::any_of(std::begin(names), std::end(names), [&key](char const* const n) { return key == n; })) continue;
		throw DataError(ST::format("game.json: shop_chances {}: unknown dealer '{}'", list, key));
	}

	c.bobby_ray = read("bobby_ray", bobbyRay);
	c.staple    = read("staple", staple);
	uint8_t const rest = read("default", other);
	for (size_t i = 0; i < std::size(names); ++i) c.dealers[i] = read(names[i], rest);
}

void ReadShopOrders(GamePolicy& p, JsonObject const& gp)
{
	JsonObject const so = gp.has("shop_orders") ? gp["shop_orders"].toObject() : JsonObject();
	for (ST::string const& key : so.keys())
	{
		if (key == "order_at_stock_percent" || key == "delivery_hours" || key == "amount_percent") continue;
		throw DataError(ST::format("game.json: shop_orders: unknown entry '{}'", key));
	}

	int const at = so.getOptionalInt("order_at_stock_percent", 50);
	if (at < 0 || at > 100) throw DataError(ST::format("game.json: shop_orders order_at_stock_percent must be 0-100, not {}", at));
	p.shop_order_at_stock_percent = static_cast<uint8_t>(at);

	p.shop_delivery_hours_min = 24;
	p.shop_delivery_hours_max = 48;
	if (so.has("delivery_hours"))
	{
		auto const v = so["delivery_hours"].toVec();
		if (v.size() != 2) throw DataError("game.json: shop_orders delivery_hours needs [min, max]");
		int const min = v[0].toInt();
		int const max = v[1].toInt();
		if (min < 1 || max > 1000 || min > max) throw DataError(ST::format("game.json: shop_orders delivery_hours must be 1-1000, min not above max, not [{}, {}]", min, max));
		p.shop_delivery_hours_min = static_cast<uint16_t>(min);
		p.shop_delivery_hours_max = static_cast<uint16_t>(max);
	}

	p.shop_order_amount_percent = { 50, 100, 150 };
	if (so.has("amount_percent"))
	{
		p.shop_order_amount_percent.clear();
		for (auto const& value : so["amount_percent"].toVec())
		{
			int const v = value.toInt();
			if (v < 1 || v > 300) throw DataError(ST::format("game.json: shop_orders amount_percent must be 1-300, not {}", v));
			p.shop_order_amount_percent.push_back(static_cast<uint16_t>(v));
		}
		if (p.shop_order_amount_percent.empty()) throw DataError("game.json: shop_orders amount_percent is empty");
	}
}

}

// TileDef.h TerrainTypeDefines, NO_TERRAIN first (docs/vehicle-particles-plan.md)
char const* const GamePolicy::TERRAIN_NAMES[11] = {
	"", "flat_ground", "flat_floor", "paved_road", "dirt_road", "low_grass", "high_grass",
	"train_tracks", "low_water", "med_water", "deep_water"
};

DefaultGamePolicy::DefaultGamePolicy(const JsonValue& json)
{
	auto gp = json.toObject();
	extra_hotkeys = gp.getOptionalBool("extra_hotkeys", true);
	can_enter_turnbased = gp.getOptionalBool("can_enter_turnbased");
	turnbased_starts_when_spotted = gp.getOptionalBool("turnbased_starts_when_spotted", false);
	middle_mouse_look = gp.getOptionalBool("middle_mouse_look", true);

	f_draw_item_shadow = gp.getOptionalBool("draw_item_shadow", true);
	target_fps = gp.getOptionalInt("target_fps", 40);
	game_durations_multiplier = gp.getOptionalDouble("game_durations_multiplier", 1.0);

	starting_cash_easy = gp.getOptionalInt("starting_cash_easy", 45000);
	starting_cash_medium = gp.getOptionalInt("starting_cash_medium", 35000);
	starting_cash_hard = gp.getOptionalInt("starting_cash_hard", 30000);

	f_drop_everything = gp.getOptionalBool("drop_everything");
	enemy_drop_unlock_by_progress = gp.getOptionalBool("enemy_drop_unlock_by_progress", true);
	shop_stock_unlock_by_progress = gp.getOptionalBool("shop_stock_unlock_by_progress", true);
	{
		JsonObject const chances = gp.has("shop_chances") ? gp["shop_chances"].toObject() : JsonObject();
		ReadShopChances(shop_delivery_chance, chances, "delivery_chance", 75, 50, 100);
		ReadShopChances(shop_sale_base_chance, chances, "sale_base_chance", 75, 50, 75);
	}
	ReadShopOrders(*this, gp);
	shop_stock_unlock_lead = gp.getOptionalUInt("shop_stock_unlock_lead", 10);
	dealer_guaranteed_deliveries = gp.getOptionalBool("dealer_guaranteed_deliveries", false);
	f_all_dropped_visible = gp.getOptionalBool("all_drops_visible");

	multiple_interrupts = gp.getOptionalBool("multiple_interrupts");

	enemy_weapon_minimal_status = gp.getOptionalInt("enemy_weapon_minimal_status", 0);

	squad_size = gp.getOptionalUInt("squad_size", 6);

	{
		unsigned int const n = gp.getOptionalUInt("gun_stack_size", 5);
		if (n < 1 || n > 94)
		{
			throw DataError(ST::format("gun_stack_size must be 1-94, not {}", n));
		}
		gun_stack_size = static_cast<uint8_t>(n);
	}

	flat_roof_strength = gp.getOptionalUInt("flat_roof_strength", 40);

	{
		unsigned int const n = gp.getOptionalUInt("bullet_from_muzzle", 0);
		if (n > 1)
		{
			throw DataError(ST::format("bullet_from_muzzle must be 0 or 1, not {}", n));
		}
		bullet_from_muzzle = n == 1;
	}

	// docs/weapon-class-animations-plan.md, switch: true / false, or
	// { "enabled": true / false, "classes": { "<class>": true / false, ... } }
	weapon_class_animations = true;
	if (gp.has("weapon_class_animations"))
	{
		JsonValue const v = gp["weapon_class_animations"];
		if (v.isBool())
		{
			weapon_class_animations = v.toBool();
		}
		else if (v.isObject())
		{
			JsonObject const o = v.toObject();
			weapon_class_animations = o.getOptionalBool("enabled", true);
			if (o.has("classes"))
			{
				JsonObject const classes = o["classes"].toObject();
				for (ST::string const& name : classes.keys())
				{
					JsonValue const on = classes[name.c_str()];
					if (!on.isBool())
					{
						throw DataError(ST::format("game.json: weapon_class_animations class {} must be true or false", name));
					}
					weapon_class_animations_classes[name] = on.toBool();
				}
			}
		}
		else
		{
			throw DataError("game.json: weapon_class_animations must be true, false or { \"enabled\": ..., \"classes\": { ... } }");
		}
	}

	dual_burst_simultaneous = gp.getOptionalBool("dual_burst_simultaneous", true);
	prone_throw             = gp.getOptionalBool("prone_throw", false);
	viewport_layers         = gp.getOptionalBool("viewport_layers", true);

	// docs/heavy-gunner-engine-plan.md: the heavy minigunner's size (its folder)
	heavy_gunner_graphics = "x1_3";
	int bullet_height = 0;
	if (gp.has("heavy_gunner"))
	{
		bullet_height = gp["heavy_gunner"].toObject().getOptionalInt("bullet_height", 0);
		if (bullet_height != 0 && (bullet_height < 31 || bullet_height > 191))
		{
			throw DataError(ST::format("game.json: heavy_gunner bullet_height must be 0 or 31-191, not {}", bullet_height));
		}
		heavy_gunner_graphics = gp["heavy_gunner"].toObject().getOptionalString("graphics", "x1_3");
		if (heavy_gunner_graphics.empty() || heavy_gunner_graphics.size() > 8 ||
			heavy_gunner_graphics.find('/') >= 0 || heavy_gunner_graphics.find('\\') >= 0 || heavy_gunner_graphics.find('.') >= 0)
		{
			throw DataError(ST::format("game.json: heavy_gunner graphics must be a folder name of 1-8 characters, not '{}'", heavy_gunner_graphics));
		}
	}
	heavy_gunner_bullet_height = uint8_t(bullet_height != 0 ? bullet_height :
		HeavyGunnerBulletHeight(HeavyGunnerSizeOf(heavy_gunner_graphics)));

	// docs/four-tanks-plan.md: each tank's look moved to vehicles.json
	if (gp.has("tank_layers"))
	{
		throw DataError("game.json: tank_layers moved to vehicles.json, each tank's \"tank\" \"graphics\": \"layers\" or \"classic\"");
	}
	hummer_turret = gp.getOptionalBool("hummer_turret", true);
	vehicle_ap_from_driver = gp.getOptionalBool("vehicle_ap_from_driver", false);
	vehicle_code_shadow = gp.getOptionalBool("vehicle_code_shadow", true);

	// docs/tank-sight-plan.md, S1: without the entry the original rule
	// (+5 tiles, never below 26)
	tank_sight_seen_bonus = 5;
	tank_sight_seen_min   = 26;
	if (gp.has("tank_sight"))
	{
		JsonObject const t = gp["tank_sight"].toObject();
		tank_sight_seen_bonus = t.getOptionalUInt("seen_bonus", 5);
		tank_sight_seen_min   = t.getOptionalUInt("seen_min", 26);
		if (tank_sight_seen_bonus > 20 || tank_sight_seen_min > 50)
		{
			throw DataError(ST::format("game.json: tank_sight seen_bonus must be 0-20 and seen_min 0-50, not {} and {}", tank_sight_seen_bonus, tank_sight_seen_min));
		}
	}

	// docs/tank-commander-leadership-plan.md (L7)
	tank_commander_leadership.clear();
	if (gp.has("tank_commander_leadership"))
	{
		int last_min = -1;
		for (auto const& value : gp["tank_commander_leadership"].toVec())
		{
			JsonObject const t = value.toObject();
			uint32_t const min   = t.getOptionalUInt("min", 0);
			uint32_t const sight = t.getOptionalUInt("sight", 0);
			uint32_t const ap    = t.getOptionalUInt("ap", 0);
			uint32_t const hit   = t.getOptionalUInt("hit", 0);
			if (min < 1 || min > 100 || static_cast<int>(min) <= last_min || sight > 10 || ap > 10 || hit > 50)
			{
				throw DataError(ST::format("game.json: tank_commander_leadership tiers need min 1-100 ascending, sight 0-10, ap 0-10, hit 0-50, not min {} sight {} ap {} hit {}", min, sight, ap, hit));
			}
			last_min = static_cast<int>(min);
			tank_commander_leadership.push_back({ static_cast<uint8_t>(min), static_cast<uint8_t>(sight), static_cast<uint8_t>(ap), static_cast<uint8_t>(hit) });
		}
	}

	// docs/vehicle-crew-experience-plan.md (D8)
	vehicle_crew_kill_share = 0;
	vehicle_crew_role_stats = false;
	if (gp.has("vehicle_crew_experience"))
	{
		JsonObject const c = gp["vehicle_crew_experience"].toObject();
		vehicle_crew_kill_share = c.getOptionalUInt("kill_share", 0);
		vehicle_crew_role_stats = c.getOptionalBool("role_stats", false);
		if (vehicle_crew_kill_share > 100)
		{
			throw DataError(ST::format("game.json: vehicle_crew_experience kill_share must be 0-100, not {}", vehicle_crew_kill_share));
		}
	}

	// docs/tank-recoil-plan.md
	tank_recoil_distance = 0;
	tank_recoil_back     = 60;
	tank_recoil_hold     = 40;
	tank_recoil_return   = 300;
	tank_recoil_lift     = 0;
	tank_recoil_bounce   = 0;
	if (gp.has("tank_recoil"))
	{
		JsonObject const r = gp["tank_recoil"].toObject();
		tank_recoil_distance = r.getOptionalUInt("distance", 3);
		tank_recoil_back     = r.getOptionalUInt("back", 60);
		tank_recoil_hold     = r.getOptionalUInt("hold", 40);
		tank_recoil_return   = r.getOptionalUInt("return", 300);
		tank_recoil_lift     = r.getOptionalUInt("lift", 0);
		tank_recoil_bounce   = r.getOptionalUInt("bounce", 0);
		if (tank_recoil_lift > 20)
		{
			throw DataError(ST::format("game.json: tank_recoil lift must be 0-20, not {}", tank_recoil_lift));
		}
		if (tank_recoil_bounce > 100)
		{
			throw DataError(ST::format("game.json: tank_recoil bounce must be 0-100, not {}", tank_recoil_bounce));
		}
		if (tank_recoil_distance > 20)
		{
			throw DataError(ST::format("game.json: tank_recoil distance must be 0-20, not {}", tank_recoil_distance));
		}
	}

	// docs/m109a6-paladin-indirect-fire-plan.md, I6, I7
	{
		JsonObject const h = gp.has("howitzer_scatter") ? gp["howitzer_scatter"].toObject() : JsonObject();
		howitzer_scatter_percent = h.getOptionalDouble("percent", 8);
		howitzer_scatter_min     = h.getOptionalUInt("min", 2);
		howitzer_scatter_max     = h.getOptionalUInt("max", 8);
		howitzer_unseen_penalty  = h.getOptionalUInt("unseen_penalty", 30);
		if (!(howitzer_scatter_percent >= 0 && howitzer_scatter_percent <= 50) || howitzer_scatter_min < 1 ||
			howitzer_scatter_min > howitzer_scatter_max || howitzer_scatter_max > 30 || howitzer_unseen_penalty > 100)
		{
			throw DataError("game.json: howitzer_scatter percent must be 0-50, min and max 1-30 with min not above max, unseen_penalty 0-100");
		}
	}

	// docs/vehicle-particles-plan.md
	{
		JsonObject const vp = gp.has("vehicle_particles") ? gp["vehicle_particles"].toObject() : JsonObject();
		bool const on = vp.getOptionalBool("enabled", true);
		vehicle_particles_exhaust         = on && vp.getOptionalBool("exhaust", true);
		vehicle_particles_track_dust      = on && vp.getOptionalBool("track_dust", true);
		vehicle_particles_shot_dust       = on && vp.getOptionalBool("shot_dust", true);
		vehicle_particles_shot_light      = on && vp.getOptionalBool("shot_light", true);
		vehicle_particles_max_per_vehicle = vp.getOptionalUInt("max_per_vehicle", 16);
		vehicle_particles_max_total       = vp.getOptionalUInt("max_total", 64);
		if (vehicle_particles_max_per_vehicle < 1 || vehicle_particles_max_per_vehicle > 100 ||
			vehicle_particles_max_total < 1 || vehicle_particles_max_total > 500)
		{
			throw DataError("game.json: vehicle_particles max_per_vehicle must be 1-100, max_total 1-500");
		}
		// a cannon shot's particles: how many and how far (metres past the muzzle)
		{
			JsonObject const sh = vp.has("shot") ? vp["shot"].toObject() : JsonObject();
			auto const count = [&sh](char const* const key, unsigned int const def)
			{
				unsigned int const v = sh.getOptionalUInt(key, def);
				if (v > 20) throw DataError(ST::format("game.json: vehicle_particles shot {} must be 0-20, not {}", key, v));
				return uint8_t(v);
			};
			auto const metres = [&sh](char const* const key, double const def)
			{
				double const v = sh.getOptionalDouble(key, def);
				if (!(v >= 0 && v <= 10)) throw DataError(ST::format("game.json: vehicle_particles shot {} must be 0-10 m, not {}", key, v));
				return v;
			};
			VehicleShotParticles& p = vehicle_particles_shot;
			p.smoke_puffs    = count("smoke_puffs", 3);
			p.smoke_step     = metres("smoke_step", 0.3);
			p.big_dust_puffs = count("big_dust_puffs", 1);
			p.big_dust_at    = metres("big_dust_at", 1.0);
			p.dust_puffs     = count("dust_puffs", 5);
			unsigned int const angle = sh.getOptionalUInt("dust_angle", 60);
			if (angle > 180) throw DataError(ST::format("game.json: vehicle_particles shot dust_angle must be 0-180, not {}", angle));
			p.dust_angle     = uint8_t(angle);
			p.dust_from      = metres("dust_from", 0.5);
			p.dust_to        = metres("dust_to", 2.0);
			if (p.dust_to < p.dust_from)
			{
				throw DataError(ST::format("game.json: vehicle_particles shot dust_to ({}) is less than dust_from ({})", p.dust_to, p.dust_from));
			}
		}
		// the exhaust's and the tracks' puffs while driving
		{
			auto const object = [&vp](char const* const key)
			{
				return vp.has(key) ? vp[key].toObject() : JsonObject();
			};
			auto const uint = [](JsonObject const& o, char const* const block, char const* const key,
				unsigned int const def, unsigned int const lo, unsigned int const hi)
			{
				unsigned int const v = o.getOptionalUInt(key, def);
				if (v < lo || v > hi)
				{
					throw DataError(ST::format("game.json: vehicle_particles {} {} must be {}-{}, not {}", block, key, lo, hi, v));
				}
				return v;
			};
			auto const spread = [](JsonObject const& o, char const* const block)
			{
				double const v = o.getOptionalDouble("spread", 0);
				if (!(v >= 0 && v <= 5)) throw DataError(ST::format("game.json: vehicle_particles {} spread must be 0-5 m, not {}", block, v));
				return v;
			};
			JsonObject const ex = object("exhaust_puffs");
			JsonObject const tr = object("track_puffs");
			VehicleDrivePuffs& p = vehicle_particles_drive;
			p.diesel_every_ms  = uint16_t(uint(ex, "exhaust_puffs", "diesel_every_ms", 150, 20, 5000));
			p.turbine_every_ms = uint16_t(uint(ex, "exhaust_puffs", "turbine_every_ms", 200, 20, 5000));
			p.exhaust_puffs    = uint8_t(uint(ex, "exhaust_puffs", "puffs", 1, 0, 10));
			p.exhaust_spread   = spread(ex, "exhaust_puffs");
			p.start_puffs      = uint8_t(uint(ex, "exhaust_puffs", "start_puffs", 3, 0, 10));
			p.start_after_ms   = uint16_t(uint(ex, "exhaust_puffs", "start_after_ms", 1500, 0, 60000));
			p.dust_every_ms    = uint16_t(uint(tr, "track_puffs", "every_ms", 240, 20, 5000));
			p.dust_puffs       = uint8_t(uint(tr, "track_puffs", "puffs", 1, 0, 10));
			p.dust_spread      = spread(tr, "track_puffs");
		}
		// the particles' animation pace in percent
		{
			JsonObject const sp = vp.has("animation_speed") ? vp["animation_speed"].toObject() : JsonObject();
			char const* const kinds[] = { "diesel", "turbine", "dust", "shot_dust", "muzzle_smoke", "rocket_trail", "rocket_launch", "wreck_smoke", "jet_blast" };
			static_assert(std::size(kinds) == std::tuple_size<decltype(vehicle_particles_speed)>::value);
			for (size_t i = 0; i != vehicle_particles_speed.size(); ++i)
			{
				unsigned int const v = sp.getOptionalUInt(kinds[i], 100);
				if (v < 10 || v > 1000)
				{
					throw DataError(ST::format("game.json: vehicle_particles animation_speed {} must be 10-1000, not {}", kinds[i], v));
				}
				vehicle_particles_speed[i] = uint16_t(v);
			}
		}
		// the dust by terrain: soft ground full, grass a little, hard and wet none
		vehicle_particles_dust = {};
		vehicle_particles_dust[1] = 100; // flat_ground
		vehicle_particles_dust[4] = 100; // dirt_road
		vehicle_particles_dust[5] = 35;  // low_grass
		vehicle_particles_dust[7] = 40;  // train_tracks
		if (vp.has("dust"))
		{
			JsonObject const d = vp["dust"].toObject();
			for (ST::string const& key : d.keys())
			{
				size_t id = 0;
				while (id != std::size(TERRAIN_NAMES) && key != TERRAIN_NAMES[id]) ++id;
				if (id == 0 || id == std::size(TERRAIN_NAMES))
				{
					throw DataError(ST::format("game.json: vehicle_particles dust: no terrain \"{}\"", key));
				}
				unsigned int const v = d.GetUInt(key.c_str());
				if (v > 100) throw DataError(ST::format("game.json: vehicle_particles dust {} must be 0-100, not {}", key, v));
				vehicle_particles_dust[id] = uint8_t(v);
			}
		}
	}

	// docs/turret-turn-speed.md
	{
		unsigned int const ms = gp.getOptionalUInt("vehicle_turret_step_ms", 200);
		if (ms > 2000) throw DataError("game.json: vehicle_turret_step_ms must be 0-2000");
		vehicle_turret_step_ms = uint16_t(ms);
	}

	// docs/m1a2-abrams-pipeline-plan.md, G4
	{
		JsonObject const hl = gp.has("vehicle_headlights") ? gp["vehicle_headlights"].toObject() : JsonObject();
		vehicle_headlights            = hl.getOptionalBool("enabled", true);
		unsigned int const length     = hl.getOptionalUInt("length", 10);
		unsigned int const half_angle = hl.getOptionalUInt("half_angle", 20);
		if (length < 2 || length > 20 || half_angle < 5 || half_angle > 60)
		{
			throw DataError("game.json: vehicle_headlights length must be 2-20, half_angle 5-60");
		}
		vehicle_headlights_length     = uint8_t(length);
		vehicle_headlights_half_angle = uint8_t(half_angle);
	}
	tank_shtora_glow = gp.getOptionalBool("tank_shtora_glow", true);

	// docs/tank-night-darkening.md
	tank_night_mode       = TANK_NIGHT_CLOCK;
	tank_night_from_hour  = 21;
	tank_night_to_hour    = 7;
	if (gp.has("tank_night_darkening"))
	{
		JsonObject const n = gp["tank_night_darkening"].toObject();
		ST::string const mode = n.getOptionalString("mode", "clock");
		if (mode == "clock")      tank_night_mode = TANK_NIGHT_CLOCK;
		else if (mode == "light") tank_night_mode = TANK_NIGHT_LIGHT;
		else if (mode == "off")   tank_night_mode = TANK_NIGHT_OFF;
		else
		{
			throw DataError(ST::format("game.json: tank_night_darkening mode must be \"clock\", \"light\" or \"off\", not \"{}\"", mode));
		}
		UINT32 const from = n.getOptionalUInt("from_hour", 21);
		UINT32 const to   = n.getOptionalUInt("to_hour", 7);
		if (from > 23 || to > 23)
		{
			throw DataError("game.json: tank_night_darkening hours must be 0-23");
		}
		if (n.has("brightness"))
		{
			throw DataError("game.json: tank_night_darkening brightness moved to tank_brightness night (to the original colours)");
		}
		tank_night_from_hour  = uint8_t(from);
		tank_night_to_hour    = uint8_t(to);
	}

	// the tank's brightness to its pictures' original colours
	tank_day_brightness   = 0.75;
	tank_night_brightness = 0.25;
	if (gp.has("tank_brightness"))
	{
		JsonObject const b = gp["tank_brightness"].toObject();
		tank_day_brightness   = b.getOptionalDouble("day", 0.75);
		tank_night_brightness = b.getOptionalDouble("night", 0.25);
		for (double const v : { tank_day_brightness, tank_night_brightness })
		{
			if (!(v >= 0.01 && v <= 1.5))
			{
				throw DataError(ST::format("game.json: tank_brightness day and night must be 0.01-1.5, not {}", v));
			}
		}
	}

	auto ai = gp["ai"].toObject();
	ai_better_aiming_choice = ai.getOptionalBool("better_aiming_choice");
	ai_go_prone_more_often = ai.getOptionalBool("go_prone_more_often");
	threshold_cth_head = ai.getOptionalInt("threshold_cth_head", 67);
	threshold_cth_legs = ai.getOptionalInt("threshold_cth_legs", 67);

	avoid_ambushes = ai.getOptionalBool("avoid_ambushes");
	stay_on_rooftop = ai.getOptionalBool("stay_on_rooftop");

	enemy_elite_minimum_level = gp.getOptionalInt("enemy_elite_minimum_level", 6);
	enemy_elite_maximum_level = gp.getOptionalInt("enemy_elite_maximum_level", 10);

	gui_extras = gp.getOptionalBool("gui_extras", true);
	extra_attachments = gp.getOptionalBool("extra_attachments");
	skip_sleep_explanation = gp.getOptionalBool("skip_sleep_explanation");

	pablo_wont_steal = gp.getOptionalBool("pablo_wont_steal");

	critical_damage_head_multiplier = gp.getOptionalDouble("tactical_head_damage_multiplier", 1.5);
	critical_damage_legs_multiplier = gp.getOptionalDouble("tactical_legs_damage_multiplier", 0.5);
	chance_to_hit_maximum = gp.getOptionalInt("chance_to_hit_maximum", 99);
	chance_to_hit_minimum = gp.getOptionalInt("chance_to_hit_minimum", 1);

	aim_bonus_per_std_ap = gp.getOptionalInt("aim_bonus_per_std_ap", 10);
	aim_bonus_sniperscope = gp.getOptionalInt("aim_bonus_sniperscope", 20);
	aim_bonus_laserscope = gp.getOptionalInt("aim_bonus_laserscope", 20);
	range_penalty_silencer = gp.getOptionalInt("range_penalty_silencer", 0);
	range_bonus_barrel_extender = gp.getOptionalInt("range_bonus_barrel_extender", 100);

	always_show_cursor_in_tactical = gp.getOptionalBool("always_show_cursor_in_tactical", false);
	show_hit_chance = gp.getOptionalBool("show_hit_chance", false);
	website_loading_time_scale = gp.getOptionalDouble("website_loading_time_scale", 1.0);
	diagonally_interactable_doors = gp.getOptionalBool("diagonally_interactable_doors", false);

	auto imp = gp["imp"].toObject();
	imp_load_saved_merc_by_nickname = imp.getOptionalBool("load_saved_merc_by_nickname");
	imp_load_keep_inventory = imp.getOptionalBool("load_keep_inventory");
	imp_attribute_max = imp.getOptionalInt("max_attribute_points", 85);
	imp_attribute_min = imp.getOptionalInt("min_attribute_points", 35);
	imp_attribute_zero_bonus = imp.getOptionalInt("zero_attribute_points_bonus", 15);
	imp_attribute_bonus = imp.getOptionalInt("bonus_attribute_points", 40);
	imp_pick_skills_directly = imp.getOptionalBool("pick_skills_directly");

	merc_online_min_days = gp.getOptionalUInt("merc_online_min_days", 1);
	merc_online_max_days = gp.getOptionalUInt("merc_online_max_days", 2);

	auto progress = gp["progress"].toObject();
	progress_event_madlab_min = progress.getOptionalInt("event_madlab_min", 35);
	progress_event_mike_min = progress.getOptionalInt("event_mike_min", 50);
	progress_event_iggy_min = progress.getOptionalInt("event_iggy_min", 70);

	game_progress_sector_percent = progress.getOptionalUInt("game_progress_sector_percent", 2);
	game_progress_quest_percent = progress.getOptionalUInt("game_progress_quest_percent", 2);

	ReadEnemyEquipment(*this, gp);
	ReadEnemyEliteHeavy(*this, gp);
	ReadEnemyAmmo(*this, gp);
	ReadWeaponReloadAP(*this, gp);

	kills_per_point_easy = progress.getOptionalInt("kills_per_point_easy", 7);
	kills_per_point_medium = progress.getOptionalInt("kills_per_point_medium", 10);
	kills_per_point_hard = progress.getOptionalInt("kills_per_point_hard", 15);

	progress_weight_kills = progress.getOptionalDouble("weight_kills", 25.0);
	progress_weight_control = progress.getOptionalDouble("weight_control", 25.0);
	progress_weight_income = progress.getOptionalDouble("weight_income", 50.0);

	unhired_merc_deaths_easy = gp.getOptionalInt("unhired_merc_deaths_easy", 1);
	unhired_merc_deaths_medium = gp.getOptionalInt("unhired_merc_deaths_medium", 2);
	unhired_merc_deaths_hard = gp.getOptionalInt("unhired_merc_deaths_hard", 3);

	auto campaign = gp["campaign"].toObject();
	ST::string sector_string = campaign.getOptionalString("start_sector");
	start_sector = SGPSector::FromShortString(!sector_string.empty() ? sector_string : "A9").AsByte();
	reveal_start_sector = campaign.getOptionalBool("start_sector_revealed", false);

	{
		static int32_t const default_prices[4]  = { 100, 200, 500, 1000 };
		static uint8_t const default_max[4]     = { 25, 50, 75, 100 };
		static int32_t const default_percent[4] = { 130, 115, 85, 70 };
		std::copy(std::begin(default_prices),  std::end(default_prices),  militia_recruit_price);
		std::copy(std::begin(default_max),     std::end(default_max),     militia_recruit_leadership_max);
		std::copy(std::begin(default_percent), std::end(default_percent), militia_recruit_price_percent);
		militia_recruitment = true;
		if (gp.has("militia_recruitment"))
		{
			auto mr = gp["militia_recruitment"].toObject();
			militia_recruitment = mr.getOptionalBool("enabled", true);
			char const* const price_keys[4] = { "price_green", "price_regular", "price_elite", "price_elite_heavy" };
			for (int i = 0; i != 4; ++i)
			{
				militia_recruit_price[i] = mr.getOptionalInt(price_keys[i], default_prices[i]);
			}
			if (mr.has("leadership_max"))
			{
				auto const v = mr["leadership_max"].toVec();
				for (size_t i = 0; i != 4 && i < v.size(); ++i) militia_recruit_leadership_max[i] = v[i].toInt();
			}
			if (mr.has("price_percent"))
			{
				auto const v = mr["price_percent"].toVec();
				for (size_t i = 0; i != 4 && i < v.size(); ++i) militia_recruit_price_percent[i] = v[i].toInt();
			}
		}
	}

	militia_watch_realtime    = true;
	militia_watch_ai_delay_ms = 100;
	if (gp.has("militia_watch"))
	{
		auto mw = gp["militia_watch"].toObject();
		militia_watch_realtime    = mw.getOptionalBool("realtime", true);
		militia_watch_ai_delay_ms = mw.getOptionalUInt("ai_delay_ms", 100);
	}

	militia_explosives_spare_friends = true;
	if (gp.has("militia_ai"))
	{
		auto ma = gp["militia_ai"].toObject();
		militia_explosives_spare_friends = ma.getOptionalBool("explosives_spare_friends", true);
	}
}

/** Check if a hotkey is enabled. */
bool DefaultGamePolicy::isHotkeyEnabled(UIMode mode, HotkeyModifier modifier, uint32_t key) const
{
	if(mode == UI_Tactical)
	{
		if(modifier == HKMOD_None)
		{
			switch(key)
			{
				case 'j':         return extra_hotkeys;
			}
		}
		else if(modifier == HKMOD_CTRL)
		{
			switch(key)
			{
				case 'n':
				case 'q':         return extra_hotkeys;
			}
		}
		else if(modifier == HKMOD_SHIFT)
		{
			switch(key)
			{
				case 'j':         return extra_hotkeys;
				case 'h':         return true; // a vehicle's headlights (docs/m1a2-abrams-pipeline-plan.md, G4)
			}
		}
		else if(modifier == HKMOD_ALT)
		{
			switch(key)
			{
				case 'r':         return extra_hotkeys;
			}
		}
		else if(modifier == HKMOD_CTRL_SHIFT)
		{
			switch(key)
			{
				case 'r':         return extra_hotkeys;
			}
		}
	}

	if(mode == UI_Map)
	{
		if(modifier == HKMOD_CTRL)
		{
			switch(key)
			{
				case 'i':         return extra_hotkeys;
			}
		}
	}

	return false;
}
