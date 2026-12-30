#ifdef WITH_UNITTESTS

#include "DefaultContentManagerUT.h"
#include "FileMan.h"
#include "TestUtils.h"
#include "Animation_Data.h"
#include "ItemModel.h"
#include "ItemSystem.h"
#include "MagazineModel.h"
#include "WeaponModels.h"
#include "VehicleModel.h"
#include "Vehicles.h"

#include "gtest/gtest.h"

#include <algorithm>

TEST(TempFiles, createFile)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
	}

	std::vector<ST::string> results = cm->tempFiles()->findAllFilesInDir(ST::string(""), false, false, true);
	ASSERT_EQ(results.size(), 1u);
	EXPECT_STREQ(results[0].c_str(), "foo.txt");

	delete cm;
}

TEST(TempFiles, writeToFile)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		file->write("hello", 5);
	}

	// open for writing, but don't truncate
	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", false));
		ASSERT_EQ(file->size(), 5u);
	}

	// open with truncate and check that it is empty
	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		ASSERT_EQ(file->size(), 0u);
	}

	delete cm;
}

TEST(TempFiles, writeAndRead)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		file->write("hello", 5);
	}

	{
		char buf[10];
		AutoSGPFile file(cm->tempFiles()->openForReading("foo.txt"));
		file->read(buf, 5);
		buf[5] = 0;
		ASSERT_STREQ(buf, "hello");
	}

	delete cm;
}

TEST(TempFiles, append)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
		file->write("hello", 5);
	}

	{
		AutoSGPFile file(cm->tempFiles()->openForAppend("foo.txt"));
		file->write("hello", 5);
	}

	{
		AutoSGPFile file(cm->tempFiles()->openForReading("foo.txt"));
		ASSERT_EQ(file->size(), 10u);
	}

	delete cm;
}

TEST(TempFiles, deleteFile)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();

	{
		AutoSGPFile file(cm->tempFiles()->openForWriting("foo.txt", true));
	}

	std::vector<ST::string> results = cm->tempFiles()->findAllFilesInDir("", false, false, true);
	ASSERT_EQ(results.size(), 1u);

	cm->tempFiles()->deleteFile("foo.txt");

	results = cm->tempFiles()->findAllFilesInDir("", false, false, true);
	ASSERT_EQ(results.size(), 0u);

	delete cm;
}

TEST(ExternalizedData, readAllData)
{
	DefaultContentManager* cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	delete cm;
}

TEST(ExternalizedData, tankVehicleKind)
{
	// docs/four-tanks-plan.md: only the tanks have the tank's rules
	DefaultContentManager* cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	for (UINT8 v = 0; v < NUMBER_OF_TYPES_OF_VEHICLES; ++v)
	{
		bool const tank = v == TANK_CAR || v == TANK2_CAR || v == TANK3_CAR || v == TANK4_CAR ||
			v == TANK5_CAR || v == TANK6_CAR;
		EXPECT_EQ(cm->getVehicle(v)->isTank(), tank);
		EXPECT_EQ(cm->getVehicle(v)->tank_look.has_value(), tank);
	}
	// stage 2: the T-55 in layers with its own files
	TankLook const& l = *cm->getVehicle(TANK_CAR)->tank_look;
	EXPECT_EQ(l.body, TANK_PLAYER);
	EXPECT_TRUE(l.layers);
	EXPECT_EQ(l.hull, "anims/vehicles/tnk3_b_rot.sti");
	EXPECT_EQ(l.turret, "anims/vehicles/tnk3_b_tur.sti");
	EXPECT_EQ(l.structure, "anims/STRUCTDATA/TNK3_ROT.JSD");
	// docs/tank-wrecks-plan.md: the new tanks' wrecks, the classic tank none
	EXPECT_EQ(l.wreck, "anims/corpses/t55_wreck.sti");
	EXPECT_EQ(cm->getVehicle(TANK3_CAR)->tank_look->wreck, "anims/corpses/m1a2_wreck.sti");
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->tank_look->wreck, "anims/corpses/t90_wreck.sti");
	EXPECT_TRUE(cm->getVehicle(TANK2_CAR)->tank_look->wreck.empty());
	EXPECT_EQ(l.day_brightness, 0);
	// its running gear (tnk3_rot_trk, 16 phases): a cycle is a whole turn of a road wheel
	EXPECT_DOUBLE_EQ(cm->getVehicle(TANK_CAR)->effects.track_link, 2.33);
	// docs/vehicle-flash-and-move-speed-plan.md stage 1: every vehicle's flashSpeed 1 as shipped
	for (UINT8 v = 0; v < NUMBER_OF_TYPES_OF_VEHICLES; ++v)
	{
		EXPECT_DOUBLE_EQ(cm->getVehicle(v)->flash_speed, 1.0);
		// stage 2; the trucks (docs/m923a2-pipeline-plan.md, T6) and the helicopter slower
		EXPECT_DOUBLE_EQ(cm->getVehicle(v)->move_speed, IsModelTruckType(v) || IsModelHelicopterType(v) ? 0.8 : 1.0);
	}
	// stage 3: the classic tank, its own body
	TankLook const& c = *cm->getVehicle(TANK2_CAR)->tank_look;
	EXPECT_EQ(c.body, TANK_PLAYER2);
	EXPECT_FALSE(c.layers);
	EXPECT_TRUE(c.hull.empty());
	// docs/classic-tank-effects-plan.md stage 1: its effects from the 2D pictures
	VehicleEffects const& fx = cm->getVehicle(TANK2_CAR)->effects;
	EXPECT_EQ(fx.exhaust, VehicleExhaust::DIESEL);
	EXPECT_DOUBLE_EQ(fx.units_per_metre, 10);
	EXPECT_EQ(fx.exhaust_points.size(), 2u);
	EXPECT_EQ(fx.track_points.size(), 2u);
	EXPECT_EQ(fx.track_front_points.size(), 2u);
	ASSERT_EQ(fx.lamp_points.size(), 2u);
	EXPECT_DOUBLE_EQ(fx.lamp_points[0].forward, 2.45);
	EXPECT_DOUBLE_EQ(fx.muzzle_up, 1.2);
	// stage 4: tanks 3 and 4 in layers, each its own body and files
	EXPECT_EQ(cm->getVehicle(TANK3_CAR)->tank_look->body, TANK_PLAYER3);
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->tank_look->body, TANK_PLAYER4);
	EXPECT_EQ(cm->getVehicle(TANK3_CAR)->tank_look->hull, "anims/vehicles/tnk4_b_rot.sti");
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->tank_look->structure, "anims/STRUCTDATA/TNK5_ROT.JSD");
	// docs/t90-pipeline-plan.md stage G3: the T-90's track link
	VehicleEffects const& t90 = cm->getVehicle(TANK4_CAR)->effects;
	EXPECT_DOUBLE_EQ(t90.track_link, 0.552); // four links a cycle
	// stage G1 / G4 data: one exhaust on the left side, the lamps on the glacis
	EXPECT_EQ(t90.exhaust, VehicleExhaust::DIESEL);
	EXPECT_DOUBLE_EQ(t90.units_per_metre, 13);
	ASSERT_EQ(t90.exhaust_points.size(), 1u);
	EXPECT_LT(t90.exhaust_points[0].right, 0);
	EXPECT_EQ(t90.track_points.size(), 2u);
	EXPECT_EQ(t90.track_front_points.size(), 2u);
	EXPECT_EQ(t90.lamp_points.size(), 2u);
	EXPECT_DOUBLE_EQ(t90.muzzle_up, 1.72);
	// docs/wheel-marks-standard.md: the 3D Hummer's wheels, a whole turn a cycle;
	// since docs/m1025-separate-vehicle-plan.md M-1 the M1025's (profile 237, its own type)
	VehicleEffects const& hummer = cm->getVehicle(M1025_CAR)->effects;
	EXPECT_DOUBLE_EQ(hummer.track_link, 2.57);
	EXPECT_DOUBLE_EQ(hummer.units_per_metre, 13);
	// H-G1: its diesel on the right, the dust behind the tyres, the lamps in the grille
	EXPECT_EQ(hummer.exhaust, VehicleExhaust::DIESEL);
	ASSERT_EQ(hummer.exhaust_points.size(), 1u);
	EXPECT_GT(hummer.exhaust_points[0].right, 0);
	EXPECT_EQ(hummer.track_points.size(), 2u);
	EXPECT_EQ(hummer.track_front_points.size(), 2u);
	ASSERT_EQ(hummer.lamp_points.size(), 2u);
	EXPECT_DOUBLE_EQ(hummer.lamp_points[0].forward, 2.02);
	// H-G2: the M1025's own brightness (the user, 2026-12-14); none for the other cars
	EXPECT_DOUBLE_EQ(cm->getVehicle(M1025_CAR)->day_brightness, 1.0);
	EXPECT_DOUBLE_EQ(cm->getVehicle(M1025_CAR)->night_brightness, 0.3);
	for (UINT8 v = 0; v < NUMBER_OF_TYPES_OF_VEHICLES; ++v)
	{
		if (v == M1025_CAR || v == TIGR_CAR || IsModelTruckType(v) || IsModelHelicopterType(v)) continue;
		EXPECT_EQ(cm->getVehicle(v)->day_brightness, 0);
		EXPECT_EQ(cm->getVehicle(v)->night_brightness, 0);
	}
	// docs/m1025-separate-vehicle-plan.md M-1: the M1025 its own profile and turret speed,
	// the classic Hummer keeps its turret's speed (D1 B)
	EXPECT_EQ(cm->getVehicle(M1025_CAR)->profile, 237);
	EXPECT_EQ(cm->getVehicle(HUMMER)->profile, 160);
	EXPECT_EQ(cm->getVehicle(M1025_CAR)->turret_step_ms, 80);
	EXPECT_EQ(cm->getVehicle(HUMMER)->turret_step_ms, 80);
	EXPECT_FALSE(cm->getVehicle(M1025_CAR)->isTank());
	// section 8: the M1025's hull picture chosen in the data, the other cars' by the code
	EXPECT_EQ(cm->getVehicle(M1025_CAR)->hull, "anims/vehicles/m1025_c.sti");
	EXPECT_TRUE(cm->getVehicle(HUMMER)->hull.empty());
	EXPECT_TRUE(cm->getVehicle(TANK3_CAR)->hull.empty());
	// docs/tigr-m-pipeline-plan.md E1: the Tigr-M with the M1025's values, its own pictures and points
	VehicleModel const& tigr = *cm->getVehicle(TIGR_CAR);
	VehicleModel const& m1025 = *cm->getVehicle(M1025_CAR);
	EXPECT_EQ(tigr.profile, 240);
	EXPECT_FALSE(tigr.isTank());
	EXPECT_EQ(tigr.hull, "anims/vehicles/tigr_c.sti");
	EXPECT_EQ(tigr.turret, "anims/vehicles/tigr_c_tur.sti");
	EXPECT_EQ(tigr.armour_type, m1025.armour_type);
	EXPECT_EQ(tigr.turret_step_ms, m1025.turret_step_ms);
	EXPECT_DOUBLE_EQ(tigr.day_brightness, m1025.day_brightness);
	EXPECT_DOUBLE_EQ(tigr.night_brightness, m1025.night_brightness);
	EXPECT_DOUBLE_EQ(tigr.effects.track_link, 3.22);
	EXPECT_EQ(tigr.effects.exhaust_points.size(), 1u);
	EXPECT_EQ(tigr.effects.track_points.size(), 2u);
	EXPECT_EQ(tigr.effects.lamp_points.size(), 2u);
	// docs/m923a2-pipeline-plan.md E1: the truck, twenty seats, twice the Hummer's cargo, no turret
	VehicleModel const& truck = *cm->getVehicle(M923_CAR);
	EXPECT_EQ(truck.profile, 241);
	EXPECT_FALSE(truck.isTank());
	EXPECT_EQ(truck.hull, "anims/vehicles/m923_c.sti");
	EXPECT_TRUE(truck.turret.empty());
	EXPECT_EQ(truck.seats, 20);
	EXPECT_LE(truck.seats, MAX_PASSENGERS_IN_VEHICLE);
	EXPECT_EQ(truck.slot_limit_multiplier, 2 * m1025.slot_limit_multiplier);
	EXPECT_EQ(truck.armour_type, cm->getVehicle(ICE_CREAM_TRUCK)->armour_type);
	EXPECT_DOUBLE_EQ(truck.day_brightness, 0.85);
	EXPECT_DOUBLE_EQ(truck.effects.track_link, 3.27);
	EXPECT_EQ(truck.effects.exhaust_points.size(), 1u);
	EXPECT_EQ(truck.effects.track_points.size(), 2u);
	EXPECT_EQ(truck.effects.lamp_points.size(), 2u);
	// docs/ural-4320-pipeline-plan.md E1: the M923A2's values, thirty seats
	VehicleModel const& ural = *cm->getVehicle(URAL_CAR);
	EXPECT_EQ(ural.profile, 242);
	EXPECT_FALSE(ural.isTank());
	EXPECT_EQ(ural.hull, "anims/vehicles/ural.sti");
	EXPECT_TRUE(ural.turret.empty());
	EXPECT_EQ(ural.seats, 30);
	EXPECT_LE(ural.seats, MAX_PASSENGERS_IN_VEHICLE);
	EXPECT_EQ(ural.slot_limit_multiplier, truck.slot_limit_multiplier);
	EXPECT_EQ(ural.armour_type, truck.armour_type);
	EXPECT_DOUBLE_EQ(ural.day_brightness, truck.day_brightness);
	EXPECT_DOUBLE_EQ(ural.effects.track_link, 3.32);
	EXPECT_EQ(ural.effects.exhaust_points.size(), 1u);
	EXPECT_EQ(ural.effects.track_points.size(), 2u);
	EXPECT_EQ(ural.effects.lamp_points.size(), 2u);
	// docs/ah-64d-apache-pipeline-plan.md: the first of its kind, a Pilot and a Gunner, the
	// flight height chosen in the game; Skyrider's helicopter is not of this kind
	for (UINT8 v = 0; v < NUMBER_OF_TYPES_OF_VEHICLES; ++v)
	{
		// (an aeroplane goes through the helicopters' machinery, docs/su-24m-fencer-pipeline-plan.md)
		EXPECT_EQ(cm->getVehicle(v)->isAeroplane(), IsModelAeroplaneType(v));
		EXPECT_EQ(cm->getVehicle(v)->isHelicopter(), IsModelHelicopterType(v) && !IsModelAeroplaneType(v));
		EXPECT_EQ(cm->getVehicle(v)->helicopter_look.has_value(), IsModelHelicopterType(v));
	}
	VehicleModel const& apache = *cm->getVehicle(AH64_HELI);
	EXPECT_EQ(apache.profile, 243);
	EXPECT_FALSE(apache.isTank());
	EXPECT_EQ(apache.hull, "anims/vehicles/ah64.sti");
	EXPECT_FALSE(apache.turret.empty());
	EXPECT_EQ(apache.seats, NUM_HELICOPTER_ROLES);
	EXPECT_DOUBLE_EQ(apache.effects.track_link, 2.054);
	EXPECT_EQ(apache.effects.exhaust, VehicleExhaust::TURBINE);
	EXPECT_EQ(apache.effects.exhaust_points.size(), 2u);
	EXPECT_EQ(apache.effects.track_points.size(), 2u);
	EXPECT_EQ(apache.effects.lamp_points.size(), 1u);
	HelicopterLook const& flight = *apache.helicopter_look;
	EXPECT_EQ(flight.blades, 4);
	EXPECT_DOUBLE_EQ(flight.hub.up, 3.74);
	EXPECT_LE(flight.rotor_smear, 45);
	EXPECT_GT(flight.rotor_speed, 0);
	EXPECT_EQ(flight.flight_heights, (std::vector<uint16_t>{ 200 }));
	EXPECT_FALSE(flight.rotor_sound.empty());
	// its own panel, and its landings among enemies cost nothing (docs/helicopter-panel-plan.md)
	EXPECT_FALSE(flight.panel.empty());
	EXPECT_EQ(flight.landing_cost_map_edges, 0u);
	EXPECT_EQ(flight.landing_cost_anywhere, 0u);
	// stage G5: the gun under its nose, with ammunition of its calibre
	EXPECT_EQ(flight.gun_item, cm->getItemByName("M230")->getItemIndex());
	EXPECT_DOUBLE_EQ(flight.gun_arc, 90);
	EXPECT_EQ(apache.turret_step_ms, 90);
	int belts = 0;
	for (MagazineModel const* const mag : cm->getMagazines())
	{
		if (mag->calibre != cm->getWeapon(flight.gun_item)->calibre) continue;
		EXPECT_EQ(mag->capacity, cm->getWeapon(flight.gun_item)->ubMagSize);
		++belts;
	}
	EXPECT_EQ(belts, 2);
	// stage G6: eight missiles, each shown at its own place under the wings, items of their own
	ASSERT_NE(flight.rockets.item, 0);
	WeaponModel const& launcher = *cm->getWeapon(flight.rockets.item);
	EXPECT_EQ(launcher.getInternalName(), "HELLFIRE_LAUNCHER");
	EXPECT_EQ(launcher.ubMagSize, 8);
	EXPECT_EQ(flight.rockets.points.size(), size_t(launcher.ubMagSize));
	EXPECT_EQ(flight.rockets.angles.size(), 7u);
	EXPECT_FALSE(flight.rockets.picture.empty());
	EXPECT_FALSE(flight.rockets.flash.empty());
	EXPECT_TRUE(launcher.shootsExplosiveCalibre());
	EXPECT_EQ(cm->getItemByName("AGM114_HELLFIRE")->getItemIndex(), 4018);
	// docs/mi-24v-hind-e-pipeline-plan.md G1: the second one, six soldiers beside its crew of
	// two, five blades that turn the other way; else as the first
	VehicleModel const& hind = *cm->getVehicle(MI24_HELI);
	EXPECT_EQ(hind.profile, 244);
	EXPECT_EQ(hind.hull, "anims/vehicles/mi24.sti");
	EXPECT_EQ(hind.turret, "anims/vehicles/mi24_gun.sti");
	EXPECT_EQ(hind.seats, 8);
	EXPECT_LE(hind.seats, MAX_PASSENGERS_IN_VEHICLE);
	EXPECT_EQ(hind.armour_type, apache.armour_type);
	EXPECT_DOUBLE_EQ(hind.day_brightness, apache.day_brightness);
	EXPECT_DOUBLE_EQ(hind.night_brightness, apache.night_brightness);
	EXPECT_EQ(hind.effects.exhaust, VehicleExhaust::TURBINE);
	EXPECT_DOUBLE_EQ(hind.effects.units_per_metre, apache.effects.units_per_metre);
	EXPECT_EQ(hind.effects.exhaust_points.size(), 2u);
	EXPECT_EQ(hind.effects.track_points.size(), 2u);
	EXPECT_EQ(hind.effects.lamp_points.size(), 1u);
	HelicopterLook const& transport = *hind.helicopter_look;
	EXPECT_EQ(transport.blades, 5);
	EXPECT_TRUE(transport.rotor_clockwise);
	EXPECT_FALSE(flight.rotor_clockwise);
	// (the last of its blurred pictures, half of the way between two blades)
	EXPECT_DOUBLE_EQ(transport.rotor_smear, 180.0 / transport.blades);
	EXPECT_DOUBLE_EQ(transport.tail_repeat, 120);
	EXPECT_TRUE(transport.drops_soldiers);
	EXPECT_FALSE(flight.drops_soldiers);
	EXPECT_EQ(transport.min_crew, 2);
	EXPECT_EQ(flight.min_crew, 2);
	EXPECT_EQ(transport.flight_heights, flight.flight_heights);
	EXPECT_EQ(transport.panel, flight.panel);
	EXPECT_DOUBLE_EQ(transport.gun_arc, 60);
	// G2: its gun, belts of the gun's size (the OSV-96 has the same calibre), eight missiles
	WeaponModel const& yakb = *cm->getWeapon(transport.gun_item);
	EXPECT_EQ(yakb.getInternalName(), "YAKB_127");
	EXPECT_FALSE(yakb.hasSingleShot());
	EXPECT_EQ(std::count_if(cm->getMagazines().begin(), cm->getMagazines().end(),
		[&](MagazineModel const* const mag) { return yakb.matches(mag); }), 2);
	WeaponModel const& tubes = *cm->getWeapon(transport.rockets.item);
	EXPECT_EQ(tubes.getInternalName(), "ATAKA_LAUNCHER");
	EXPECT_EQ(transport.rockets.points.size(), size_t(tubes.ubMagSize));
	EXPECT_EQ(transport.rockets.points.size(), 8u);
	EXPECT_EQ(transport.rockets.angles, flight.rockets.angles);
	EXPECT_FALSE(transport.rockets.picture.empty());
	EXPECT_FALSE(transport.rockets.flash.empty());
	EXPECT_EQ(cm->getItemByName("ATAKA_9M120")->getItemIndex(), 4019);
	// docs/mh-47e-chinook-pipeline-plan.md G1: the third one, two main rotors, a crew of four
	// and 30 soldiers
	VehicleModel const& chinook = *cm->getVehicle(MH47_HELI);
	EXPECT_EQ(chinook.profile, 245);
	EXPECT_EQ(chinook.hull, "anims/vehicles/mh47.sti");
	EXPECT_TRUE(chinook.turret.empty());
	EXPECT_EQ(chinook.seats, 34);
	EXPECT_LE(chinook.seats, MAX_PASSENGERS_IN_VEHICLE);
	EXPECT_EQ(chinook.armour_type, apache.armour_type);
	EXPECT_DOUBLE_EQ(chinook.effects.units_per_metre, apache.effects.units_per_metre);
	EXPECT_EQ(chinook.effects.exhaust_points.size(), 2u);
	HelicopterLook const& tandem = *chinook.helicopter_look;
	EXPECT_EQ(tandem.blades, 3);
	EXPECT_TRUE(tandem.has_rear_rotor);
	EXPECT_FALSE(flight.has_rear_rotor);
	EXPECT_LT(tandem.rear_hub.forward, tandem.hub.forward);
	EXPECT_GT(tandem.rear_hub.up, tandem.hub.up);
	EXPECT_DOUBLE_EQ(tandem.rotor_smear, 180.0 / tandem.blades);
	EXPECT_EQ(tandem.min_crew, 4);
	EXPECT_EQ(tandem.crew_roles, (std::vector<ST::string>{ "Pilot", "Co-Pilot", "Crew Chief (Gunner)", "Flight Engineer (Gunner)" }));
	EXPECT_TRUE(flight.crew_roles.empty());
	ASSERT_EQ(tandem.side_guns.size(), 2u);
	EXPECT_NE(tandem.side_guns[0].right, tandem.side_guns[1].right);
	// G2: a Minigun on each side, each with its own gunner, and belts of its size
	EXPECT_EQ(tandem.gun_item, 0);
	EXPECT_EQ(tandem.side_guns[0].gunner, 2);
	EXPECT_EQ(tandem.side_guns[1].gunner, 3);
	for (HelicopterSideGun const& gun : tandem.side_guns)
	{
		WeaponModel const& m134 = *cm->getWeapon(gun.item);
		EXPECT_EQ(m134.getInternalName(), "M134");
		EXPECT_TRUE(m134.canBurst());
		EXPECT_DOUBLE_EQ(gun.arc, 60);
		EXPECT_EQ(std::count_if(cm->getMagazines().begin(), cm->getMagazines().end(),
			[&](MagazineModel const* const mag) { return m134.matches(mag) && mag->capacity == m134.ubMagSize; }), 3);
	}
	// G3: three soldiers at once down behind the ramp, the ropes a tile from each other
	EXPECT_TRUE(tandem.drops_soldiers);
	ASSERT_EQ(tandem.rope_points.size(), 3u);
	EXPECT_EQ(transport.rope_points.size(), 1u);
	EXPECT_EQ(tandem.drop_directions, (std::array<uint8_t, 2>{ { 0, 24 } }));
	EXPECT_EQ(transport.drop_directions, (std::array<uint8_t, 2>{ { 4, 20 } }));
	EXPECT_NEAR(std::abs(tandem.rope_points[1].right) * chinook.effects.units_per_metre, 10, 2);
	EXPECT_EQ(tandem.flight_heights, flight.flight_heights);
	EXPECT_EQ(tandem.panel, flight.panel);
	// docs/mi-26-halo-pipeline-plan.md G1: the fourth one, unarmed, a crew of four and 80 soldiers
	VehicleModel const& halo = *cm->getVehicle(MI26_HELI);
	EXPECT_EQ(halo.profile, 246);
	EXPECT_EQ(halo.hull, "anims/vehicles/mi26.sti");
	EXPECT_TRUE(halo.turret.empty());
	EXPECT_EQ(halo.seats, MAX_PASSENGERS_IN_VEHICLE);
	EXPECT_EQ(halo.armour_type, apache.armour_type);
	EXPECT_DOUBLE_EQ(halo.effects.units_per_metre, apache.effects.units_per_metre);
	EXPECT_EQ(halo.effects.exhaust_points.size(), 2u);
	HelicopterLook const& large = *halo.helicopter_look;
	EXPECT_EQ(large.blades, 8);
	EXPECT_TRUE(large.rotor_clockwise);
	EXPECT_FALSE(large.has_rear_rotor);
	EXPECT_DOUBLE_EQ(large.rotor_smear, 180.0 / large.blades);
	EXPECT_GT(large.rotor_radius, 1.7 * tandem.rotor_radius);
	EXPECT_EQ(large.min_crew, 4);
	EXPECT_EQ(large.crew_roles, (std::vector<ST::string>{ "Pilot", "Co-Pilot", "Crew Chief", "Flight Engineer" }));
	EXPECT_EQ(large.gun_item, 0);
	EXPECT_EQ(large.rockets.item, 0);
	EXPECT_TRUE(large.side_guns.empty());
	// they walk out over its ramp, never down a rope
	EXPECT_TRUE(large.drops_soldiers);
	EXPECT_TRUE(large.rope_points.empty());
	EXPECT_EQ(large.ramp_way.size(), 5u);
	EXPECT_EQ(large.drop_directions[0], 0);
	EXPECT_EQ(large.drop_directions[1], 24);
	EXPECT_GT(large.ramp_doors.side, 0);
	// docs/su-24m-fencer-pipeline-plan.md G1: the first aeroplane, two of a crew, two missiles, two bombs
	VehicleModel const& fencer = *cm->getVehicle(SU24_PLANE);
	EXPECT_EQ(fencer.profile, 247);
	EXPECT_EQ(fencer.hull, "anims/vehicles/su24.sti");
	EXPECT_TRUE(fencer.turret.empty());
	EXPECT_EQ(fencer.seats, 2);
	EXPECT_DOUBLE_EQ(fencer.effects.track_link, 2.963);
	EXPECT_DOUBLE_EQ(fencer.effects.units_per_metre, apache.effects.units_per_metre);
	HelicopterLook const& plane = *fencer.helicopter_look;
	EXPECT_EQ(plane.min_crew, 2);
	EXPECT_EQ(plane.crew_roles, (std::vector<ST::string>{ "Pilot", "Navigator" }));
	EXPECT_EQ(plane.gun_item, 0);
	EXPECT_EQ(plane.rockets.item, 0);
	EXPECT_DOUBLE_EQ(plane.rotor_radius, 0);
	EXPECT_FALSE(plane.drops_soldiers);
	EXPECT_FALSE(large.aeroplane.has_value());
	ASSERT_TRUE(plane.aeroplane.has_value());
	EXPECT_EQ(plane.aeroplane->racks[0].item, cm->getWeaponByName("KH29T_RACK")->getItemIndex());
	EXPECT_EQ(plane.aeroplane->racks[1].item, cm->getWeaponByName("KAB1500L_RACK")->getItemIndex());
	EXPECT_DOUBLE_EQ(plane.aeroplane->landing_run, 60);
	EXPECT_DOUBLE_EQ(plane.aeroplane->least_landing_run, 45);
	EXPECT_DOUBLE_EQ(plane.aeroplane->landing_speed, 30);
	EXPECT_DOUBLE_EQ(plane.aeroplane->landing_sound_touch, 4);
	EXPECT_EQ(plane.aeroplane->landing_sound, "sounds/su24_landing.wav");
	for (AeroplaneRack const& r : plane.aeroplane->racks) EXPECT_LT(r.points[0].right, r.points[1].right); // left, right
	EXPECT_EQ(tandem.rope_points.size(), 3u);
	EXPECT_EQ(tandem.ramp_doors.side, 0);
	EXPECT_EQ(large.flight_heights, flight.flight_heights);
	EXPECT_EQ(large.panel, flight.panel);
	// left and right in turn, the lower ones first
	for (size_t i = 0; i != 8; ++i)
	{
		EXPECT_EQ(transport.rockets.points[i].right < 0, i % 2 == 0) << i;
		EXPECT_EQ(transport.rockets.points[i].up < 1.2, i < 4) << i;
	}
	// M-3: the classic Hummer's effects on its 2D pictures, its picture 4 px left and
	// 4 px down (screen x = 2 (dx - dy), y = dx + dy); none shifted otherwise
	VehicleEffects const& classic = cm->getVehicle(HUMMER)->effects;
	EXPECT_EQ(classic.exhaust, VehicleExhaust::DIESEL);
	EXPECT_DOUBLE_EQ(classic.units_per_metre, 10);
	EXPECT_EQ(classic.track_points.size(), 2u);
	EXPECT_EQ(classic.lamp_points.size(), 2u);
	EXPECT_DOUBLE_EQ(2 * (classic.shift_x - classic.shift_y), -4);
	EXPECT_DOUBLE_EQ(classic.shift_x + classic.shift_y, 4);
	EXPECT_DOUBLE_EQ(cm->getVehicle(M1025_CAR)->effects.shift_x, 0);
	EXPECT_DOUBLE_EQ(cm->getVehicle(TANK2_CAR)->effects.shift_y, 0);
	// stage G5: between the T-55 and the M1A2
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->armour_type, SPECTRA_VEST_18);
	EXPECT_EQ(cm->getVehicle(TANK4_CAR)->turret_step_ms, 100);
	// docs/m109a6-paladin-pipeline-plan.md E1: the howitzer, its own cannon, no fire
	// on the move (H7); the tanks keep TANK_CANNON and fire driving
	VehicleModel const& m109 = *cm->getVehicle(TANK5_CAR);
	EXPECT_EQ(m109.profile, 238);
	EXPECT_EQ(m109.tank_look->body, TANK_PLAYER5);
	EXPECT_TRUE(m109.tank_look->layers);
	EXPECT_EQ(m109.tank_look->hull, "anims/vehicles/m109_b_rot.sti");
	EXPECT_EQ(m109.tank_look->structure, "anims/STRUCTDATA/M109_ROT.JSD");
	EXPECT_EQ(m109.tank_look->cannon, cm->getItemByName("HOWITZER_155MM")->getItemIndex());
	EXPECT_FALSE(m109.tank_look->fires_moving);
	// docs/2s19-msta-pipeline-plan.md E1: the second howitzer, with the Paladin's values
	VehicleModel const& msta = *cm->getVehicle(TANK6_CAR);
	EXPECT_EQ(msta.profile, 239);
	EXPECT_EQ(msta.tank_look->body, TANK_PLAYER6);
	EXPECT_TRUE(msta.tank_look->layers);
	EXPECT_EQ(msta.tank_look->hull, "anims/vehicles/2s19_b_rot.sti");
	EXPECT_EQ(msta.tank_look->structure, "anims/STRUCTDATA/2S19_ROT.JSD");
	EXPECT_EQ(msta.tank_look->cannon, cm->getItemByName("HOWITZER_152MM")->getItemIndex());
	EXPECT_FALSE(msta.tank_look->fires_moving);
	EXPECT_EQ(msta.armour_type, m109.armour_type);
	EXPECT_EQ(msta.turret_step_ms, m109.turret_step_ms);
	// E2: its own gun, level in the travel lock, else the Paladin's shots
	EXPECT_EQ(msta.tank_look->gun, "anims/vehicles/2s19_b_gun.sti");
	EXPECT_DOUBLE_EQ(msta.tank_look->gun_rest, 0);
	EXPECT_TRUE(msta.tank_look->gun_lock);
	EXPECT_DOUBLE_EQ(msta.tank_look->gun_lock_clear, 8);
	EXPECT_EQ(msta.tank_look->gun_step_ms, m109.tank_look->gun_step_ms);
	EXPECT_EQ(msta.tank_look->gun_lock_step_ms, m109.tank_look->gun_lock_step_ms);
	EXPECT_EQ(msta.tank_look->gun_aim, m109.tank_look->gun_aim);
	EXPECT_EQ(msta.tank_look->gun_arc, m109.tank_look->gun_arc);
	// E3: its wreck; the Paladin's sounds (N8)
	EXPECT_EQ(msta.tank_look->wreck, "anims/corpses/2s19_wreck.sti");
	EXPECT_EQ(msta.tank_look->gun_sound, m109.tank_look->gun_sound);
	EXPECT_EQ(msta.tank_look->gun_lock_sound, m109.tank_look->gun_lock_sound);
	EXPECT_LT(msta.effects.exhaust_points.at(0).right, 0); // on its left side
	EXPECT_DOUBLE_EQ(msta.effects.track_link, 0.54); // B3: four links a cycle
	// E2: its elevating gun, at rest at the travel lock's 8 degrees
	EXPECT_EQ(m109.tank_look->gun, "anims/vehicles/m109_b_gun.sti");
	EXPECT_EQ(m109.tank_look->gun_step_ms, 60);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_rest, 8);
	EXPECT_EQ(m109.tank_look->gun_sound, "sounds/m109_gun_motor.wav");
	EXPECT_EQ(m109.tank_look->gun_lock_sound, "sounds/m109_gun_lock.wav");
	EXPECT_EQ(m109.tank_look->wreck, "anims/corpses/m109_wreck_brown.sti"); // the user's choice
	ASSERT_EQ(m109.tank_look->gun_aim.size(), 2u);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_aim[0].first, 40);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_aim[1].second, 8);
	// its arc (docs/m109a6-paladin-indirect-fire-plan.md, I2, I5)
	ASSERT_EQ(m109.tank_look->gun_arc.size(), 3u);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_arc.front().first, 15);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_arc.front().second, 72);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_arc.back().first, 100);
	EXPECT_TRUE(cm->getVehicle(TANK3_CAR)->tank_look->gun_arc.empty());
	// E3: its travel lock
	EXPECT_TRUE(m109.tank_look->gun_lock);
	EXPECT_DOUBLE_EQ(m109.tank_look->gun_lock_clear, 16);
	EXPECT_EQ(m109.tank_look->gun_lock_step_ms, 120);
	EXPECT_FALSE(cm->getVehicle(TANK3_CAR)->tank_look->gun_lock);
	EXPECT_TRUE(cm->getVehicle(TANK3_CAR)->tank_look->gun.empty());
	EXPECT_GT(m109.effects.exhaust_points.at(0).right, 0);
	EXPECT_DOUBLE_EQ(m109.effects.track_link, 0.554); // B3: four links a cycle
	for (UINT8 const v : { TANK_CAR, TANK2_CAR, TANK3_CAR, TANK4_CAR })
	{
		EXPECT_EQ(cm->getVehicle(v)->tank_look->cannon, NOTHING);
		EXPECT_TRUE(cm->getVehicle(v)->tank_look->fires_moving);
	}
	delete cm;
}

TEST(ExternalizedData, vehicleShadowFileName)
{
	// docs/vehicle-code-shadow-plan.md: <hull>_shd next to the hull picture
	EXPECT_EQ(VehicleShadowFileName("anims/vehicles/tnk3_rot.sti"), "anims/vehicles/tnk3_rot_shd.sti");
	EXPECT_EQ(VehicleShadowFileName("anims/vehicles/tnk3_rot.png"), "anims/vehicles/tnk3_rot_shd.png");
	EXPECT_EQ(VehicleShadowFileName("tnk3_rot"), "tnk3_rot_shd.sti");
}

TEST(ExternalizedData, vehicleShadowMasks)
{
	// docs/vehicle-code-shadow-plan.md stage 3: a frame decoded, two joined
	// row 0: 1 transparent, 2 pixels; row 1: 3 pixels
	UINT8 const data[] = { 0x81, 2, 254, 254, 0, 3, 254, 254, 254, 0 };
	std::vector<UINT8> const px = DecodeShadowFrame(data, sizeof(data), 3, 2);
	EXPECT_EQ(px, (std::vector<UINT8>{ 0, 1, 1, 1, 1, 1 }));
	UINT8 const wide[] = { 4, 1, 1, 1, 1, 0 };
	EXPECT_THROW(DecodeShadowFrame(wide, sizeof(wide), 3, 1), std::runtime_error);
	UINT8 const shortdata[] = { 2, 1 };
	EXPECT_THROW(DecodeShadowFrame(shortdata, sizeof(shortdata), 3, 1), std::runtime_error);

	VehicleShadowMask a;
	a.x = -2; a.y = 0; a.w = 2; a.h = 1; a.px = { 1, 1 };
	VehicleShadowMask b;
	b.x = 0; b.y = 0; b.w = 2; b.h = 2; b.px = { 1, 0, 0, 1 };
	// b moved by (-1, 1): covers x -1..0, y 1..2; a: x -2..-1, y 0
	VehicleShadowMask const m = JoinShadowMasks(a, b, -1, 1);
	EXPECT_EQ(m.x, -2);
	EXPECT_EQ(m.y, 0);
	EXPECT_EQ(m.w, 3);
	EXPECT_EQ(m.h, 3);
	EXPECT_EQ(m.px, (std::vector<UINT8>{ 1, 1, 0,  0, 1, 0,  0, 0, 1 }));
	// overlapping pixels stay one (1, never 2)
	VehicleShadowMask const same = JoinShadowMasks(a, a, 0, 0);
	EXPECT_EQ(same.px, a.px);
	// an empty one gives the other, moved
	VehicleShadowMask const only_b = JoinShadowMasks(VehicleShadowMask{}, b, 3, 4);
	EXPECT_EQ(only_b.x, 3);
	EXPECT_EQ(only_b.y, 4);
	EXPECT_EQ(JoinShadowMasks(a, VehicleShadowMask{}, 3, 4).x, -2);
}

TEST(ExternalizedData, readEveryFile)
{
	// Not all files (e.g. translations) are covered by the previous test
	DefaultContentManagerUT* cm = DefaultContentManagerUT::createDefaultCMForTesting();

	ST::string dataPath = ST::format("{}/externalized", GetExtraDataDir());
	std::vector<ST::string> results = FileMan::findFilesInDir(dataPath, "json", true, true, false, true);
	for (ST::string f : results)
	{
		ST::string relativePath = f.substr(dataPath.size() + 1);
		auto json = cm->readJsonDataFile(relativePath);
		ASSERT_FALSE(json.get() == NULL);
	}

	delete cm;
}
#endif
