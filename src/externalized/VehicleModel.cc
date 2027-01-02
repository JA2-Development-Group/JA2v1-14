#include "VehicleModel.h"
#include "Exceptions.h"
#include "ItemModel.h"
#include "ItemSystem.h"
#include "Vehicles.h"
#include "Animation_Data.h"
#include "WeaponModels.h"
#include "internals/enums.h"
#include <algorithm>
#include <utility>


VehicleModel::VehicleModel(ST::string enterSound, ST::string movementSound,
                           ProfileID profile, VehicleMovementType movementType,
                           uint16_t armourType, uint8_t seats_, uint8_t repairPointsDivisor,
                           uint8_t slotLimitMultiplier, uint16_t tacticalFuelPer100Tiles,
                           uint8_t travelTimePerSector, uint8_t fuelPerTravelMinute,
                           uint8_t gunStackBigPocket, uint8_t gunStackSmallPocket, VehicleKind kind_)
    : enter_sound(std::move(enterSound)), move_sound(std::move(movementSound)), profile(profile),
      movement_type(movementType), armour_type(armourType), seats(seats_),
      repair_points_divisor(repairPointsDivisor), slot_limit_multiplier(slotLimitMultiplier),
      tactical_fuel_per_100_tiles(tacticalFuelPer100Tiles), travel_time_per_sector(travelTimePerSector),
      fuel_per_travel_minute(fuelPerTravelMinute), gun_stack_big_pocket(gunStackBigPocket),
      gun_stack_small_pocket(gunStackSmallPocket), kind(kind_) {}

static VehicleMovementType toMovementType(const ST::string& typeName)
{
	if (typeName == "FOOT") return FOOT;
	if (typeName == "CAR") return CAR;
	if (typeName == "TRUCK") return TRUCK;
	if (typeName == "TRACKED") return TRACKED;
	if (typeName == "AIR") return AIR;

	throw DataError(ST::format("'{}' is not a valid vehicle movement type", typeName));
}

static double JsonNumber(JsonValue const& v)
{
	if (v.isDouble()) return v.toDouble();
	if (v.isInt())    return v.toInt();
	if (v.isUInt())   return v.toUInt();
	throw DataError("a point's value must be a number");
}


static std::vector<VehiclePoint> ParseVehiclePoints(JsonObject const& o, char const* const name)
{
	std::vector<VehiclePoint> points;
	if (!o.has(name)) return points;
	for (JsonValue const& p : o[name].toVec())
	{
		std::vector<JsonValue> const v = p.toVec();
		if (v.size() != 3) throw DataError(ST::format("{}: each point is [forward, right, up]", name));
		VehiclePoint const pt{ JsonNumber(v[0]), JsonNumber(v[1]), JsonNumber(v[2]) };
		for (double const c : { pt.forward, pt.right, pt.up })
		{
			if (!(c >= -20 && c <= 20)) throw DataError(ST::format("{}: {} metres is too far (-20 to 20)", name, c));
		}
		points.push_back(pt);
	}
	return points;
}


VehicleEffects ParseVehicleEffects(JsonObject const& o)
{
	VehicleEffects e;
	ST::string const exhaust = o.getOptionalString("exhaust", "none");
	if (exhaust == "none")         e.exhaust = VehicleExhaust::NONE;
	else if (exhaust == "diesel")  e.exhaust = VehicleExhaust::DIESEL;
	else if (exhaust == "turbine") e.exhaust = VehicleExhaust::TURBINE;
	else throw DataError(ST::format("exhaust must be \"none\", \"diesel\" or \"turbine\", not \"{}\"", exhaust));
	e.units_per_metre = o.getOptionalDouble("unitsPerMetre", 10);
	if (!(e.units_per_metre >= 1 && e.units_per_metre <= 100))
	{
		throw DataError(ST::format("unitsPerMetre must be 1-100, not {}", e.units_per_metre));
	}
	e.exhaust_points     = ParseVehiclePoints(o, "exhaustPoints");
	e.track_points       = ParseVehiclePoints(o, "trackPoints");
	e.track_front_points = ParseVehiclePoints(o, "trackFrontPoints");
	e.lamp_points        = ParseVehiclePoints(o, "lampPoints");
	if (o.has("sightPoint"))
	{
		std::vector<JsonValue> const v = o["sightPoint"].toVec();
		if (v.size() != 3) throw DataError("sightPoint is [forward, right, up]");
		e.sight_point = VehiclePoint{ JsonNumber(v[0]), JsonNumber(v[1]), JsonNumber(v[2]) };
		if (!(e.sight_point.forward >= -20 && e.sight_point.forward <= 20 &&
			e.sight_point.right >= -20 && e.sight_point.right <= 20))
		{
			throw DataError("sightPoint: forward and right must be -20 to 20 metres");
		}
		// below a wall's height: the eyes stay on the ground floor
		if (!(e.sight_point.up >= 0.3 && e.sight_point.up <= 2.4))
		{
			throw DataError(ST::format("sightPoint: up must be 0.3-2.4 metres, not {}", e.sight_point.up));
		}
		e.has_sight_point = true;
	}
	{
		unsigned const night_sight = o.getOptionalUInt("nightSight", 0);
		if (night_sight > 20) throw DataError(ST::format("nightSight must be 0-20 tiles, not {}", night_sight));
		e.night_sight = uint8_t(night_sight);
	}
	e.muzzle_up = o.getOptionalDouble("muzzleUp", 1.5);
	e.track_link = o.getOptionalDouble("trackLink", 0.15);
	if (!(e.track_link >= 0.01 && e.track_link <= 6)) throw DataError(ST::format("trackLink must be 0.01-6 metres, not {}", e.track_link));
	if (o.has("steer"))
	{
		JsonObject const t = o["steer"].toObject();
		unsigned const angles  = t.getOptionalUInt("angles", 7);
		unsigned const step_ms = t.getOptionalUInt("stepMs", 55);
		unsigned const ahead   = t.getOptionalUInt("ahead", 2);
		if (angles < 3 || angles > 15 || angles % 2 == 0) throw DataError(ST::format("steer: angles must be odd, 3-15, not {}", angles));
		if (step_ms < 1 || step_ms > 1000) throw DataError(ST::format("steer: stepMs must be 1-1000, not {}", step_ms));
		if (ahead > 5) throw DataError(ST::format("steer: ahead must be 0-5 tiles, not {}", ahead));
		e.steer = VehicleSteer{ uint8_t(angles), uint16_t(step_ms), uint8_t(ahead) };
	}
	if (!(e.muzzle_up >= 0 && e.muzzle_up <= 10)) throw DataError(ST::format("muzzleUp must be 0-10 metres, not {}", e.muzzle_up));
	if (o.has("pictureShift"))
	{
		std::vector<JsonValue> const v = o["pictureShift"].toVec();
		if (v.size() != 2) throw DataError("pictureShift is [x, y] screen pixels");
		double const px = JsonNumber(v[0]);
		double const py = JsonNumber(v[1]);
		if (!(px >= -100 && px <= 100 && py >= -100 && py <= 100)) throw DataError("pictureShift must be -100 to 100 pixels");
		// screen x = 2 (dx - dy), y = dx + dy
		e.shift_x = (px / 2 + py) / 2;
		e.shift_y = (py - px / 2) / 2;
	}
	if (e.exhaust != VehicleExhaust::NONE && e.exhaust_points.empty())
	{
		throw DataError("an exhaust needs its exhaustPoints");
	}
	return e;
}


// a number of the "helicopter" block within its limits
static double HelicopterNumber(JsonObject const& o, char const* const name, double const by_default, double const lowest, double const highest)
{
	double const v = o.getOptionalDouble(name, by_default);
	if (!(v >= lowest && v <= highest)) throw DataError(ST::format("{} must be {} to {}, not {}", name, lowest, highest, v));
	return v;
}


// "rockets" but its "item", which needs the items
static HelicopterRockets ParseHelicopterRockets(JsonObject const& o)
{
	HelicopterRockets r;
	r.points = ParseVehiclePoints(o, "points");
	if (r.points.empty() || r.points.size() > 20) throw DataError(ST::format("rockets: 1 to 20 points, not {}", r.points.size()));
	r.picture = o.GetString("picture");
	r.flash   = o.getOptionalString("flash", "");
	for (JsonValue const& v : o["angles"].toVec())
	{
		double const degrees = JsonNumber(v);
		if (!(degrees >= 0 && degrees <= 90)) throw DataError(ST::format("rockets: angles must be 0-90 degrees, not {}", degrees));
		if (r.angles.empty() ? degrees != 0 : degrees <= r.angles.back()) throw DataError("rockets: the angles must rise from 0");
		r.angles.push_back(degrees);
	}
	if (r.angles.empty() || r.angles.size() > 16) throw DataError("rockets: 1 to 16 angles");
	r.start_speed  = HelicopterNumber(o, "startSpeed",   r.start_speed,  1, 60);
	r.acceleration = HelicopterNumber(o, "acceleration", r.acceleration, 0, 200);
	return r;
}


static VehiclePoint ParseRotorHub(JsonObject const& rotor)
{
	std::vector<JsonValue> const v = rotor["hub"].toVec();
	if (v.size() != 3) throw DataError("rotor: hub is [forward, right, up]");
	VehiclePoint const hub{ JsonNumber(v[0]), JsonNumber(v[1]), JsonNumber(v[2]) };
	if (!(hub.forward >= -20 && hub.forward <= 20 && hub.right >= -20 && hub.right <= 20 && hub.up >= 0 && hub.up <= 20))
	{
		throw DataError("rotor: the hub is more than 20 metres away or in the ground");
	}
	return hub;
}


static uint16_t HelicopterMs(JsonObject const& o, char const* const name, unsigned const by_default)
{
	unsigned const v = o.getOptionalUInt(name, by_default);
	if (v < 100 || v > 60000) throw DataError(ST::format("{} must be 100-60000, not {}", name, v));
	return uint16_t(v);
}


static uint8_t HelicopterAp(JsonObject const& o, char const* const name, unsigned const by_default)
{
	unsigned const v = o.getOptionalUInt(name, by_default);
	if (v > 100) throw DataError(ST::format("{} must be 0-100, not {}", name, v));
	return uint8_t(v);
}


static uint16_t HelicopterFuel(JsonObject const& o, char const* const name, unsigned const by_default)
{
	unsigned const v = o.getOptionalUInt(name, by_default);
	if (v > 10000) throw DataError(ST::format("{} must be 0-10000, not {}", name, v));
	return uint16_t(v);
}


// "minCrew" and "crewRoles"
static void ParseCrew(JsonObject const& o, HelicopterLook& h)
{
	unsigned const crew = o.getOptionalUInt("minCrew", h.min_crew);
	if (crew < 1 || crew > 255) throw DataError(ST::format("minCrew must be at least 1 and at most the vehicle's seats, not {}", crew));
	h.min_crew = uint8_t(crew);
	if (o.has("crewRoles"))
	{
		for (JsonValue const& v : o["crewRoles"].toVec())
		{
			h.crew_roles.push_back(v.toString());
			if (h.crew_roles.back().empty()) throw DataError("crewRoles: a name is empty");
		}
		if (h.crew_roles.size() != h.min_crew)
		{
			throw DataError(ST::format("crewRoles: {} names for a minCrew of {}", h.crew_roles.size(), h.min_crew));
		}
	}
}


HelicopterLook ParseHelicopterLook(JsonObject const& o)
{
	HelicopterLook h;
	{
		JsonObject const r = o["rotor"].toObject();
		unsigned const blades = r.GetUInt("blades");
		if (blades < 2 || blades > 8) throw DataError(ST::format("rotor: blades must be 2-8, not {}", blades));
		h.blades = uint8_t(blades);
		h.hub = ParseRotorHub(r);
		h.rotor_radius = HelicopterNumber(r, "radius", h.rotor_radius, 0, 20);
		h.rotor_speed = HelicopterNumber(r, "degreesPerSecond", h.rotor_speed, 1, 7200);
		// half of the pitch between two blades at most: a whole one would be an even disc
		h.rotor_smear = HelicopterNumber(r, "smear", h.rotor_smear, 0, 180.0 / blades);
		h.rotor_clockwise = r.getOptionalBool("clockwise", h.rotor_clockwise);
	}
	if (o.has("rearRotor"))
	{
		h.has_rear_rotor = true;
		h.rear_hub       = ParseRotorHub(o["rearRotor"].toObject());
	}
	if (o.has("tailRotor") == h.has_rear_rotor) throw DataError("either a tailRotor or a rearRotor");
	if (!h.has_rear_rotor)
	{
		JsonObject const t = o["tailRotor"].toObject();
		h.tail_repeat = HelicopterNumber(t, "repeatsAfter", h.tail_repeat, 10, 360);
		h.tail_speed  = HelicopterNumber(t, "degreesPerSecond", h.tail_speed, 1, 7200);
	}
	h.spin_up_ms   = HelicopterMs(o, "spinUpMs",   h.spin_up_ms);
	h.spin_down_ms = HelicopterMs(o, "spinDownMs", h.spin_down_ms);
	h.climb_ms     = HelicopterMs(o, "climbMs",    h.climb_ms);
	for (JsonValue const& v : o["flightHeights"].toVec())
	{
		double const px = JsonNumber(v);
		// over a wall and its roof; below 0x7fff units
		if (!(px >= 60 && px <= 400)) throw DataError(ST::format("flightHeights must be 60-400 pixels, not {}", px));
		if (!h.flight_heights.empty() && px <= h.flight_heights.back()) throw DataError("flightHeights must rise");
		h.flight_heights.push_back(uint16_t(px));
	}
	if (h.flight_heights.empty() || h.flight_heights.size() > 8) throw DataError("flightHeights: 1 to 8 heights");
	h.hover_sway = HelicopterNumber(o, "hoverSway", h.hover_sway, 0, 10);
	h.engine_ap   = HelicopterAp(o, "engineAp",  h.engine_ap);
	h.take_off_ap = HelicopterAp(o, "takeOffAp", h.take_off_ap);
	h.landing_ap  = HelicopterAp(o, "landingAp", h.landing_ap);
	// (faster it could not be followed, nor brake within a screen)
	h.flight_speed       = HelicopterNumber(o, "flightSpeed",     h.flight_speed,       1, 30);
	h.flight_ap_per_tile = HelicopterNumber(o, "flightApPerTile", h.flight_ap_per_tile, 0, 20);
	h.flight_fuel_per_100_tiles = HelicopterFuel(o, "flightFuelPer100Tiles", h.flight_fuel_per_100_tiles);
	h.hover_fuel_per_minute     = HelicopterFuel(o, "hoverFuelPerMinute",    h.hover_fuel_per_minute);
	h.fuel_per_sector           = HelicopterFuel(o, "fuelPerSector",         h.fuel_per_sector);
	// (up to 5 minutes the next sector would be entered on foot, as in a town)
	unsigned const minutes = o.getOptionalUInt("minutesPerSector", h.minutes_per_sector);
	if (minutes < 6 || minutes > 250) throw DataError(ST::format("minutesPerSector must be 6-250, not {}", minutes));
	h.minutes_per_sector = uint8_t(minutes);
	h.panel = o.getOptionalString("panel", "");
	auto const dollars = [&](char const* const name)
	{
		int const v = o.getOptionalInt(name, 0);
		if (v < 0 || v > 1000000) throw DataError(ST::format("{} must be 0-1000000, not {}", name, v));
		return uint32_t(v);
	};
	h.landing_cost_map_edges = dollars("landingCostMapEdges");
	h.landing_cost_anywhere  = dollars("landingCostAnywhere");
	ParseCrew(o, h);
	h.drops_soldiers = o.getOptionalBool("dropsSoldiers", false);
	auto const rope = [](JsonValue const& point)
	{
		std::vector<JsonValue> const v = point.toVec();
		if (v.size() != 3) throw DataError("ropePoint is [forward, right, up]");
		VehiclePoint const p{ JsonNumber(v[0]), JsonNumber(v[1]), JsonNumber(v[2]) };
		if (!(std::fabs(p.forward) <= 20 && std::fabs(p.right) <= 20 && p.up >= 0 && p.up <= 10))
		{
			throw DataError("ropePoint is more than 20 metres away, in the ground or above 10 metres");
		}
		return p;
	};
	if (o.has("ropePoint")) h.rope_points = { rope(o["ropePoint"]) };
	if (o.has("ropePoints"))
	{
		if (o.has("ropePoint")) throw DataError("ropePoint or ropePoints, not both");
		h.rope_points.clear();
		for (JsonValue const& v : o["ropePoints"].toVec()) h.rope_points.push_back(rope(v));
		if (h.rope_points.empty() || h.rope_points.size() > HelicopterLook::MOST_ROPES)
		{
			throw DataError(ST::format("ropePoints: 1 to {} points", HelicopterLook::MOST_ROPES));
		}
	}
	if (o.has("dropDirections"))
	{
		std::vector<JsonValue> const v = o["dropDirections"].toVec();
		if (v.size() != 2) throw DataError("dropDirections are two");
		for (size_t i = 0; i != 2; ++i)
		{
			// (its place on the map is known in the game's 8 directions)
			int const d = v[i].toInt();
			if (d < 0 || d > 28 || d % 4 != 0) throw DataError(ST::format("dropDirections: 0, 4 ... 28, not {}", d));
			h.drop_directions[i] = uint8_t(d);
		}
		if (h.drop_directions[0] == h.drop_directions[1]) throw DataError("dropDirections must be two different ones");
	}
	if (o.has("doorway"))
	{
		std::vector<JsonValue> const v = o["doorway"].toVec();
		if (v.size() != 4) throw DataError("doorway is [back, front, down, up]");
		h.doorway = { JsonNumber(v[0]), JsonNumber(v[1]), JsonNumber(v[2]), JsonNumber(v[3]) };
		for (double const m : { h.doorway.back, h.doorway.front, h.doorway.down, h.doorway.up })
		{
			if (!(m >= 0 && m <= 10)) throw DataError("doorway: 0-10 metres from the ropePoint");
		}
	}
	if (o.has("rampWay"))
	{
		for (JsonValue const& v : o["rampWay"].toVec()) h.ramp_way.push_back(rope(v));
		if (h.ramp_way.size() < 2 || h.ramp_way.size() > 8) throw DataError("rampWay: 2 to 8 points");
		for (size_t i = 0; i != h.ramp_way.size(); ++i)
		{
			if (h.ramp_way[i].right < 0) throw DataError("rampWay: right is the distance of both files from the middle");
			if (i != 0 && h.ramp_way[i].forward >= h.ramp_way[i - 1].forward) throw DataError("rampWay goes backwards from the hold");
		}
		if (h.ramp_way.back().up != 0) throw DataError("rampWay ends on the ground");
		// (then there are no ropes)
		if (!o.has("ropePoint") && !o.has("ropePoints")) h.rope_points.clear();
	}
	if (o.has("rampDoors"))
	{
		std::vector<JsonValue> const v = o["rampDoors"].toVec();
		if (v.size() != 3) throw DataError("rampDoors is [front, back, side]");
		h.ramp_doors = { JsonNumber(v[0]), JsonNumber(v[1]), JsonNumber(v[2]) };
		if (h.ramp_way.empty()) throw DataError("rampDoors without a rampWay");
		if (!(std::fabs(h.ramp_doors.front) <= 20 && std::fabs(h.ramp_doors.back) <= 20 &&
			h.ramp_doors.front > h.ramp_doors.back && h.ramp_doors.side > 0 && h.ramp_doors.side <= 10))
		{
			throw DataError("rampDoors: the front before the back, both at most 20 metres away, the side 0-10 metres");
		}
	}
	h.rotor_sound = o.getOptionalString("rotorSound", "");
	// (the hull comes round to one of 8 directions: some 25 degrees may be left)
	h.gun_arc = HelicopterNumber(o, "gunArc", h.gun_arc, 30, 180);
	if (o.has("sideGuns"))
	{
		for (JsonValue const& v : o["sideGuns"].toVec())
		{
			JsonObject const g = v.toObject();
			ST::string const side = g.GetString("side");
			if (side != "left" && side != "right") throw DataError(ST::format("sideGuns: side must be \"left\" or \"right\", not \"{}\"", side));
			HelicopterSideGun gun;
			gun.right   = side == "right";
			gun.picture = g.GetString("picture");
			// (the hull comes round to one of 8 directions, and no gun fires through it)
			gun.arc     = HelicopterNumber(g, "arc", gun.arc, 30, 80);
			unsigned const gunner = g.getOptionalUInt("gunner", gun.gunner + 1);
			if (gunner < 2 || gunner > std::max<unsigned>(2, h.min_crew))
			{
				throw DataError(ST::format("sideGuns: the gunner's seat must be one of the crew's after the Pilot's, not {}", gunner));
			}
			gun.gunner = uint8_t(gunner - 1);
			if (gun.picture.empty() || gun.picture.size() > 49) throw DataError("sideGuns: the picture's name must have 1 to 49 characters");
			for (HelicopterSideGun const& other : h.side_guns)
			{
				if (other.right == gun.right) throw DataError(ST::format("sideGuns: two on the {} side", side));
				if (g.has("item") != o["sideGuns"].toVec()[0].toObject().has("item")) throw DataError("sideGuns: only one of them has an item");
			}
			h.side_guns.push_back(gun);
		}
	}
	if (!h.side_guns.empty() && o["sideGuns"].toVec()[0].toObject().has("item") && (o.has("gunItem") || o.has("rockets")))
	{
		throw DataError("sideGuns with an item are its two weapons: no gunItem or rockets then");
	}
	if (o.has("rockets")) h.rockets = ParseHelicopterRockets(o["rockets"].toObject());
	return h;
}


HelicopterLook ParseAeroplaneLook(JsonObject const& o)
{
	HelicopterLook h;
	h.rotor_radius   = 0;
	h.flight_heights = { 200 };
	h.hover_sway     = 0;
	h.spin_up_ms     = HelicopterMs(o, "spinUpMs",   h.spin_up_ms);
	h.spin_down_ms   = HelicopterMs(o, "spinDownMs", h.spin_down_ms);
	h.engine_ap      = HelicopterAp(o, "engineAp", h.engine_ap);
	h.fuel_per_sector = HelicopterFuel(o, "fuelPerSector", 150);
	unsigned const minutes = o.getOptionalUInt("minutesPerSector", 2);
	if (minutes < 1 || minutes > 250) throw DataError(ST::format("minutesPerSector must be 1-250, not {}", minutes));
	h.minutes_per_sector = uint8_t(minutes);
	h.panel       = o.getOptionalString("panel", "");
	h.rotor_sound = o.getOptionalString("engineSound", "");
	ParseCrew(o, h);

	std::vector<JsonValue> const racks = o["racks"].toVec();
	if (racks.size() != AeroplaneLook::RACKS) throw DataError(ST::format("racks: {}, not {}", AeroplaneLook::RACKS, racks.size()));
	AeroplaneLook a;
	for (size_t i = 0; i != racks.size(); ++i)
	{
		a.racks[i].points = ParseVehiclePoints(racks[i].toObject(), "points");
		size_t const n = a.racks[i].points.size();
		// (the pictures of all its weapons together have four)
		if (n != 2) throw DataError(ST::format("racks: 2 points each, not {}", n));
		JsonObject const rack = racks[i].toObject();
		if (rack.has("flight"))
		{
			JsonObject const f = rack["flight"].toObject();
			AeroplaneRack&   r = a.racks[i];
			r.pictures = f.getOptionalString("pictures", "");
			r.fall     = f.getOptionalDouble("fallSeconds",    r.fall);
			r.release  = f.getOptionalDouble("releaseSeconds", r.release);
			r.motor    = f.getOptionalDouble("motorSeconds",   r.motor);
			if (!(r.fall >= 0.2 && r.fall <= 5)) throw DataError(ST::format("racks: fallSeconds must be 0.2-5, not {}", r.fall));
			if (r.release != 0 && !(r.release >= r.fall && r.release <= 8)) throw DataError(ST::format("racks: releaseSeconds must be fallSeconds-8, not {}", r.release));
			if (!(r.motor < r.fall)) throw DataError(ST::format("racks: motorSeconds must be less than fallSeconds, not {}", r.motor));
		}
	}
	if (o.has("strike"))
	{
		JsonObject const f = o["strike"].toObject();
		a.strike.speed      = f.getOptionalDouble("speed",     a.strike.speed);
		a.strike.height     = f.getOptionalDouble("height",    a.strike.height);
		a.strike.sound      = f.getOptionalString("sound", "");
		a.strike.sound_peak = f.getOptionalDouble("soundPeak", a.strike.sound_peak);
		if (!(a.strike.speed >= 200 && a.strike.speed <= 3000)) throw DataError(ST::format("strike: speed must be 200-3000, not {}", a.strike.speed));
		if (!(a.strike.height >= 100 && a.strike.height <= 1000)) throw DataError(ST::format("strike: height must be 100-1000, not {}", a.strike.height));
		if (!(a.strike.sound_peak >= 0 && a.strike.sound_peak <= 10)) throw DataError(ST::format("strike: soundPeak must be 0-10, not {}", a.strike.sound_peak));
	}
	if (o.has("takeOff"))
	{
		JsonObject const t = o["takeOff"].toObject();
		auto const tiles = [&](char const* const key, double const otherwise, double const least, double const most)
		{
			double const v = t.getOptionalDouble(key, otherwise);
			if (!(v >= least && v <= most)) throw DataError(ST::format("takeOff: {} must be {}-{}, not {}", key, least, most, v));
			return v;
		};
		a.runway_length  = uint8_t(tiles("runwayLength", a.runway_length, 20, 160));
		a.runway_width   = uint8_t(tiles("runwayWidth",  a.runway_width,   3,  40));
		a.run            = tiles("run",      a.run,            10, 150);
		a.least_run      = tiles("leastRun", std::min(a.least_run, a.run), 10, a.run);
		a.lift_off_speed = tiles("speed",    a.lift_off_speed,  5, 100);
		a.wing_span      = tiles("wingSpan", a.wing_span,       2, 60);
		a.afterburner_sound = t.getOptionalString("afterburnerSound", "");
	}
	if (o.has("landing"))
	{
		JsonObject const l = o["landing"].toObject();
		auto const number = [&](char const* const key, double const otherwise, double const least, double const most)
		{
			double const v = l.getOptionalDouble(key, otherwise);
			if (!(v >= least && v <= most)) throw DataError(ST::format("landing: {} must be {}-{}, not {}", key, least, most, v));
			return v;
		};
		a.landing_run         = number("run",        a.landing_run,       10, 150);
		a.least_landing_run   = number("leastRun",   std::min(a.least_landing_run, a.landing_run), 10, a.landing_run);
		a.landing_speed       = number("speed",      a.landing_speed,      5, 100);
		a.landing_sound       = l.getOptionalString("sound", "");
		a.landing_sound_touch = number("soundTouch", a.landing_sound_touch, 0, 20);
	}
	h.aeroplane = a;
	return h;
}


// a tank's "gunAim" or "gunArc": [[tiles, degrees], ...], the tiles rising
static void ParseGunElevationTable(JsonObject const& t, char const* const key, double const lowest, ST::string const& profile, std::vector<std::pair<double, double>>& table)
{
	if (!t.has(key)) return;
	double const highest = lowest > 0 ? 85 : 90; // (an arc needs some way forward)
	for (JsonValue const& v : t[key].toVec())
	{
		std::vector<JsonValue> const p = v.toVec();
		auto const number = [](JsonValue const& n) { return n.isDouble() || n.isInt(); };
		if (p.size() != 2 || !number(p[0]) || !number(p[1]))
		{
			throw DataError(ST::format("vehicle '{}': {} must be a list of [tiles, degrees]", profile, key));
		}
		double const tiles   = p[0].isDouble() ? p[0].toDouble() : p[0].toInt();
		double const degrees = p[1].isDouble() ? p[1].toDouble() : p[1].toInt();
		if (!(tiles >= 0) || (!table.empty() && tiles <= table.back().first))
		{
			throw DataError(ST::format("vehicle '{}': the tiles of {} must rise from 0, not {}", profile, key, tiles));
		}
		if (!(degrees >= lowest && degrees <= highest))
		{
			throw DataError(ST::format("vehicle '{}': {} must be {} to {} degrees, not {}", profile, key, lowest, highest, degrees));
		}
		table.emplace_back(tiles, degrees);
	}
}


// "brightness": { "day": D, "night": N }, each 0 (game.json's) or 0.01-1.5
static void ParseBrightness(JsonObject const& b, ST::string const& profile, double& day, double& night)
{
	day   = b.getOptionalDouble("day", 0);
	night = b.getOptionalDouble("night", 0);
	for (double const v : { day, night })
	{
		if (v != 0 && !(v >= 0.01 && v <= 1.5))
		{
			throw DataError(ST::format("vehicle '{}': brightness must be 0.01-1.5, not {}", profile, v));
		}
	}
}


const VehicleModel* VehicleModel::deserialize(const JsonValue &json, const ItemSystem* itemSystem, const MercSystem* mercSystem)
{
	auto obj = json.toObject();
	ST::string profile = obj.GetString("profile");
	auto mercProfile = mercSystem->getMercProfileInfoByName(profile);
	if (mercProfile == NULL) {
		throw DataError(ST::format("'{}' does not refer to a valid profile", profile));
	}
	if (mercProfile->mercType != MercType::VEHICLE && mercProfile->mercType != MercType::NOT_USED) {
		throw DataError(ST::format("Profile '{}' does not refer to a vehicle or unused profile", profile));
	}

	ST::string armourName = obj.GetString("armourType");
	const ItemModel* armour = itemSystem->getItemByName(armourName);
	if (!armour || !(armour->isArmour()))
	{
		throw DataError(ST::format("'{}' does not refer to an armour item", armourName));
	}

	unsigned int numSeats = obj.GetUInt("seats");
	if (numSeats > MAX_PASSENGERS_IN_VEHICLE)
	{
		// limited by struct VEHICLETYPE
		throw DataError(ST::format("Vehicles cannot have more than {} seats", MAX_PASSENGERS_IN_VEHICLE));
	}

	unsigned int const repairPointsDivisor = obj.getOptionalUInt("repairPointsDivisor", 10);
	if (repairPointsDivisor < 1 || repairPointsDivisor > 100)
	{
		throw DataError(ST::format("repairPointsDivisor must be 1-100, not {}", repairPointsDivisor));
	}

	unsigned int const slotLimitMultiplier = obj.getOptionalUInt("slotLimitMultiplier", 1);
	if (slotLimitMultiplier < 1 || slotLimitMultiplier > 100)
	{
		throw DataError(ST::format("slotLimitMultiplier must be 1-100, not {}", slotLimitMultiplier));
	}

	unsigned int const tacticalFuelPer100Tiles = obj.getOptionalUInt("tacticalFuelPer100Tiles", 200);
	if (tacticalFuelPer100Tiles > 10000)
	{
		throw DataError(ST::format("tacticalFuelPer100Tiles must be 0-10000, not {}", tacticalFuelPer100Tiles));
	}

	unsigned int const travelTimePerSector = obj.getOptionalUInt("travelTimePerSector", 30);
	if (travelTimePerSector < 1 || travelTimePerSector > 200)
	{
		throw DataError(ST::format("travelTimePerSector must be 1-200, not {}", travelTimePerSector));
	}

	unsigned int const fuelPerTravelMinute = obj.getOptionalUInt("fuelPerTravelMinute", 6);
	if (fuelPerTravelMinute > 100)
	{
		throw DataError(ST::format("fuelPerTravelMinute must be 0-100, not {}", fuelPerTravelMinute));
	}

	// docs/gun-stacking-plan.md, G9 (0 = the gun's own stack size)
	unsigned int const gunStackBigPocket = obj.getOptionalUInt("gunStackBigPocket", 0);
	if (gunStackBigPocket > 94)
	{
		throw DataError(ST::format("gunStackBigPocket must be 0-94, not {}", gunStackBigPocket));
	}
	unsigned int const gunStackSmallPocket = obj.getOptionalUInt("gunStackSmallPocket", 1);
	if (gunStackSmallPocket < 1 || gunStackSmallPocket > 94)
	{
		throw DataError(ST::format("gunStackSmallPocket must be 1-94, not {}", gunStackSmallPocket));
	}

	// docs/four-tanks-plan.md
	ST::string const kindName = obj.getOptionalString("kind", "vehicle");
	VehicleKind kind;
	if (kindName == "vehicle")         kind = VehicleKind::VEHICLE;
	else if (kindName == "tank")       kind = VehicleKind::TANK;
	else if (kindName == "helicopter") kind = VehicleKind::HELICOPTER;
	else if (kindName == "aeroplane")  kind = VehicleKind::AEROPLANE;
	else throw DataError(ST::format("vehicle kind must be \"vehicle\", \"tank\", \"helicopter\" or \"aeroplane\", not \"{}\"", kindName));

	// the tank's body and look (docs/four-tanks-plan.md, stage 2)
	std::optional<TankLook> tankLook;
	if (kind == VehicleKind::TANK)
	{
		if (!obj.has("tank")) throw DataError(ST::format("vehicle '{}': a tank needs its \"tank\" block", profile));
		JsonObject const t = obj["tank"].toObject();
		TankLook l;
		l.body = static_cast<uint8_t>(Internals::getBodyTypeEnumFromString(t.GetString("body")));
		if (!IsPlayerTankBody(l.body))
		{
			throw DataError(ST::format("vehicle '{}': tank body {} is no player's tank body", profile, t.GetString("body")));
		}
		ST::string const graphics = t.GetString("graphics");
		if (graphics == "layers")       l.layers = true;
		else if (graphics == "classic") l.layers = false;
		else throw DataError(ST::format("vehicle '{}': tank graphics must be \"layers\" or \"classic\", not \"{}\"", profile, graphics));
		if (l.layers)
		{
			l.hull      = t.GetString("hull");
			l.turret    = t.GetString("turret");
			l.structure = t.GetString("structure");
			l.wreck     = t.getOptionalString("wreck", "");
			if (!l.wreck.empty() && l.body == TANK_PLAYER2)
			{
				throw DataError(ST::format("vehicle '{}': the tank with body {} has no wreck of its own", profile, t.GetString("body")));
			}
			l.gun       = t.getOptionalString("gun", "");
			if (l.gun.empty() && (t.has("gunStepMs") || t.has("gunRest") || t.has("gunAim") || t.has("gunSound")))
			{
				throw DataError(ST::format("vehicle '{}': gunStepMs, gunRest, gunAim and gunSound need a \"gun\"", profile));
			}
			unsigned int const gunStepMs = t.getOptionalUInt("gunStepMs", 60);
			if (gunStepMs < 1 || gunStepMs > 2000)
			{
				throw DataError(ST::format("vehicle '{}': gunStepMs must be 1-2000, not {}", profile, gunStepMs));
			}
			l.gun_step_ms = uint16_t(gunStepMs);
			l.gun_rest    = t.getOptionalDouble("gunRest", 0);
			if (!(l.gun_rest >= -20 && l.gun_rest <= 90))
			{
				throw DataError(ST::format("vehicle '{}': gunRest must be -20 to 90 degrees, not {}", profile, l.gun_rest));
			}
			l.gun_sound = t.getOptionalString("gunSound");
			ParseGunElevationTable(t, "gunAim", -20, profile, l.gun_aim);
			ParseGunElevationTable(t, "gunArc", 5, profile, l.gun_arc);
			if (t.has("gunLock"))
			{
				if (l.gun.empty()) throw DataError(ST::format("vehicle '{}': a gunLock needs a \"gun\"", profile));
				JsonObject const k = t["gunLock"].toObject();
				l.gun_lock       = true;
				l.gun_lock_clear = k.getOptionalDouble("clear", l.gun_rest);
				if (!(l.gun_lock_clear >= l.gun_rest && l.gun_lock_clear <= 90))
				{
					throw DataError(ST::format("vehicle '{}': gunLock clear must be gunRest to 90 degrees, not {}", profile, l.gun_lock_clear));
				}
				unsigned int const lockStepMs = k.getOptionalUInt("stepMs", 120);
				if (lockStepMs < 1 || lockStepMs > 2000)
				{
					throw DataError(ST::format("vehicle '{}': gunLock stepMs must be 1-2000, not {}", profile, lockStepMs));
				}
				l.gun_lock_step_ms = uint16_t(lockStepMs);
				l.gun_lock_sound   = k.getOptionalString("sound");
			}
			for (ST::string const* const f : { &l.hull, &l.turret, &l.wreck, &l.gun })
			{
				if (f->size() > 49) throw DataError(ST::format("vehicle '{}': tank file name {} longer than 49 characters", profile, *f));
			}
		}
		else if (t.has("hull") || t.has("turret") || t.has("structure") || t.has("wreck") || t.has("gun") || t.has("gunLock"))
		{
			throw DataError(ST::format("vehicle '{}': the classic tank takes no hull, turret, structure, wreck or gun", profile));
		}
		l.day_brightness   = 0;
		l.night_brightness = 0;
		if (t.has("brightness")) ParseBrightness(t["brightness"].toObject(), profile, l.day_brightness, l.night_brightness);
		if (t.has("cannon"))
		{
			ST::string const cannonName = t.GetString("cannon");
			ItemModel const* const cannon = itemSystem->getItemByName(cannonName);
			if (!cannon || !cannon->asWeapon() || cannon->asWeapon()->internalType != "CANNON")
			{
				throw DataError(ST::format("vehicle '{}': '{}' does not refer to a CANNON", profile, cannonName));
			}
			l.cannon = cannon->getItemIndex();
		}
		l.fires_moving = t.getOptionalBool("fireOnTheMove", true);
		tankLook = l;
	}
	else if (obj.has("tank"))
	{
		throw DataError(ST::format("vehicle '{}': only a \"kind\": \"tank\" has a \"tank\" block", profile));
	}

	// a helicopter's rotors and flight (docs/ah-64d-apache-pipeline-plan.md)
	std::optional<HelicopterLook> helicopterLook;
	if ((kind == VehicleKind::HELICOPTER) != obj.has("helicopter"))
	{
		throw DataError(ST::format("vehicle '{}': a \"kind\": \"helicopter\", and nothing else, has a \"helicopter\" block", profile));
	}
	if (kind == VehicleKind::HELICOPTER)
	{
		try
		{
			JsonObject const h = obj["helicopter"].toObject();
			helicopterLook = ParseHelicopterLook(h);
			if (helicopterLook->min_crew > numSeats)
			{
				throw DataError(ST::format("minCrew: {} people don't fit in its {} seats", helicopterLook->min_crew, numSeats));
			}
			// (seats 1 and 2 are always the crew's)
			if (helicopterLook->drops_soldiers && numSeats <= std::max<int>(2, helicopterLook->min_crew))
			{
				throw DataError("dropsSoldiers needs more seats than the crew's");
			}
			if (h.has("gunItem"))
			{
				ST::string const name = h.GetString("gunItem");
				ItemModel const* const gun = itemSystem->getItemByName(name);
				if (!gun || !gun->isGun())
				{
					throw DataError(ST::format("gunItem: '{}' does not refer to a gun", name));
				}
				helicopterLook->gun_item = gun->getItemIndex();
			}
			for (size_t i = 0; i != helicopterLook->side_guns.size(); ++i)
			{
				JsonObject const g = h["sideGuns"].toVec()[i].toObject();
				if (!g.has("item")) continue;
				ST::string const name = g.GetString("item");
				ItemModel const* const gun = itemSystem->getItemByName(name);
				if (!gun || !gun->isGun())
				{
					throw DataError(ST::format("sideGuns: '{}' does not refer to a gun", name));
				}
				helicopterLook->side_guns[i].item = gun->getItemIndex();
			}
			if (h.has("rockets"))
			{
				ST::string const name = h["rockets"].toObject().GetString("item");
				ItemModel const* const item = itemSystem->getItemByName(name);
				WeaponModel const* const launcher = item ? item->asWeapon() : nullptr;
				if (!launcher || launcher->internalType != "LAW" || !launcher->shootsExplosiveCalibre())
				{
					throw DataError(ST::format("rockets: '{}' does not refer to a rocket launcher with a calibre", name));
				}
				if (launcher->ubMagSize != helicopterLook->rockets.points.size())
				{
					throw DataError(ST::format("rockets: {} points for the {} missiles of '{}'",
						helicopterLook->rockets.points.size(), launcher->ubMagSize, name));
				}
				if (helicopterLook->gun_item == 0) throw DataError("rockets need a gunItem, they are the second weapon");
				helicopterLook->rockets.item = item->getItemIndex();
			}
		}
		catch (std::exception const& e)
		{
			throw DataError(ST::format("vehicle '{}' helicopter: {}", profile, e.what()));
		}
	}

	// an aeroplane's engines and racks (docs/su-24m-fencer-pipeline-plan.md)
	if ((kind == VehicleKind::AEROPLANE) != obj.has("aeroplane"))
	{
		throw DataError(ST::format("vehicle '{}': a \"kind\": \"aeroplane\", and nothing else, has an \"aeroplane\" block", profile));
	}
	if (kind == VehicleKind::AEROPLANE)
	{
		try
		{
			JsonObject const a = obj["aeroplane"].toObject();
			helicopterLook = ParseAeroplaneLook(a);
			// (it carries its crew and nobody else)
			if (helicopterLook->min_crew != numSeats)
			{
				throw DataError(ST::format("minCrew: all its {} seats are the crew's, not {}", numSeats, helicopterLook->min_crew));
			}
			for (size_t i = 0; i != AeroplaneLook::RACKS; ++i)
			{
				AeroplaneRack& rack = helicopterLook->aeroplane->racks[i];
				ST::string const name = a["racks"].toVec()[i].toObject().GetString("item");
				ItemModel const* const item = itemSystem->getItemByName(name);
				WeaponModel const* const launcher = item ? item->asWeapon() : nullptr;
				if (!launcher || launcher->internalType != "LAW" || !launcher->shootsExplosiveCalibre())
				{
					throw DataError(ST::format("racks: '{}' does not refer to a rocket launcher with a calibre", name));
				}
				if (launcher->ubMagSize != rack.points.size())
				{
					throw DataError(ST::format("racks: {} points for the {} weapons of '{}'", rack.points.size(), launcher->ubMagSize, name));
				}
				rack.item = item->getItemIndex();
			}
			if (helicopterLook->aeroplane->racks[0].item == helicopterLook->aeroplane->racks[1].item)
			{
				throw DataError("racks: two different items");
			}
		}
		catch (std::exception const& e)
		{
			throw DataError(ST::format("vehicle '{}' aeroplane: {}", profile, e.what()));
		}
	}

	auto* const model = new VehicleModel(
		obj.GetString("enterSound"),
		obj.GetString("moveSound"),
		mercProfile->profileID,
		toMovementType(obj.GetString("movementType")),
		armour->getItemIndex(),
		numSeats,
		repairPointsDivisor,
		slotLimitMultiplier,
		tacticalFuelPer100Tiles,
		travelTimePerSector,
		fuelPerTravelMinute,
		gunStackBigPocket,
		gunStackSmallPocket,
		kind
		);
	model->tank_look = tankLook;
	model->helicopter_look = helicopterLook;
	model->hull   = obj.getOptionalString("hull", "");
	model->turret = obj.getOptionalString("turret", "");
	for (ST::string const* const f : { &model->hull, &model->turret })
	{
		if (f->size() > 49)
		{
			throw DataError(ST::format("vehicle '{}': file name {} longer than 49 characters", profile, *f));
		}
	}
	unsigned int const turretStepMs = obj.getOptionalUInt("turretStepMs", 0);
	if (turretStepMs > 2000)
	{
		throw DataError(ST::format("vehicle '{}': turretStepMs must be 0-2000, not {}", profile, turretStepMs));
	}
	model->turret_step_ms = uint16_t(turretStepMs);
	double const flashSpeed = obj.getOptionalDouble("flashSpeed", 1.0);
	if (!(flashSpeed >= 0.1 && flashSpeed <= 10))
	{
		throw DataError(ST::format("vehicle '{}': flashSpeed must be 0.1-10, not {}", profile, flashSpeed));
	}
	model->flash_speed = flashSpeed;
	double const moveSpeed = obj.getOptionalDouble("moveSpeed", 1.0);
	if (!(moveSpeed >= 0.1 && moveSpeed <= 10))
	{
		throw DataError(ST::format("vehicle '{}': moveSpeed must be 0.1-10, not {}", profile, moveSpeed));
	}
	model->move_speed = moveSpeed;
	// a vehicle's own brightness (a tank's is in its "tank" block)
	if (obj.has("brightness"))
	{
		if (kind == VehicleKind::TANK)
		{
			throw DataError(ST::format("vehicle '{}': a tank's brightness goes in its \"tank\" block", profile));
		}
		ParseBrightness(obj["brightness"].toObject(), profile, model->day_brightness, model->night_brightness);
	}
	if (obj.has("effects"))
	{
		try
		{
			model->effects = ParseVehicleEffects(obj["effects"].toObject());
		}
		catch (std::exception const& e)
		{
			throw DataError(ST::format("vehicle '{}' effects: {}", profile, e.what()));
		}
	}
	return model;
}

void VehicleModel::validateData(const std::vector<const VehicleModel*>& vehicles)
{
	if (vehicles.size() < NUMBER_OF_TYPES_OF_VEHICLES)
	{
		// the code has a lot of references to HELICOPTER(5)
		throw DataError(ST::format("There must be at least {} vehicle types", NUMBER_OF_TYPES_OF_VEHICLES));
	}
	// the code's own tank (docs/four-tanks-plan.md)
	if (!vehicles[TANK_CAR]->isTank())
	{
		throw DataError("vehicles.json: the tank (the 5th vehicle) must have \"kind\": \"tank\"");
	}
	if (vehicles[TANK_CAR]->tank_look->body != TANK_PLAYER)
	{
		throw DataError("vehicles.json: the tank (the 5th vehicle) must have the body TANK_PLAYER");
	}
	// a tank's hull is in its "tank" block, the other vehicles' pictures are the code's
	for (size_t v = 0; v != vehicles.size(); ++v)
	{
		// the code's helicopters (docs/ah-64d-apache-pipeline-plan.md) and no others: a new
		// one needs its place in the code's lists
		bool const aeroplane = IsModelAeroplaneType(UINT8(v));
		if (vehicles[v]->isAeroplane() != aeroplane)
		{
			throw DataError(ST::format("vehicles.json: vehicle {} {} \"kind\": \"aeroplane\"", v + 1, vehicles[v]->isAeroplane() ? "can't be of the" : "must be of the"));
		}
		if (vehicles[v]->isHelicopter() != (IsModelHelicopterType(UINT8(v)) && !aeroplane))
		{
			throw DataError(ST::format("vehicles.json: vehicle {} {} \"kind\": \"helicopter\"", v + 1, vehicles[v]->isHelicopter() ? "can't be of the" : "must be of the"));
		}
		bool const car = v == M1025_CAR || v == TIGR_CAR || vehicles[v]->isHelicopter();
		if ((!car && !IsModelTruckType(UINT8(v)) && !aeroplane && !vehicles[v]->hull.empty()) || (!car && !vehicles[v]->turret.empty()))
		{
			throw DataError("vehicles.json: only the M1025, the Tigr-M, the M923A2, the Ural-4320, the helicopters and the aeroplanes take a \"hull\" of their own, the two cars and the helicopters a \"turret\" (a tank's go in its \"tank\" block)");
		}
	}
	// each tank its own body
	for (size_t a = 0; a != vehicles.size(); ++a)
	{
		for (size_t b = a + 1; b != vehicles.size(); ++b)
		{
			if (vehicles[a]->tank_look && vehicles[b]->tank_look &&
				vehicles[a]->tank_look->body == vehicles[b]->tank_look->body)
			{
				throw DataError("vehicles.json: two tanks with one body");
			}
		}
	}
}
