// -*-coding: utf-8-unix;-*-

#include "gtest/gtest.h"

#include "Animation_Control.h"
#include "Animation_Data.h"
#include "DefaultContentManager.h"
#include "DefaultContentManagerUT.h"
#include "ExplosiveModel.h"
#include "MagazineModel.h"
#include "AmmoTypeModel.h"
#include "CalibreModel.h"
#include "GameInstance.h"
#include "Isometric_Utils.h"
#include "Item_Types.h"
#include "ItemModel.h"
#include "Handle_Items.h"
#include "Items.h"
#include "Points.h"
#include "policy/GamePolicy.h"
#include "Soldier_Control.h"
#include "Soldier_Profile.h"
#include "SmokeEffects.h"
#include "TileDef.h"
#include "WorldDef.h"
#include "WeaponModels.h"
#include "Weapons.h"
#include "Exceptions.h"
#include "Explosion_Control.h"
#include "OppList.h"
#include "Physics.h"
#include "Vehicles.h"

#include <cmath>
#include <tuple>
#include <vector>


TEST(WeaponsTest, EffectiveArmour)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// Immaculate spectra vest
	auto obj = OBJECTTYPE{};
	obj.usItem =  SPECTRA_VEST_18;
	obj.bStatus[0] = 100;
	EXPECT_EQ(EffectiveArmour(&obj), 36);

	// Status should have influence on effective armour
	obj.bStatus[0] = 50;
	EXPECT_EQ(EffectiveArmour(&obj), 18);

	// With ceramic plates
	obj.usAttachItem[0] = CERAMIC_PLATES;
	obj.bAttachStatus[0] = 100;
	EXPECT_EQ(EffectiveArmour(&obj), 33);

	// Status of ceramic plates should have influence on effective armour
	obj.bAttachStatus[0] = 80;
	EXPECT_EQ(EffectiveArmour(&obj), 30);

	delete cm;
}

TEST(WeaponsTest, ExplosiveEffectiveArmour)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// Immaculate spectra vest
	auto obj = OBJECTTYPE{};
	obj.usItem = SPECTRA_VEST_18;
	obj.bStatus[0] = 100;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 36);

	// Status should have influence on effective armour
	obj.bStatus[0] = 50;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 18);

	// With ceramic plates
	obj.usAttachItem[0] = CERAMIC_PLATES;
	obj.bAttachStatus[0] = 100;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 33);

	// Status of ceramic plates should have influence on effective armour
	obj.bAttachStatus[0] = 80;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 30);

	// Immaculate flak jacket
	obj = OBJECTTYPE{};
	obj.usItem = FLAK_JACKET;
	obj.bStatus[0] = 100;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 30);

	// Status should have influence on effective armour
	obj.bStatus[0] = 50;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 15);

	// With ceramic plates
	obj.usAttachItem[0] = CERAMIC_PLATES;
	obj.bAttachStatus[0] = 100;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 30);

	// Status of ceramic plates should have influence on effective armour
	obj.bAttachStatus[0] = 80;
	EXPECT_EQ(ExplosiveEffectiveArmour(&obj), 27);

	delete cm;
}

TEST(WeaponsTest, ArmourPercent)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// Fully kitted out soldier without ceramic plates
	auto soldier = SOLDIERTYPE{};
	soldier.inv[0].usItem = SPECTRA_HELMET_18;
	soldier.inv[0].bStatus[0] = 100;
	soldier.inv[1].usItem = SPECTRA_VEST_18;
	soldier.inv[1].bStatus[0] = 100;
	soldier.inv[2].usItem = SPECTRA_LEGGINGS_18;
	soldier.inv[2].bStatus[0] = 100;
	EXPECT_EQ(ArmourPercent(&soldier), 85);

	// Fully kitted out soldier with ceramic plates
	soldier.inv[1].usAttachItem[0] = CERAMIC_PLATES;
	soldier.inv[1].bAttachStatus[0] = 100;
	EXPECT_EQ(ArmourPercent(&soldier), 105);

	soldier.inv[1].usItem = SPECTRA_VEST_Y;
	EXPECT_EQ(ArmourPercent(&soldier), 112);

	soldier.inv[1].usItem = FLAK_JACKET;
	EXPECT_EQ(ArmourPercent(&soldier), 71);

	soldier.inv[1].bStatus[0] = 80;
	soldier.inv[1].bAttachStatus[0] = 80;
	EXPECT_EQ(ArmourPercent(&soldier), 65);

	delete cm;
}

TEST(WeaponsTest, ArmourVersusExplosivesPercent)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// Fully kitted out soldier without ceramic plates
	auto soldier = SOLDIERTYPE{};
	soldier.inv[0].usItem = SPECTRA_HELMET_18;
	soldier.inv[0].bStatus[0] = 100;
	soldier.inv[1].usItem = SPECTRA_VEST_18;
	soldier.inv[1].bStatus[0] = 100;
	soldier.inv[2].usItem = SPECTRA_LEGGINGS_18;
	soldier.inv[2].bStatus[0] = 100;
	EXPECT_EQ(ArmourVersusExplosivesPercent(&soldier), 85);

	// Fully kitted out soldier with ceramic plates
	soldier.inv[1].usAttachItem[0] = CERAMIC_PLATES;
	soldier.inv[1].bAttachStatus[0] = 100;
	EXPECT_EQ(ArmourVersusExplosivesPercent(&soldier), 105);

	soldier.inv[1].usItem = SPECTRA_VEST_Y;
	EXPECT_EQ(ArmourVersusExplosivesPercent(&soldier), 105);

	soldier.inv[1].usItem = FLAK_JACKET;
	EXPECT_EQ(ArmourVersusExplosivesPercent(&soldier), 97);

	soldier.inv[1].bStatus[0] = 80;
	soldier.inv[1].bAttachStatus[0] = 80;
	EXPECT_EQ(ArmourVersusExplosivesPercent(&soldier), 85);

	delete cm;
}


TEST(WeaponsTest, FixedAPCosts)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto rpk = OBJECTTYPE{};
	rpk.usItem = cm->getWeaponByName("RPK74")->getItemIndex();
	EXPECT_EQ(BaseAPsToShootOrStab(rpk), 8);
	EXPECT_EQ(CalcAPsToBurst(rpk, WM_BURST_SHORT), 2);  // the whole burst costs 10, 14, 22
	EXPECT_EQ(CalcAPsToBurst(rpk, WM_BURST_LONG), 6);
	EXPECT_EQ(CalcAPsToBurst(rpk, WM_BURST_FULL), 14);
	EXPECT_EQ(CalcAPsToBurst(rpk, WM_NORMAL), 0);

	// Spring and Bolt: a fixed -1 AP for any status, a burst drops only once
	rpk.usAttachItem[0] = SPRING_AND_BOLT_UPGRADE;
	for (int const status : { 1, 100 })
	{
		rpk.bAttachStatus[0] = static_cast<INT8>(status);
		EXPECT_EQ(BaseAPsToShootOrStab(rpk), 7);
		EXPECT_EQ(BaseAPsToShootOrStab(rpk) + CalcAPsToBurst(rpk, WM_BURST_SHORT), 9);
	}

	// A weapon without a burst value: its cost + 4
	auto m24 = OBJECTTYPE{};
	m24.usItem = cm->getWeaponByName("M24")->getItemIndex();
	EXPECT_EQ(BaseAPsToShootOrStab(m24), 8);
	EXPECT_EQ(CalcAPsToBurst(m24, WM_BURST_SHORT), 4);

	// Ready time: a grenade launcher's own, and the underslung one's own, not
	// the gun's
	{
		auto s = SOLDIERTYPE{};
		s.inv[HANDPOS].usItem = GLAUNCHER;
		EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), 3);

		s.inv[HANDPOS].usItem = cm->getWeaponByName("AK74")->getItemIndex();
		s.inv[HANDPOS].usAttachItem[0] = UNDER_GLAUNCHER;
		EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), 2);
		s.bWeaponMode = WM_ATTACHED;
		EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), 2);
	}

	// A punch: brass knuckles and the crowbar their own cost, a bare fist 4 AP
	{
		auto o = OBJECTTYPE{};
		o.usItem = BRASS_KNUCKLES;
		EXPECT_EQ(BaseAPsToPunch(o), 2);
		o.usItem = CROWBAR;
		EXPECT_EQ(BaseAPsToPunch(o), 5);
		o.usItem = NOTHING;
		EXPECT_EQ(BaseAPsToPunch(o), 4);
	}

	auto cannon = OBJECTTYPE{};
	cannon.usItem = TANK_CANNON;
	EXPECT_EQ(BaseAPsToShootOrStab(cannon), 15);

	auto minimi = OBJECTTYPE{};
	minimi.usItem = MINIMI;
	EXPECT_EQ(BaseAPsToShootOrStab(minimi), 8);
	EXPECT_EQ(BaseAPsToShootOrStab(minimi) + CalcAPsToBurst(minimi, WM_BURST_SHORT), 10);

	delete cm;
}

TEST(WeaponsTest, DualBurstRulesAndCosts)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto gun = [&](char const* const name, UINT8 const rounds)
	{
		auto o = OBJECTTYPE{};
		o.usItem          = cm->getWeaponByName(name)->getItemIndex();
		o.bGunStatus      = 100;
		o.ubGunShotsLeft  = rounds;
		return o;
	};

	auto s = SOLDIERTYPE{};
	s.inv[HANDPOS]       = gun("GLOCK_18", 15);
	s.inv[SECONDHANDPOS] = gun("MP5K", 30);
	s.bWeaponMode        = WM_BURST_SHORT;

	// Not in burst mode: no dual burst, though the guns could (AI, D9)
	s.bDoBurst = 0;
	EXPECT_FALSE(IsValidDualBurst(s));
	EXPECT_TRUE(CanDualBurst(s));

	// Two one-handed burst guns in burst mode
	s.bDoBurst = 1;
	EXPECT_TRUE(IsValidDualBurst(s));
	EXPECT_FALSE(IsValidSecondHandShot(&s));
	EXPECT_TRUE(IsValidSecondHandShotForReloadingPurposes(&s));

	// Each gun its own length (D3)
	s.bWeaponMode = WM_BURST_LONG;
	EXPECT_EQ(CalcDualBurstLength(s).first,  6);
	EXPECT_EQ(CalcDualBurstLength(s).second, 6);
	s.bWeaponMode = WM_BURST_FULL;
	EXPECT_EQ(CalcDualBurstLength(s).first,  15);
	EXPECT_EQ(CalcDualBurstLength(s).second, 30);
	s.inv[SECONDHANDPOS].ubGunShotsLeft = 7;
	EXPECT_EQ(CalcDualBurstLength(s).second, 7);
	s.inv[SECONDHANDPOS].ubGunShotsLeft = 30;

	// AP (D5): the higher of the two burst costs (Glock 18 4, MP5K 5) on top of the
	// higher shot cost (Glock 18 2, MP5K 3)
	s.bWeaponMode = WM_BURST_SHORT;
	EXPECT_EQ(BaseAPsToShootOrStab(s.inv[HANDPOS]) + CalcAPsToBurst(s.inv[HANDPOS], WM_BURST_SHORT), 4);
	EXPECT_EQ(BaseAPsToShootOrStab(s.inv[SECONDHANDPOS]) + CalcAPsToBurst(s.inv[SECONDHANDPOS], WM_BURST_SHORT), 5);
	EXPECT_EQ(CalcAPsToDualBurst(s, WM_BURST_SHORT), 5 - 3);
	std::swap(s.inv[HANDPOS], s.inv[SECONDHANDPOS]);
	EXPECT_EQ(CalcAPsToDualBurst(s, WM_BURST_SHORT), 5 - 3);
	std::swap(s.inv[HANDPOS], s.inv[SECONDHANDPOS]);

	// First Aim of two guns: the higher one (Glock 18 1, MP5K 1, Uzi 2),
	// in a dual burst and in a dual shot
	EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), 1);
	s.inv[SECONDHANDPOS] = gun("UZI", 30);
	EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), 2);
	s.bDoBurst = 0;
	EXPECT_TRUE(IsValidSecondHandShot(&s));
	EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), 2);
	s.bDoBurst = 1;
	s.inv[SECONDHANDPOS] = gun("MP5K", 30);

	// A gun without that burst mode, a two-handed gun, an empty or broken gun
	s.inv[SECONDHANDPOS] = gun("GLOCK_17", 15);
	EXPECT_FALSE(IsValidDualBurst(s));
	EXPECT_TRUE(IsValidSecondHandShotForReloadingPurposes(&s));
	s.inv[SECONDHANDPOS] = gun("AK74", 30);
	EXPECT_FALSE(IsValidDualBurst(s));
	s.inv[SECONDHANDPOS] = gun("MP5K", 0);
	EXPECT_FALSE(IsValidDualBurst(s));
	s.inv[SECONDHANDPOS] = gun("MP5K", 30);
	s.inv[SECONDHANDPOS].bGunStatus = 0;
	EXPECT_FALSE(IsValidDualBurst(s));
	s.inv[SECONDHANDPOS] = gun("MP5K", 30);
	EXPECT_TRUE(IsValidDualBurst(s));

	// Bullets of the burst; a jammed gun's shots are taken out (D4)
	s.ubDualBurstLength[0] = 3;
	s.ubDualBurstLength[1] = 3;
	s.ubDualBurstShots[0]  = 1;
	s.ubDualBurstShots[1]  = 0;
	s.ubBurstLength        = 6;
	EXPECT_EQ(DualBurstBulletsLeft(s), 5);
	s.bBulletsLeft = 6; // one bullet still in flight
	DropDualBurstHand(s, SECONDHANDPOS);
	EXPECT_EQ(s.ubDualBurstLength[1], 0);
	EXPECT_EQ(s.ubBurstLength, 3);
	EXPECT_EQ(s.bBulletsLeft, 3);
	EXPECT_EQ(DualBurstBulletsLeft(s), 2);
	s.inv[HANDPOS].ubGunAmmoType = AMMO_BUCKSHOT;
	EXPECT_EQ(DualBurstBulletsLeft(s), 2 * NUM_BUCKSHOT_PELLETS);
	s.inv[HANDPOS].ubGunAmmoType = AMMO_FLECHETTE;
	EXPECT_EQ(DualBurstBulletsLeft(s), 2 * NUM_BUCKSHOT_PELLETS);

	delete cm;
}


// 12 gauge flechette: pellets like buckshot, through armour, bodies and
// structures like super AP
TEST(WeaponsTest, FlechetteAmmo)
{
	EXPECT_TRUE(IsPelletAmmo(AMMO_BUCKSHOT));
	EXPECT_TRUE(IsPelletAmmo(AMMO_FLECHETTE));
	EXPECT_FALSE(IsPelletAmmo(AMMO_REGULAR));
	EXPECT_FALSE(IsPelletAmmo(AMMO_SUPER_AP));

	for (UINT8 const loc : { AIM_SHOT_HEAD, AIM_SHOT_TORSO, AIM_SHOT_LEGS })
	{
		EXPECT_EQ(CalcBodyImpactReduction(AMMO_FLECHETTE, loc), CalcBodyImpactReduction(AMMO_SUPER_AP, loc));
		EXPECT_LT(CalcBodyImpactReduction(AMMO_FLECHETTE, loc), CalcBodyImpactReduction(AMMO_BUCKSHOT, loc));
	}
}

TEST(WeaponsTest, NewTargetAPCharge)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	GridNo const target = 100;
	auto s = SOLDIERTYPE{};
	s.inv[HANDPOS].usItem = MINIMI;
	s.sLastTarget = NOWHERE;

	// Weapon lowered: raising it is part of aiming at the target
	s.usAnimState = STANDING;
	EXPECT_TRUE(IsWeaponLoweredForAttack(s));
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));

	// Weapon raised, another target
	s.usAnimState = AIM_RIFLE_STAND;
	EXPECT_FALSE(IsWeaponLoweredForAttack(s));
	EXPECT_TRUE(ChargesAPsForNewTarget(s, target));

	// Weapon raised, the same target
	s.sLastTarget = target;
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));

	// The gun fires in an attack that began with the weapon lowered
	s.sLastTarget = NOWHERE;
	s.fRaisingWeaponForAttack = true;
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));

	// Raised with the Q key: the first target is free
	s.fRaisingWeaponForAttack = false;
	s.fRaisedWithoutTarget = true;
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));
	s.fRaisedWithoutTarget = false;

	// Nor do the grenade launchers, with the weapon raised
	s.fRaisingWeaponForAttack = false;
	s.inv[HANDPOS].usItem = GLAUNCHER;
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));
	s.inv[HANDPOS].usItem = MINIMI;
	s.inv[HANDPOS].usAttachItem[0] = UNDER_GLAUNCHER;
	s.bWeaponMode = WM_ATTACHED;
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));
	s.bWeaponMode = WM_NORMAL;
	EXPECT_TRUE(ChargesAPsForNewTarget(s, target));
	s.inv[HANDPOS].usAttachItem[0] = NOTHING;

	// A tank never pays for a new target, only for turning its turret
	s.fRaisingWeaponForAttack = false;
	s.ubBodyType = TANK_NE;
	EXPECT_FALSE(ChargesAPsForNewTarget(s, target));

	delete cm;
}


TEST(WeaponsTest, FixedThrowCost)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// every throwable item has its own entry
	EXPECT_EQ(cm->getItem(HAND_GRENADE)->getAPCostPerThrow(), 10);
	EXPECT_EQ(cm->getWeaponByName("ROCK")->getAPCostPerThrow(), 11);
	EXPECT_EQ(cm->getItem(MORTAR_SHELL)->getAPCostPerThrow(), 0);

	// the same cost whatever the thrower's dexterity and AP
	auto s = SOLDIERTYPE{};
	s.inv[HANDPOS].usItem = HAND_GRENADE;
	s.usAnimState = STANDING;
	s.sLastTarget = NOWHERE;
	for (INT8 const dexterity : { INT8{0}, INT8{50}, INT8{100} })
	{
		s.bDexterity = dexterity;
		EXPECT_EQ(MinAPsToThrow(s, NOWHERE, false), 10);
	}

	// no AP for a new target
	s.sLastTarget = 100;
	EXPECT_EQ(MinAPsToThrow(s, NOWHERE, false), 10);

	delete cm;
}


// docs/weapon-attachments-plan.md, stage 3: the original attachments, which give
// no effects in the data, behave exactly as the original formulas
TEST(WeaponsTest, OriginalAttachmentEffects)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;
	GamePolicy const& p = *cm->getGamePolicy();
	auto const statusMod = [](int x) { return x >= 85 ? 100 : x * 100 / 85; };
	auto const scaled = [&](int bonus, int status)
	{
		int const s = statusMod(status);
		return s > 50 ? bonus * (s - 50) / 50 : -bonus * (50 - s) / 50;
	};

	WeaponModel const* const glock = cm->getWeaponByName("GLOCK_17");
	WeaponModel const* const ak    = cm->getWeaponByName("AK74");
	for (int status = 1; status <= 100; ++status)
	{
		INT8 const st = static_cast<INT8>(status);

		auto gun = OBJECTTYPE{};
		gun.usItem = glock->getItemIndex();
		gun.usAttachItem[5] = SILENCER;            gun.bAttachStatus[5] = st;
		gun.usAttachItem[9] = GUN_BARREL_EXTENDER; gun.bAttachStatus[9] = st;
		gun.usAttachItem[0] = LASERSCOPE;          gun.bAttachStatus[0] = st;
		EXPECT_EQ(GunRange(gun), glock->usRange + p.range_bonus_barrel_extender * statusMod(status) / 100 - p.range_penalty_silencer) << status;
		int const v = glock->ubAttackVolume;
		EXPECT_EQ(GunAttackVolume(gun), 1 + ((100 - statusMod(status)) / (100 / (v - 1)))) << status;
		EXPECT_TRUE(HasLaserScope(gun));
		EXPECT_EQ(GunLaserScopeBonus(gun), scaled(p.aim_bonus_laserscope, status)) << status;

		auto rifle = OBJECTTYPE{};
		rifle.usItem = ak->getItemIndex();
		rifle.usAttachItem[19] = BIPOD;       rifle.bAttachStatus[19] = st;
		rifle.usAttachItem[3]  = SNIPERSCOPE; rifle.bAttachStatus[3]  = st;
		EXPECT_TRUE(HasBipod(rifle));
		EXPECT_TRUE(HasSniperScope(rifle));
		EXPECT_EQ(GunBipodDisplayBonus(rifle), scaled(20, status)) << status;
		EXPECT_EQ(GunSniperScopeDisplayBonus(rifle), scaled(20, status)) << status;
		EXPECT_EQ(GunRange(rifle), ak->usRange);
		EXPECT_EQ(GunAttackVolume(rifle), ak->ubAttackVolume);
		EXPECT_FALSE(HasLaserScope(rifle));
		EXPECT_EQ(GunShotsPerBurst(rifle, WM_BURST_SHORT), ak->ubShotsPerShortBurst);
	}

	delete cm;
}


// stage 3: effects given in the data replace the family default
TEST(WeaponsTest, AttachmentEffectsFromData)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;
	WeaponModel const* const ak = cm->getWeaponByName("AK74");

	// a "better silencer": half the noise, no range penalty, 1 shot more per burst, 2 AP less
	AttachmentEffects e;
	e.attackVolumePercent = 50;
	e.rangeBonus          = 0;
	e.burstShotsBonus     = 1;
	e.apPerShotChange     = -2;
	const_cast<ItemModel*>(cm->getItem(SILENCER))->setAttachmentEffects(e);

	auto rifle = OBJECTTYPE{};
	rifle.usItem = ak->getItemIndex();
	EXPECT_EQ(BaseAPsToShootOrStab(rifle), ak->ubAPCostPerSingleShot);
	rifle.usAttachItem[11] = SILENCER;
	rifle.bAttachStatus[11] = 100;

	EXPECT_EQ(GunRange(rifle), ak->usRange);
	EXPECT_EQ(GunAttackVolume(rifle), ak->ubAttackVolume / 2);
	EXPECT_EQ(GunShotsPerBurst(rifle, WM_BURST_SHORT), ak->ubShotsPerShortBurst + 1);
	EXPECT_EQ(BaseAPsToShootOrStab(rifle), ak->ubAPCostPerSingleShot - 2);

	// a worse condition lets more noise through
	rifle.bAttachStatus[11] = 40;
	EXPECT_GT(GunAttackVolume(rifle), ak->ubAttackVolume / 2);
	EXPECT_LE(GunAttackVolume(rifle), ak->ubAttackVolume);

	// the family default where the data gives nothing: the range penalty is back
	e.rangeBonus.reset();
	const_cast<ItemModel*>(cm->getItem(SILENCER))->setAttachmentEffects(e);
	EXPECT_EQ(GunRange(rifle), ak->usRange - cm->getGamePolicy()->range_penalty_silencer);

	// the original attachment found by its family
	EXPECT_EQ(FindAttachmentOfFamily(rifle, "SILENCER"), 11);
	EXPECT_EQ(FindAttachmentOfFamily(rifle, "BIPOD"), ITEM_NOT_FOUND);

	delete cm;
}

TEST(WeaponsTest, ReloadAPByWeaponType)
{
	// docs/weapon-reload-ap-plan.md: game.json weapon_reload_ap by type, HEAVY_WEAPON for
	// heavy weapons and launchers, a weapon's own ubAPCostPerReload wins
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	std::vector<const ItemModel*> items;
	for (const ItemModel* const item : cm->getItems()) items.push_back(item);

	auto reload = [&](char const* const name) { return WeaponReloadAPs(cm->getWeaponByName(name)->getItemIndex()); };
	EXPECT_EQ(reload("GLOCK_17"), 2);  // PISTOL
	EXPECT_EQ(reload("DART_GUN"), 2);  // PISTOL too
	EXPECT_EQ(reload("GLOCK_18"), 3);  // M_PISTOL
	EXPECT_EQ(reload("MP5K"), 5);      // SMG
	EXPECT_EQ(reload("M870"), 10);     // SHOTGUN
	EXPECT_EQ(reload("AK74"), 8);      // ASRIFLE
	EXPECT_EQ(reload("DRAGUNOV"), 12); // SN_RIFLE
	EXPECT_EQ(reload("MINIMI"), 15);   // LMG
	for (char const* const heavy : { "ROCKET_RIFLE", "AUTO_ROCKET_RIFLE", "GLAUNCHER", "MORTAR", "UNDER_GLAUNCHER", "FLAMETHROWER" })
	{
		EXPECT_EQ(cm->getWeaponByName(heavy)->reloadType(), "HEAVY_WEAPON") << heavy;
	}
	// the class's 15, or the weapon's own ubAPCostPerReload (10 for these)
	EXPECT_EQ(reload("FLAMETHROWER"), 15);
	for (char const* const own : { "ROCKET_RIFLE", "AUTO_ROCKET_RIFLE", "GLAUNCHER", "MORTAR", "UNDER_GLAUNCHER" })
	{
		EXPECT_EQ(reload(own), 10) << own;
	}
	for (const ItemModel* const item : items)
	{
		WeaponModel const* const w = item->asWeapon();
		if (w == nullptr || !w->reloads() || w->isHeavyWeapon() || w->internalType != "RIFLE") continue;
		EXPECT_EQ(WeaponReloadAPs(w->getItemIndex()), 10) << w->getInternalName().c_str();
	}

	// the reload: the weapon's cost, double with a magazine of another size
	auto obj = [&](UINT16 const item) { auto o = OBJECTTYPE{}; o.usItem = item; return o; };
	OBJECTTYPE glock  = obj(cm->getWeaponByName("GLOCK_17")->getItemIndex());
	OBJECTTYPE clip15 = obj(cm->getItemByName("CLIP9_15")->getItemIndex());
	OBJECTTYPE clip30 = obj(cm->getItemByName("CLIP9_30")->getItemIndex());
	EXPECT_EQ(GetAPsToReloadGunWithAmmo(&glock, &clip15), 2);
	EXPECT_EQ(GetAPsToReloadGunWithAmmo(&glock, &clip30), 4);

	// a weapon's own value
	WeaponModel* const ak = const_cast<WeaponModel*>(cm->getWeaponByName("AK74"));
	ak->apCostPerReload = 4;
	EXPECT_EQ(reload("AK74"), 4);

	// the load check (R4): a type without an entry stops the load, unless the weapon has
	// its own value
	std::map<ST::string, uint8_t> table = cm->getGamePolicy()->weapon_reload_ap;
	EXPECT_NO_THROW(CheckWeaponReloadAPs(items, table));
	table.erase("ASRIFLE");
	EXPECT_THROW(CheckWeaponReloadAPs(items, table), DataError);
	for (const ItemModel* const item : items)
	{
		WeaponModel const* const w = item->asWeapon();
		if (w && w->internalType == "ASRIFLE") const_cast<WeaponModel*>(w)->apCostPerReload = 8;
	}
	EXPECT_NO_THROW(CheckWeaponReloadAPs(items, table));

	delete cm;
}


// docs/burst-modes.md, burst-only guns: "singleShot": false
TEST(WeaponsTest, BurstOnlyGuns)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// every light machine gun fires bursts only
	for (char const* const name : { "MINIMI", "RPK74", "HK21E", "RPK", "PKM", "MG36RAS", "M60E4", "M134" })
	{
		WeaponModel const* const w = cm->getWeaponByName(name);
		ASSERT_NE(w, nullptr) << name;
		EXPECT_FALSE(w->hasSingleShot()) << name;
		EXPECT_TRUE(w->canBurst()) << name;
	}
	EXPECT_TRUE(cm->getWeaponByName("AK74")->hasSingleShot());

	auto o = OBJECTTYPE{};
	o.usItem = MINIMI;
	EXPECT_FALSE(GunHasSingleShot(o));
	o.usItem = COMBAT_KNIFE; // not a gun
	EXPECT_TRUE(GunHasSingleShot(o));

	// in hand: no single shot mode, the first burst mode instead
	auto s = SOLDIERTYPE{};
	s.bTeam = OUR_TEAM;
	s.usAnimState = STANDING;
	s.inv[HANDPOS].usItem = MINIMI;
	EXPECT_EQ(DefaultWeaponMode(s), WM_BURST_SHORT);
	s.bWeaponMode = WM_NORMAL;
	s.bDoBurst = FALSE;
	EnsureConsistentWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_BURST_SHORT);
	EXPECT_TRUE(s.bDoBurst);

	// the B key: Short, Long, Full and round again, never Single
	ChangeWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_BURST_LONG);
	ChangeWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_BURST_FULL);
	ChangeWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_BURST_SHORT);
	EXPECT_TRUE(s.bDoBurst);

	// a gun with a single shot keeps it
	s.inv[HANDPOS].usItem = cm->getWeaponByName("AK74")->getItemIndex();
	EXPECT_EQ(DefaultWeaponMode(s), WM_NORMAL);
	s.bWeaponMode = WM_BURST_FULL;
	ChangeWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_NORMAL);
	EXPECT_FALSE(s.bDoBurst);

	// the JSON field is written only when false
	JsonObject const m134 = cm->getWeaponByName("M134")->serialize().toObject();
	EXPECT_TRUE(m134.has("singleShot"));
	EXPECT_FALSE(m134.getOptionalBool("singleShot", true));
	EXPECT_FALSE(cm->getWeaponByName("AK74")->serialize().toObject().has("singleShot"));

	delete cm;
}


// docs/burst-modes.md: a burst has at most MAX_BURST_SHOTS (250) shots
TEST(WeaponsTest, BurstLimit)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	WeaponModel* const m134 = const_cast<WeaponModel*>(cm->getWeaponByName("M134"));
	auto o = OBJECTTYPE{};
	o.usItem = m134->getItemIndex();

	m134->ubShotsPerFullBurst = 250;
	EXPECT_EQ(GunShotsPerBurst(o, WM_BURST_FULL), 250);
	m134->ubShotsPerFullBurst = 255;
	EXPECT_EQ(GunShotsPerBurst(o, WM_BURST_FULL), MAX_BURST_SHOTS);

	// the counters of a 250-shot burst
	auto s = SOLDIERTYPE{};
	s.bDoBurst = MAX_BURST_SHOTS;
	s.bBulletsLeft = MAX_BURST_SHOTS * NUM_BUCKSHOT_PELLETS;
	EXPECT_EQ(s.bDoBurst, 250);
	EXPECT_EQ(s.bBulletsLeft, 250 * NUM_BUCKSHOT_PELLETS);
	EXPECT_EQ(std::size(s.sSpreadLocations), size_t{MAX_BURST_SHOTS});

	delete cm;
}


// docs/throwing-items-plan.md: the bloody pairs of the throwing items
TEST(WeaponsTest, ThrowingItemPairs)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto w = [&](char const* const name) { return cm->getWeaponByName(name); };
	auto idx = [&](char const* const name) { return w(name)->getItemIndex(); };

	// the pairs of the data, both ways (R1)
	for (auto const& [clean, bloody] : { std::pair("THROWING_KNIFE", "BLOODY_THROWING_KNIFE"),
		std::pair("COMBAT_THROWING_KNIFE", "BLOODY_COMBAT_THROWING_KNIFE"),
		std::pair("THROWING_AXE", "BLOODY_THROWING_AXE") })
	{
		EXPECT_EQ(w(clean)->bloodyItem, w(bloody)) << clean;
		EXPECT_EQ(w(bloody)->cleanItem, w(clean)) << bloody;
		EXPECT_EQ(w(clean)->cleanItem, nullptr) << clean;
		EXPECT_EQ(w(bloody)->bloodyItem, nullptr) << bloody;
		// a hit leaves the bloody item, a miss the clean one (R2)
		EXPECT_EQ(w(clean)->itemAfterHit(), w(bloody)) << clean;
		EXPECT_EQ(w(bloody)->itemAfterHit(), w(bloody)) << bloody;
		EXPECT_EQ(w(clean)->itemAfterMiss(), w(clean)) << clean;
		EXPECT_EQ(w(bloody)->itemAfterMiss(), w(clean)) << bloody;
		// the next item in hand: the pair, bloody first, never another kind (R3)
		std::vector<UINT16> const next{ idx(bloody), idx(clean) };
		EXPECT_EQ(ThrowingItemsToTakeInHand(idx(clean)), next) << clean;
		EXPECT_EQ(ThrowingItemsToTakeInHand(idx(bloody)), next) << bloody;
		// enemies start with clean items only (R5)
		EXPECT_FALSE(w(bloody)->hasEnemyUseUnlock()) << bloody;
	}

	// the field is written back to JSON on the clean item only
	EXPECT_EQ(w("THROWING_AXE")->serialize().toObject().GetString("bloodyItem"), "BLOODY_THROWING_AXE");
	EXPECT_FALSE(w("BLOODY_THROWING_AXE")->serialize().toObject().has("bloodyItem"));

	// the range: the thrown item's own weight (R4), an axe flies less far
	auto s = SOLDIERTYPE{};
	s.bStrength = 100;
	s.bBreath = 100;
	s.bLife = 100;
	s.bLifeMax = 100;
	EXPECT_GT(CalcMaxTossRange(&s, idx("THROWING_KNIFE"), TRUE), CalcMaxTossRange(&s, idx("THROWING_AXE"), TRUE));

	std::vector<const ItemModel*> items;
	for (const ItemModel* const item : cm->getItems()) items.push_back(item);
	EXPECT_NO_THROW(ResolveBloodyItems(items));

	// an item without a pair lands as itself and is taken again (R6)
	WeaponModel* const axe = const_cast<WeaponModel*>(w("THROWING_AXE"));
	axe->bloodyItemName = "";
	ResolveBloodyItems(items);
	EXPECT_EQ(axe->itemAfterHit(), axe);
	EXPECT_EQ(axe->itemAfterMiss(), axe);
	EXPECT_EQ(w("BLOODY_THROWING_AXE")->itemAfterMiss(), w("BLOODY_THROWING_AXE"));
	EXPECT_EQ(ThrowingItemsToTakeInHand(idx("THROWING_AXE")), std::vector<UINT16>{ idx("THROWING_AXE") });

	// the refusals: unknown, itself, not a throwing item, named twice, a chain
	for (char const* const bad : { "NO_SUCH_ITEM", "THROWING_AXE", "COMBAT_KNIFE", "BLOODY_THROWING_KNIFE", "THROWING_KNIFE" })
	{
		axe->bloodyItemName = bad;
		EXPECT_THROW(ResolveBloodyItems(items), DataError) << bad;
	}
	axe->bloodyItemName = "BLOODY_THROWING_AXE";
	EXPECT_NO_THROW(ResolveBloodyItems(items));

	delete cm;
}

TEST(WeaponsTest, UnderbarrelLaunchers)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };

	// the family UNDER_GLAUNCHER makes a launcher an underbarrel one
	// (docs/explosives-plan.md, stage 1)
	for (char const* const ugl : { "UNDER_GLAUNCHER", "GP30_OBUVKA", "FN_EGLM" })
	{
		EXPECT_TRUE(IsUnderbarrelLauncher(idx(ugl))) << ugl;
		EXPECT_TRUE(ValidLaunchable(idx("GL_HE_GRENADE"), idx(ugl))) << ugl;
	}
	for (char const* const other : { "GLAUNCHER", "AK74", "GL_HE_GRENADE" })
	{
		EXPECT_FALSE(IsUnderbarrelLauncher(idx(other))) << other;
	}
	EXPECT_FALSE(IsUnderbarrelLauncher(NOTHING));

	// the attached launcher is found in any slot, and its own ready time counts
	auto s = SOLDIERTYPE{};
	OBJECTTYPE& o = s.inv[HANDPOS];
	o.usItem = idx("AK74");
	EXPECT_EQ(UnderbarrelLauncherOf(o), NOTHING);
	EXPECT_EQ(FindUnderbarrelLauncher(&o), ITEM_NOT_FOUND);
	o.usAttachItem[2] = idx("GP30_OBUVKA");
	o.bAttachStatus[2] = 100;
	EXPECT_EQ(UnderbarrelLauncherOf(o), idx("GP30_OBUVKA"));
	EXPECT_EQ(FindUnderbarrelLauncher(&o), 2);
	s.bWeaponMode = WM_ATTACHED;
	EXPECT_EQ(GetAPsToReadyWeapon(&s, s.usAnimState), cm->getWeaponByName("GP30_OBUVKA")->ubReadyTime);

	// one underbarrel launcher per gun: the attached one blocks the others
	for (char const* const ugl : { "UNDER_GLAUNCHER", "GP30_OBUVKA", "FN_EGLM" })
	{
		bool sameFamily = false;
		EXPECT_EQ(FindConflictingAttachment(o, idx(ugl), &sameFamily), idx("GP30_OBUVKA")) << ugl;
		EXPECT_TRUE(sameFamily) << ugl;
	}

	// every assault rifle takes all three, other weapon types only by their
	// own flag or allow list
	for (ItemModel const* const item : cm->getItems())
	{
		WeaponModel const* const weapon = item->asWeapon();
		if (!weapon || weapon->internalType != "ASRIFLE") continue;
		for (char const* const ugl : { "UNDER_GLAUNCHER", "GP30_OBUVKA", "FN_EGLM" })
		{
			if (weapon->attachmentsDeny.count("UNDER_GLAUNCHER") != 0) continue;
			EXPECT_TRUE(weapon->canBeAttached(cm->getGamePolicy(), cm->getItemByName(ugl)))
				<< weapon->getInternalName().c_str() << " / " << ugl;
		}
	}
	EXPECT_FALSE(cm->getWeaponByName("GLOCK_17")->canBeAttached(cm->getGamePolicy(), cm->getItemByName("GP30_OBUVKA")));

	delete cm;
}

TEST(WeaponsTest, LaunchersByCalibre)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };

	// the kind of a launcher comes from its calibre (docs/explosives-plan.md E2)
	for (char const* const gl : { "GLAUNCHER", "MILKOR_MGL140", "HAWK_MM1" })
	{
		EXPECT_TRUE(IsGrenadeLauncher(idx(gl))) << gl;
		EXPECT_FALSE(IsMortar(idx(gl))) << gl;
	}
	for (char const* const mortar : { "MORTAR", "MORTAR_M224" })
	{
		EXPECT_TRUE(IsMortar(idx(mortar))) << mortar;
		EXPECT_FALSE(IsGrenadeLauncher(idx(mortar))) << mortar;
	}
	for (char const* const other : { "UNDER_GLAUNCHER", "GP30_OBUVKA", "AK74", "ROCKET_LAUNCHER", "GL_HE_GRENADE", "MORTAR_SHELL" })
	{
		EXPECT_FALSE(IsGrenadeLauncher(idx(other))) << other;
		EXPECT_FALSE(IsMortar(idx(other))) << other;
	}
	EXPECT_FALSE(IsGrenadeLauncher(NOTHING));
	EXPECT_FALSE(IsMortar(NOTHING));

	// the range of a launched grenade or shell is the launcher's own, the one in
	// the soldier's hand or under its barrel
	auto range = [&](char const* const launcher) { return INT32(cm->getWeaponByName(launcher)->usRange / CELL_X_SIZE); };
	auto s = SOLDIERTYPE{};
	s.bStrength = 100;
	s.bBreath = 100;
	s.bLife = 100;
	s.bLifeMax = 100;
	for (char const* const launcher : { "GLAUNCHER", "MILKOR_MGL140", "HAWK_MM1" })
	{
		s.inv[HANDPOS] = OBJECTTYPE{};
		s.inv[HANDPOS].usItem = idx(launcher);
		EXPECT_EQ(CalcMaxTossRange(&s, idx("GL_HE_GRENADE"), TRUE), range(launcher)) << launcher;
	}
	for (char const* const launcher : { "MORTAR", "MORTAR_M224" })
	{
		s.inv[HANDPOS] = OBJECTTYPE{};
		s.inv[HANDPOS].usItem = idx(launcher);
		EXPECT_EQ(CalcMaxTossRange(&s, idx("MORTAR_SHELL"), TRUE), range(launcher)) << launcher;
	}
	s.inv[HANDPOS] = OBJECTTYPE{};
	s.inv[HANDPOS].usItem = idx("AK74");
	s.inv[HANDPOS].usAttachItem[1] = idx("FN_EGLM");
	s.bWeaponMode = WM_ATTACHED;
	EXPECT_EQ(CalcMaxTossRange(&s, idx("GL_HE_GRENADE"), TRUE), range("FN_EGLM"));

	delete cm;
}

TEST(WeaponsTest, LauncherDrums)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };

	// the drum sizes of the data (docs/explosives-plan.md E3), one grenade elsewhere
	EXPECT_EQ(LauncherDrumSize(idx("MILKOR_MGL140")), 6);
	EXPECT_EQ(LauncherDrumSize(idx("HAWK_MM1")), 12);
	EXPECT_EQ(LauncherDrumSize(idx("GLAUNCHER")), 1);
	EXPECT_EQ(LauncherDrumSize(idx("MORTAR")), 1);
	EXPECT_EQ(LauncherDrumSize(idx("AK74")), 0);
	// a rocket launcher only when it holds more than one (docs/ah-64d-apache-pipeline-plan.md, G6)
	EXPECT_EQ(LauncherDrumSize(idx("HELLFIRE_LAUNCHER")), 8);
	EXPECT_EQ(LauncherDrumSize(idx("ATAKA_LAUNCHER")), 8);
	EXPECT_EQ(LauncherDrumSize(idx("KH29T_RACK")), 2);
	EXPECT_EQ(LauncherDrumSize(idx("KAB1500L_RACK")), 2);
	EXPECT_EQ(LauncherDrumSize(idx("RPG7")), 0);
	EXPECT_EQ(LauncherDrumSize(idx("CARLGUSTAF_M3")), 0);
	EXPECT_EQ(LauncherDrumSize(idx("JAVELIN")), 0);
	EXPECT_EQ(cm->getWeaponByName("HAWK_MM1")->serialize().toObject().GetInt("ubMagSize"), 12);
	EXPECT_FALSE(cm->getWeaponByName("GLAUNCHER")->serialize().toObject().has("ubMagSize"));

	// loading: one grenade per slot, each with its own status, as many as fit
	// (docs/launcher-drum-slots-plan.md; out of combat, no AP)
	OBJECTTYPE mgl;
	CreateItem(idx("MILKOR_MGL140"), 100, &mgl);
	EXPECT_EQ(LaunchablesInLauncher(mgl), 0);
	OBJECTTYPE he;
	CreateItems(idx("GL_HE_GRENADE"), 100, 4, &he);
	he.bStatus[0] = 90;
	he.bStatus[1] = 80;
	EXPECT_TRUE(AttachObject(nullptr, &mgl, &he));
	EXPECT_EQ(LaunchablesInLauncher(mgl), 4);
	EXPECT_EQ(he.usItem, NOTHING); // all four went in
	for (INT8 i = 0; i < 4; ++i) EXPECT_EQ(mgl.usAttachItem[i], idx("GL_HE_GRENADE")) << int(i);
	EXPECT_EQ(mgl.bAttachStatus[0], 90);
	EXPECT_EQ(mgl.bAttachStatus[1], 80);
	EXPECT_EQ(mgl.bAttachStatus[2], 100);

	// another kind beside them (D1), as many as fit
	OBJECTTYPE smoke;
	CreateItems(idx("GL_SMOKE_GRENADE"), 100, 5, &smoke);
	EXPECT_TRUE(AttachObject(nullptr, &mgl, &smoke));
	EXPECT_EQ(LaunchablesInLauncher(mgl), 6);
	EXPECT_EQ(smoke.ubNumberOfObjects, 3); // two more fitted
	EXPECT_EQ(mgl.usAttachItem[4], idx("GL_SMOKE_GRENADE"));
	EXPECT_EQ(mgl.usAttachItem[5], idx("GL_SMOKE_GRENADE"));
	EXPECT_FALSE(AttachObject(nullptr, &mgl, &smoke)); // full
	EXPECT_EQ(mgl.ubGunShotsLeft, 6);

	// firing takes the grenade of the first slot (D2) and frees it; the last one empties the drum
	auto s = SOLDIERTYPE{};
	s.inv[HANDPOS] = mgl;
	s.usAttackingWeapon = mgl.usItem;
	OBJECTTYPE& drum = s.inv[HANDPOS];
	EXPECT_TRUE(EnoughAmmo(&s, FALSE, HANDPOS));
	DeductAmmo(&s, HANDPOS);
	EXPECT_EQ(LaunchablesInLauncher(drum), 5);
	EXPECT_EQ(drum.usAttachItem[0], NOTHING);
	EXPECT_EQ(FindLaunchableAttachment(&drum, drum.usItem), 1);
	for (int i = 0; i < 3; ++i) DeductAmmo(&s, HANDPOS);
	EXPECT_EQ(drum.usAttachItem[FindLaunchableAttachment(&drum, drum.usItem)], idx("GL_SMOKE_GRENADE"));
	for (int i = 0; i < 2; ++i) DeductAmmo(&s, HANDPOS);
	EXPECT_EQ(LaunchablesInLauncher(drum), 0);
	EXPECT_FALSE(EnoughAmmo(&s, FALSE, HANDPOS));

	// a dropped grenade goes into the requested free slot, the rest into the first free ones
	CreateItems(idx("GL_HE_GRENADE"), 100, 2, &he);
	EXPECT_TRUE(AttachObject(nullptr, &drum, &he, 0, 7));
	EXPECT_EQ(drum.usAttachItem[7], idx("GL_HE_GRENADE"));
	EXPECT_EQ(drum.usAttachItem[0], idx("GL_HE_GRENADE"));

	// taking off: one grenade per click (D3)
	OBJECTTYPE out;
	EXPECT_TRUE(RemoveAttachment(&drum, 7, &out));
	EXPECT_EQ(out.usItem, idx("GL_HE_GRENADE"));
	EXPECT_EQ(out.ubNumberOfObjects, 1);
	EXPECT_EQ(LaunchablesInLauncher(drum), 1);
	EXPECT_EQ(drum.ubGunShotsLeft, 1);

	// the drum takes only the free slots (D6): a HAWK with 9 other attachments takes 11
	OBJECTTYPE hawk;
	CreateItem(idx("HAWK_MM1"), 100, &hawk);
	for (INT8 i = 0; i < 9; ++i) hawk.usAttachItem[i] = idx("DUCKBILL");
	CreateItems(idx("GL_HE_GRENADE"), 100, 12, &he);
	EXPECT_TRUE(AttachObject(nullptr, &hawk, &he));
	EXPECT_EQ(LaunchablesInLauncher(hawk), 11);
	EXPECT_EQ(he.ubNumberOfObjects, 1);
	EXPECT_FALSE(AttachObject(nullptr, &hawk, &he)); // no free slot

	// a one-grenade launcher keeps its old rule
	OBJECTTYPE gl;
	CreateItem(idx("GLAUNCHER"), 100, &gl);
	CreateItems(idx("GL_HE_GRENADE"), 100, 3, &he);
	EXPECT_TRUE(AttachObject(nullptr, &gl, &he));
	EXPECT_EQ(LaunchablesInLauncher(gl), 1);
	EXPECT_EQ(he.ubNumberOfObjects, 2);

	delete cm;
}

TEST(WeaponsTest, RocketLaunchers)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };

	// rocket launchers by weapon type (docs/explosives-plan.md E4, E5)
	for (char const* const law : { "ROCKET_LAUNCHER", "RPG7", "CARLGUSTAF_M3", "JAVELIN" })
	{
		EXPECT_TRUE(IsRocketLauncher(idx(law))) << law;
		EXPECT_TRUE(EXPLOSIVE_GUN(idx(law))) << law;
	}
	for (char const* const other : { "GLAUNCHER", "AK74", "TANK_CANNON", "DISCARDED_LAW", "RPG7_WARHEAD" })
	{
		EXPECT_FALSE(IsRocketLauncher(idx(other))) << other;
	}
	EXPECT_FALSE(IsRocketLauncher(NOTHING));
	EXPECT_TRUE(IsReloadableRocketLauncher(idx("RPG7")));
	EXPECT_TRUE(IsReloadableRocketLauncher(idx("CARLGUSTAF_M3")));
	EXPECT_FALSE(IsReloadableRocketLauncher(idx("ROCKET_LAUNCHER")));
	EXPECT_FALSE(IsReloadableRocketLauncher(idx("JAVELIN")));

	// the helicopter's eight missiles (docs/ah-64d-apache-pipeline-plan.md, G6): each its own
	// item on the launcher, one goes with each shot and the launcher stays
	EXPECT_TRUE(HasTankPanel(AH64_HELI)); // two weapons: the tank's panel
	EXPECT_TRUE(HasTankPanel(MI24_HELI));
	EXPECT_TRUE(HasTankPanel(MH47_HELI)); // by its own picture
	EXPECT_TRUE(HasTankPanel(MI26_HELI));
	EXPECT_TRUE(HasTankPanel(SU24_PLANE));
	EXPECT_TRUE(HasTankPanel(TANK_CAR));
	EXPECT_FALSE(HasTankPanel(HUMMER));
	EXPECT_FALSE(HasTankPanel(HELICOPTER));
	{
		auto s = SOLDIERTYPE{};
		OBJECTTYPE& o = s.inv[HANDPOS];
		CreateItem(idx("HELLFIRE_LAUNCHER"), 100, &o);
		EXPECT_TRUE(IsReloadableRocketLauncher(o.usItem));
		EXPECT_FALSE(EnoughAmmo(&s, FALSE, HANDPOS));
		EXPECT_TRUE(ValidLaunchable(idx("AGM114_HELLFIRE"), o.usItem));
		EXPECT_FALSE(ValidLaunchable(idx("RPG7_WARHEAD"), o.usItem));
		// (each helicopter its own)
		EXPECT_FALSE(ValidLaunchable(idx("ATAKA_9M120"), o.usItem));
		EXPECT_TRUE(ValidLaunchable(idx("ATAKA_9M120"), idx("ATAKA_LAUNCHER")));
		EXPECT_FALSE(ValidLaunchable(idx("AGM114_HELLFIRE"), idx("ATAKA_LAUNCHER")));
		EXPECT_TRUE(ValidLaunchable(idx("KH29T"), idx("KH29T_RACK")));
		EXPECT_TRUE(ValidLaunchable(idx("KAB1500L"), idx("KAB1500L_RACK")));
		EXPECT_FALSE(ValidLaunchable(idx("KH29T"), idx("KAB1500L_RACK")));
		for (INT8 i = 0; i != 8; ++i)
		{
			OBJECTTYPE missile;
			CreateItem(idx("AGM114_HELLFIRE"), INT8(100 - i), &missile);
			EXPECT_TRUE(AttachObject(nullptr, &o, &missile)) << int(i);
			EXPECT_EQ(LaunchablesInLauncher(o), i + 1);
		}
		OBJECTTYPE ninth;
		CreateItem(idx("AGM114_HELLFIRE"), 100, &ninth);
		EXPECT_FALSE(AttachObject(nullptr, &o, &ninth));
		EXPECT_EQ(ninth.usItem, idx("AGM114_HELLFIRE"));
		EXPECT_EQ(RocketExplosive(o), idx("AGM114_HELLFIRE"));
		for (int left = 8; left != 0; --left)
		{
			EXPECT_TRUE(EnoughAmmo(&s, FALSE, HANDPOS)) << left;
			EXPECT_TRUE(RocketLauncherLoaded(o)) << left;
			DischargeRocketLauncher(o);
			EXPECT_EQ(o.usItem, idx("HELLFIRE_LAUNCHER"));
			EXPECT_EQ(LaunchablesInLauncher(o), left - 1);
		}
		EXPECT_FALSE(RocketLauncherLoaded(o));
		EXPECT_FALSE(EnoughAmmo(&s, FALSE, HANDPOS));
	}

	// single use: one rocket of its own explosive, then the discarded item
	for (auto const& [law, rocket, discarded] : {
		std::tuple("ROCKET_LAUNCHER", "ROCKET_LAUNCHER_EXP", "DISCARDED_LAW"),
		std::tuple("JAVELIN", "JAVELIN_EXP", "DISCARDED_JAVELIN") })
	{
		OBJECTTYPE o;
		CreateItem(idx(law), 90, &o);
		EXPECT_TRUE(RocketLauncherLoaded(o)) << law;
		EXPECT_EQ(RocketExplosive(o), idx(rocket)) << law;
		EXPECT_EQ(DefaultRocketExplosive(idx(law)), idx(rocket)) << law;
		DischargeRocketLauncher(o);
		EXPECT_EQ(o.usItem, idx(discarded)) << law;
		EXPECT_EQ(o.bStatus[0], 90) << law;
	}

	// reloadable: the warhead of its own calibre, the launcher stays
	for (auto const& [law, warhead, other] : {
		std::tuple("RPG7", "RPG7_WARHEAD", "CARLGUSTAF_M3_WARHEAD"),
		std::tuple("CARLGUSTAF_M3", "CARLGUSTAF_M3_WARHEAD", "RPG7_WARHEAD") })
	{
		auto s = SOLDIERTYPE{};
		OBJECTTYPE& o = s.inv[HANDPOS];
		CreateItem(idx(law), 100, &o);
		EXPECT_FALSE(RocketLauncherLoaded(o)) << law;
		EXPECT_EQ(RocketExplosive(o), NOTHING) << law;
		EXPECT_EQ(RocketDamage(o), 0) << law; // the weapon box shows no damage
		EXPECT_FALSE(EnoughAmmo(&s, FALSE, HANDPOS)) << law;
		EXPECT_TRUE(ValidLaunchable(idx(warhead), idx(law))) << law;
		EXPECT_FALSE(ValidLaunchable(idx(other), idx(law))) << law;

		OBJECTTYPE warheads;
		CreateItems(idx(warhead), 100, 2, &warheads);
		EXPECT_TRUE(AttachObject(nullptr, &o, &warheads)) << law;
		EXPECT_EQ(warheads.ubNumberOfObjects, 1) << law; // one at a time
		EXPECT_TRUE(RocketLauncherLoaded(o)) << law;
		EXPECT_EQ(RocketExplosive(o), idx(warhead)) << law;
		EXPECT_EQ(RocketDamage(o), cm->getItem(idx(warhead))->asExplosive()->getBlastEffect()->damage) << law;
		EXPECT_TRUE(EnoughAmmo(&s, FALSE, HANDPOS)) << law;

		DischargeRocketLauncher(o);
		EXPECT_EQ(o.usItem, idx(law)) << law;
		EXPECT_FALSE(RocketLauncherLoaded(o)) << law;
	}

	// the weapon box's damage of a single-use launcher: its impactExplosive's blast (from the data)
	for (char const* const law : { "ROCKET_LAUNCHER", "JAVELIN" })
	{
		OBJECTTYPE o;
		CreateItem(idx(law), 100, &o);
		EXPECT_EQ(RocketDamage(o), cm->getWeaponByName(law)->impactExplosive->asExplosive()->getBlastEffect()->damage) << law;
	}
	{
		OBJECTTYPE o;
		CreateItem(idx("GLOCK_17"), 100, &o);
		EXPECT_EQ(RocketDamage(o), 0); // no rocket launcher
	}

	// the fields are written back to JSON
	EXPECT_EQ(cm->getWeaponByName("RPG7")->serialize().toObject().GetString("calibre"), "RPG7_WARHEAD");
	EXPECT_EQ(cm->getWeaponByName("JAVELIN")->serialize().toObject().GetString("impactExplosive"), "JAVELIN_EXP");
	EXPECT_EQ(cm->getWeaponByName("JAVELIN")->serialize().toObject().GetString("discardedItem"), "DISCARDED_JAVELIN");

	// the refusals: unknown items, not an explosive, a reloadable one with them
	std::vector<const ItemModel*> items;
	for (const ItemModel* const item : cm->getItems()) items.push_back(item);
	EXPECT_NO_THROW(ResolveRocketItems(items));
	WeaponModel* const javelin = const_cast<WeaponModel*>(cm->getWeaponByName("JAVELIN"));
	WeaponModel* const rpg     = const_cast<WeaponModel*>(cm->getWeaponByName("RPG7"));
	javelin->discardedItemName = "NO_SUCH_ITEM";
	EXPECT_THROW(ResolveRocketItems(items), DataError);
	javelin->discardedItemName = "DISCARDED_JAVELIN";
	javelin->impactExplosiveName = "FIRSTAIDKIT";
	EXPECT_THROW(ResolveRocketItems(items), DataError);
	javelin->impactExplosiveName = "JAVELIN_EXP";
	rpg->impactExplosiveName = "C1";
	EXPECT_THROW(ResolveRocketItems(items), DataError);
	rpg->impactExplosiveName = "";
	EXPECT_NO_THROW(ResolveRocketItems(items));

	delete cm;
}

TEST(WeaponsTest, NewGases)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// the gases by their place in smoke-effects.json (docs/explosives-plan.md E7)
	for (auto const& [id, name] : {
		std::tuple(SmokeEffectID::SMOKE, "SMOKE"), std::tuple(SmokeEffectID::TEARGAS, "TEARGAS"),
		std::tuple(SmokeEffectID::MUSTARDGAS, "MUSTARDGAS"), std::tuple(SmokeEffectID::CREATUREGAS, "CREATUREGAS"),
		std::tuple(SmokeEffectID::CREPITGAS, "CREPITGAS"), std::tuple(SmokeEffectID::SLEEPGAS, "SLEEPGAS"),
		std::tuple(SmokeEffectID::FLAMEGAS, "FLAMEGAS") })
	{
		SmokeEffectModel const* const gas = cm->getSmokeEffect(id);
		ASSERT_NE(gas, nullptr) << name;
		EXPECT_EQ(gas->getID(), id) << name;
		EXPECT_EQ(gas->getName(), name);
	}
	EXPECT_GT(cm->getSmokeEffect(SmokeEffectID::CREPITGAS)->getBlindTurns(), 0);
	EXPECT_EQ(cm->getSmokeEffect(SmokeEffectID::CREPITGAS)->getSleepTurns(), 0);
	EXPECT_GT(cm->getSmokeEffect(SmokeEffectID::SLEEPGAS)->getSleepTurns(), 0);
	EXPECT_EQ(cm->getSmokeEffect(SmokeEffectID::SLEEPGAS)->getBlindTurns(), 0);
	EXPECT_GT(cm->getSmokeEffect(SmokeEffectID::FLAMEGAS)->getDamage(), 0);

	// the new map flags read back as their gases, each gas marks its own victims
	EXPECT_EQ(FromWorldFlagsToSmokeType(MAPELEMENT_EXT_CREPITGAS), SmokeEffectID::CREPITGAS);
	EXPECT_EQ(FromWorldFlagsToSmokeType(MAPELEMENT_EXT_SLEEPGAS), SmokeEffectID::SLEEPGAS);
	EXPECT_EQ(FromWorldFlagsToSmokeType(MAPELEMENT_EXT_FLAMEGAS), SmokeEffectID::FLAMEGAS);
	EXPECT_EQ(HitByGasFlag(SmokeEffectID::CREPITGAS), HIT_BY_CREPITGAS);
	EXPECT_EQ(HitByGasFlag(SmokeEffectID::SLEEPGAS), HIT_BY_SLEEPGAS);
	EXPECT_EQ(HitByGasFlag(SmokeEffectID::FLAMEGAS), HIT_BY_FLAMEGAS);
	for (UINT16 const flag : { MAPELEMENT_EXT_CREPITGAS, MAPELEMENT_EXT_SLEEPGAS, MAPELEMENT_EXT_FLAMEGAS })
	{
		EXPECT_TRUE(flag & ANY_SMOKE_EFFECT);
		EXPECT_TRUE(flag & MAPELEMENT_EXT_HARMFUL_GAS);
	}
	EXPECT_FALSE(MAPELEMENT_EXT_SMOKE & MAPELEMENT_EXT_HARMFUL_GAS);

	// the grenades and explosions use their new gases
	for (auto const& [item, gas] : {
		std::tuple("CREPIT_GRENADE", SmokeEffectID::CREPITGAS), std::tuple("GL_CREPIT_GRENADE", SmokeEffectID::CREPITGAS),
		std::tuple("SLEEP_GRENADE", SmokeEffectID::SLEEPGAS), std::tuple("GL_SLEEP_GRENADE", SmokeEffectID::SLEEPGAS),
		std::tuple("FLAME_GRENADE", SmokeEffectID::FLAMEGAS), std::tuple("GL_FLAME_GRENADE", SmokeEffectID::FLAMEGAS),
		std::tuple("FLAMETHROWER_EXP", SmokeEffectID::FLAMEGAS) })
	{
		ItemModel const* const model = cm->getItemByName(item);
		ASSERT_NE(model, nullptr) << item;
		ASSERT_NE(model->asExplosive(), nullptr) << item;
		ExplosiveSmokeEffect const* const smoke = model->asExplosive()->getSmokeEffect();
		ASSERT_NE(smoke, nullptr) << item;
		EXPECT_EQ(smoke->smokeEffect->getID(), gas) << item;
	}

	delete cm;
}

TEST(WeaponsTest, TankCannons)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };

	// tank cannons by weapon type CANNON, each fires the shell of its calibre
	// (docs/explosives-plan.md E6)
	for (auto const& [cannon, shell] : {
		std::tuple("TANK_CANNON", "TANK_SHELL"),
		std::tuple("TANK_CANNON_ENEMY", "TANK_SHELL_ENEMY"),
		std::tuple("HOWITZER_155MM", "HE_SHELL_155MM"), // docs/m109a6-paladin-indirect-fire-plan.md, I3
		std::tuple("HOWITZER_152MM", "HE_SHELL_152MM") }) // docs/2s19-msta-pipeline-plan.md, N4
	{
		EXPECT_TRUE(IsTankCannon(idx(cannon))) << cannon;
		EXPECT_TRUE(EXPLOSIVE_GUN(idx(cannon))) << cannon;
		EXPECT_EQ(CannonShell(idx(cannon)), idx(shell)) << cannon;
		EXPECT_TRUE(ValidLaunchable(idx(shell), idx(cannon))) << cannon;
	}
	EXPECT_FALSE(ValidLaunchable(idx("TANK_SHELL"), idx("TANK_CANNON_ENEMY")));
	EXPECT_FALSE(ValidLaunchable(idx("TANK_SHELL_ENEMY"), idx("TANK_CANNON")));
	EXPECT_FALSE(ValidLaunchable(idx("HE_SHELL_155MM"), idx("HOWITZER_152MM")));
	EXPECT_FALSE(ValidLaunchable(idx("HE_SHELL_152MM"), idx("HOWITZER_155MM")));
	// what explodes on impact: the shells of the mortar and the howitzers, nothing else
	for (auto const item : cm->getItems())
	{
		ExplosiveModel const* const explosive = item->asExplosive();
		if (!explosive) continue;
		ST::string const& name = item->getInternalName();
		EXPECT_EQ(explosive->detonatesOnImpact(), name == "MORTAR_SHELL" || name == "HE_SHELL_155MM" ||
			name == "HE_SHELL_152MM") << name.c_str();
	}
	ExplosiveModel const* const shell155 = cm->getItemByName("HE_SHELL_155MM")->asExplosive();
	ASSERT_NE(shell155, nullptr);
	EXPECT_EQ(shell155->getBlastEffect()->damage, 130);
	EXPECT_EQ(shell155->getBlastEffect()->radius, 12);
	EXPECT_EQ(GetLauncherFromLaunchable(idx("HE_SHELL_155MM")), idx("HOWITZER_155MM"));
	// the Msta's shell as the Paladin's
	ExplosiveModel const* const shell152 = cm->getItemByName("HE_SHELL_152MM")->asExplosive();
	ASSERT_NE(shell152, nullptr);
	EXPECT_EQ(shell152->getBlastEffect()->damage, shell155->getBlastEffect()->damage);
	EXPECT_EQ(shell152->getBlastEffect()->radius, shell155->getBlastEffect()->radius);
	EXPECT_EQ(GetLauncherFromLaunchable(idx("HE_SHELL_152MM")), idx("HOWITZER_152MM"));
	EXPECT_FALSE(ValidLaunchable(idx("HE_SHELL_155MM"), MORTAR));
	EXPECT_FALSE(ValidLaunchable(MORTAR_SHELL, idx("HOWITZER_155MM")));
	// the howitzer is no mortar, and a mortar shell still belongs to the mortar
	EXPECT_FALSE(IsMortar(idx("HOWITZER_155MM")));
	EXPECT_EQ(GetLauncherFromLaunchable(MORTAR_SHELL), MORTAR);
	for (char const* const other : { "RPG7", "ROCKET_LAUNCHER", "GLAUNCHER", "MINIMI", "TANK_SHELL" })
	{
		EXPECT_FALSE(IsTankCannon(idx(other))) << other;
	}
	EXPECT_FALSE(IsTankCannon(NOTHING));
	EXPECT_EQ(CannonShell(idx("AK74")), TANK_SHELL);

	// a soldier's cannon is found in any slot
	SOLDIERTYPE s{};
	EXPECT_EQ(FindTankCannon(&s), NO_SLOT);
	CreateItem(idx("TANK_CANNON_ENEMY"), 100, &s.inv[BIGPOCK1POS]);
	EXPECT_EQ(FindTankCannon(&s), BIGPOCK1POS);

	delete cm;
}

TEST(WeaponsTest, Flamethrower)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };

	// a flame gun by calibre, its flame explodes as FLAMETHROWER_EXP, a flame gas cloud
	// (docs/explosives-plan.md E10)
	EXPECT_TRUE(IsFlameGun(FLAMETHROWER));
	EXPECT_TRUE(IsHeavyWeapon(FLAMETHROWER));
	for (char const* const other : { "AK74", "M870", "ROCKET_LAUNCHER", "TANK_CANNON", "FLAMETHROWER_EXP" })
	{
		EXPECT_FALSE(IsFlameGun(idx(other))) << other;
		EXPECT_EQ(FlameExplosive(idx(other)), NOTHING) << other;
	}
	EXPECT_FALSE(IsFlameGun(NOTHING));
	EXPECT_EQ(FlameExplosive(FLAMETHROWER), idx("FLAMETHROWER_EXP"));
	ExplosiveSmokeEffect const* const smoke = cm->getItemByName("FLAMETHROWER_EXP")->asExplosive()->getSmokeEffect();
	ASSERT_NE(smoke, nullptr);
	EXPECT_EQ(smoke->smokeEffect->getID(), SmokeEffectID::FLAMEGAS);

	// one flame per shot: the magazine's 5 shots are no pellets
	MagazineModel const* const clip = cm->getItemByName("CLIPFLAME")->asAmmo();
	ASSERT_NE(clip, nullptr);
	EXPECT_EQ(clip->capacity, 5);
	EXPECT_FALSE(IsPelletAmmo(clip->ammoType->index));
	EXPECT_EQ(clip->ammoType->index, AMMO_FLAME);

	// the weapon type FLAMEGUN: a heavy gun, no shotgun, no bursts, no gun attachments
	WeaponModel const* const flameGun = cm->getWeapon(FLAMETHROWER);
	EXPECT_EQ(flameGun->internalType, "FLAMEGUN");
	EXPECT_EQ(flameGun->getItemClass(), IC_GUN);
	EXPECT_EQ(flameGun->ubWeaponType, NOT_GUN);
	EXPECT_EQ(flameGun->ubWeaponClass, RIFLECLASS);
	EXPECT_EQ(flameGun->ubShotsPerShortBurst, 0);
	EXPECT_EQ(flameGun->calibre->internalName, "AMMOFLAME");
	EXPECT_EQ(flameGun->ubImpact, 60);
	EXPECT_EQ(flameGun->ubMagSize, 5);
	EXPECT_TRUE(flameGun->isTwoHanded());
	JsonObject const json = flameGun->serialize().toObject();
	EXPECT_EQ(json.GetString("internalType"), "FLAMEGUN");
	EXPECT_EQ(json.GetString("calibre"), "AMMOFLAME");
	EXPECT_EQ(json.GetString("impactExplosive"), "FLAMETHROWER_EXP");

	// written back to JSON; the field is refused on other guns, discardedItem on a flame gun
	EXPECT_EQ(cm->getWeaponByName("FLAMETHROWER")->serialize().toObject().GetString("impactExplosive"), "FLAMETHROWER_EXP");
	std::vector<const ItemModel*> items;
	for (const ItemModel* const item : cm->getItems()) items.push_back(item);
	EXPECT_NO_THROW(ResolveRocketItems(items));
	WeaponModel* const flamer = const_cast<WeaponModel*>(cm->getWeaponByName("FLAMETHROWER"));
	WeaponModel* const ak     = const_cast<WeaponModel*>(cm->getWeaponByName("AK74"));
	flamer->impactExplosiveName = "FIRSTAIDKIT";
	EXPECT_THROW(ResolveRocketItems(items), DataError);
	flamer->impactExplosiveName = "FLAMETHROWER_EXP";
	flamer->discardedItemName = "DISCARDED_LAW";
	EXPECT_THROW(ResolveRocketItems(items), DataError);
	flamer->discardedItemName = "";
	ak->impactExplosiveName = "C1";
	EXPECT_THROW(ResolveRocketItems(items), DataError);
	ak->impactExplosiveName = "";
	EXPECT_NO_THROW(ResolveRocketItems(items));

	delete cm;
}


// docs/throw-range-display-plan.md: the throw range the interface shows, strength 80
TEST(WeaponsTest, ThrowRangeForDisplay)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	auto idx = [&](char const* const name) { return cm->getItemByName(name)->getItemIndex(); };
	auto range = [](SOLDIERTYPE const& s, UINT16 const item) { return GetThrowRangeForDisplay(&s, item); };

	auto s = SOLDIERTYPE{};
	s.bStrength = 80;
	s.bBreath   = 100;
	s.bLife     = 100;
	s.bLifeMax  = 100;

	UINT16 const knife = idx("THROWING_KNIFE"); // weight 1
	EXPECT_EQ(range(s, knife), 15);
	EXPECT_EQ(range(s, idx("ROCK")), 10); // IC_THROWN, weight 5

	// grenades: weight 1 and weight 3 or more
	EXPECT_EQ(range(s, idx("BREAK_LIGHT")), 30);
	EXPECT_EQ(range(s, idx("HAND_GRENADE")), 23);

	s.bBreath = 50;
	EXPECT_EQ(range(s, knife), 12);
	s.bBreath = 100;

	// half life, not bandaged and bandaged
	s.bLife     = 50;
	s.bBleeding = 50;
	EXPECT_EQ(range(s, knife), 12);
	s.bBleeding = 0;
	EXPECT_EQ(range(s, knife), 13);
	s.bLife = 100;

	s.ubSkillTrait1 = THROWING;
	EXPECT_EQ(range(s, knife), 16);
	s.ubSkillTrait1 = NO_SKILLTRAIT;

	// none: a launcher's grenade, a mortar shell, a bomb, a gun
	for (char const* const none : { "GL_HE_GRENADE", "MORTAR_SHELL", "TNT", "GLOCK_17" })
	{
		EXPECT_FALSE(range(s, idx(none))) << none;
	}

	// none without a soldier, without bLifeMax and for a vehicle
	EXPECT_FALSE(GetThrowRangeForDisplay(NULL, knife));
	s.bLifeMax = 0;
	EXPECT_FALSE(range(s, knife));
	s.bLifeMax = 100;
	s.uiStatusFlags = SOLDIER_VEHICLE;
	EXPECT_FALSE(range(s, knife));

	delete cm;
}


// docs/trip-flare-klaxon-plan.md: the trip items are pressure-triggered alarms without a
// blast; the one a soldier planted is the player's alarm
TEST(WeaponsTest, TripFlareAndKlaxon)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	for (UINT16 const trip : { UINT16{TRIP_FLARE}, UINT16{TRIP_KLAXON} })
	{
		ExplosiveModel const* const e = cm->getItem(trip)->asExplosive();
		ASSERT_NE(e, nullptr) << trip;
		EXPECT_TRUE(e->isPressureTriggered()) << trip;
		EXPECT_EQ(e->getBlastEffect(), nullptr) << trip;
		EXPECT_EQ(e->getStunEffect(), nullptr) << trip;
		EXPECT_EQ(e->getSmokeEffect(), nullptr) << trip;
	}
	EXPECT_NE(cm->getItem(TRIP_FLARE)->asExplosive()->getLightEffect(), nullptr);
	EXPECT_GT(cm->getItem(TRIP_KLAXON)->asExplosive()->getNoise(), 0);

	OBJECTTYPE o;
	CreateItem(TRIP_KLAXON, 100, &o);
	o.ubBombOwner = 0; // a map's item
	EXPECT_FALSE(PlantedBySoldier(o));
	o.ubBombOwner = 1;
	EXPECT_FALSE(PlantedBySoldier(o));
	o.ubBombOwner = 2; // soldier 0 + 2
	EXPECT_TRUE(PlantedBySoldier(o));

	delete cm;
}


// docs/tin-can-alarm-plan.md: the tin can on a door rattles for the enemies, sneaking or
// not, louder than the door; the player's mercs and the militia know their cans
TEST(WeaponsTest, TinCanOnDoor)
{
	auto s = SOLDIERTYPE{};
	for (INT8 const team : { ENEMY_TEAM, CREATURE_TEAM, CIV_TEAM })
	{
		s.bTeam = team;
		EXPECT_TRUE(TinCanRattlesFor(s)) << int(team);
	}
	for (INT8 const team : { OUR_TEAM, MILITIA_TEAM })
	{
		s.bTeam = team;
		EXPECT_FALSE(TinCanRattlesFor(s)) << int(team);
	}

	EXPECT_EQ(DoorOpeningNoiseVolume(false, false), DOOR_NOISE_VOLUME);
	EXPECT_EQ(DoorOpeningNoiseVolume(false, true), 0);
	EXPECT_EQ(DoorOpeningNoiseVolume(true, false), 15);
	EXPECT_EQ(DoorOpeningNoiseVolume(true, true), 15); // stealth doesn't silence it (D1)
}

TEST(WeaponsTest, CrouchedThrow)
{
	// docs/additional-animations-plan.md, stage 2: a crouched or prone merc
	// throws from the crouched position (D1), not in water (D6), not a body
	// type without the graphics; no stand-up cost (D5)
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;
	InitAnimationSurfacesPerBodytype();

	SOLDIERTYPE s{};
	s.ubBodyType = REGMALE;
	CreateItem(HAND_GRENADE, 100, &s.inv[HANDPOS]);

	s.usAnimState = STANDING;
	EXPECT_EQ(ThrowHeight(s), ANIM_STAND);
	INT16 const standing_ap = MinAPsToThrow(s, NOWHERE, false);

	s.usAnimState = CROUCHING;
	EXPECT_EQ(ThrowHeight(s), ANIM_CROUCH);
	EXPECT_EQ(MinAPsToThrow(s, NOWHERE, false), standing_ap);

	// stage 5: with game.json "prone_throw" a prone regular male throws lying
	// down, no stance change cost; without it (and always the big male and the
	// female, no prone throw graphics) he gets up to crouch
	s.usAnimState = PRONE;
	UINT8 const prone_height = gamepolicy(prone_throw) ? ANIM_PRONE : ANIM_CROUCH;
	EXPECT_EQ(ThrowHeight(s), prone_height);
	EXPECT_EQ(MinAPsToThrow(s, NOWHERE, false), standing_ap + GetAPsToChangeStance(&s, prone_height));
	s.ubBodyType = BIGMALE;
	EXPECT_EQ(ThrowHeight(s), ANIM_CROUCH);
	EXPECT_EQ(MinAPsToThrow(s, NOWHERE, false), standing_ap + GetAPsToChangeStance(&s, ANIM_CROUCH));
	s.ubBodyType = STOCKYMALE;
	EXPECT_EQ(ThrowHeight(s), prone_height);
	s.ubBodyType = REGMALE;

	s.usAnimState = CROUCHING;
	s.bOverTerrainType = LOW_WATER;
	EXPECT_EQ(ThrowHeight(s), ANIM_STAND);
	s.bOverTerrainType = FLAT_GROUND;

	for (UINT8 const body : { BIGMALE, STOCKYMALE, REGFEMALE })
	{
		s.ubBodyType = body;
		EXPECT_EQ(ThrowHeight(s), ANIM_CROUCH) << int(body);
	}
	s.ubBodyType = FATCIV;
	EXPECT_EQ(ThrowHeight(s), ANIM_STAND);

	delete cm;
}

TEST(WeaponsTest, CrouchedRocketLauncher)
{
	// docs/additional-animations-plan.md, stage 3: a crouched or prone merc
	// fires a rocket launcher from the crouched position (D2), a body type
	// without the graphics standing
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;
	InitAnimationSurfacesPerBodytype();

	SOLDIERTYPE s{};
	s.ubBodyType = REGMALE;
	CreateItem(ROCKET_LAUNCHER, 100, &s.inv[HANDPOS]);

	s.usAnimState = STANDING;
	EXPECT_EQ(RocketLauncherHeight(s), ANIM_STAND);
	s.usAnimState = CROUCHING;
	EXPECT_EQ(RocketLauncherHeight(s), ANIM_CROUCH);
	s.usAnimState = PRONE;
	EXPECT_EQ(RocketLauncherHeight(s), ANIM_CROUCH);

	for (UINT8 const body : { BIGMALE, STOCKYMALE, REGFEMALE })
	{
		s.ubBodyType = body;
		EXPECT_EQ(RocketLauncherHeight(s), ANIM_CROUCH) << int(body);
	}
	s.ubBodyType = FATCIV;
	EXPECT_EQ(RocketLauncherHeight(s), ANIM_STAND);

	delete cm;
}

TEST(WeaponsTest, ProneFirstAid)
{
	// docs/additional-animations-plan.md, stage 4: a prone medic gives first
	// aid prone, a crouched or standing one crouched (D3), a body type without
	// the graphics as before
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;
	InitAnimationSurfacesPerBodytype();

	SOLDIERTYPE s{};
	s.ubBodyType = REGFEMALE;

	s.usAnimState = PRONE;
	EXPECT_EQ(AidAnimation(s, START_AID), START_AID_PRONE);
	s.usAnimState = START_AID_PRONE;
	EXPECT_EQ(AidAnimation(s, GIVING_AID), GIVING_AID_PRONE);
	s.usAnimState = GIVING_AID_PRONE;
	EXPECT_EQ(AidAnimation(s, END_AID), END_AID_PRONE);
	EXPECT_TRUE(IsGivingAidAnimation(GIVING_AID_PRONE));
	EXPECT_TRUE(IsGivingAidAnimation(GIVING_AID));
	EXPECT_FALSE(IsGivingAidAnimation(START_AID_PRONE));

	for (UINT16 const state : { STANDING, CROUCHING, START_AID, GIVING_AID })
	{
		s.usAnimState = state;
		EXPECT_EQ(AidAnimation(s, START_AID), START_AID) << state;
		EXPECT_EQ(AidAnimation(s, GIVING_AID), GIVING_AID) << state;
		EXPECT_EQ(AidAnimation(s, END_AID), END_AID) << state;
	}

	s.usAnimState = PRONE;
	s.ubBodyType = FATCIV;
	EXPECT_EQ(AidAnimation(s, START_AID), START_AID);

	delete cm;
}

// docs/m109a6-paladin-indirect-fire-plan.md, stage E5.2
TEST(WeaponsTest, HowitzerArc)
{
	DefaultContentManager * cm = DefaultContentManagerUT::createDefaultCMForTesting();
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm;

	// the force for the range: flown again with the game's own steps
	// (SimulateObject() in Physics.cc: its float time makes 11 sub-steps a tick),
	// the shell comes down within half a tile
	int sub_steps = 0;
	for (float t = 0; t < 1.8f; t += 1.8f / 10.0f) ++sub_steps;
	EXPECT_EQ(sub_steps, 11);
	for (int degrees = 8; degrees <= 72; degrees += 8)
	{
		double const slope = std::tan(degrees * 3.14159265358979 / 180);
		for (int const tiles : { 15, 30, 50, 100 })
		{
			for (double const end : { 0.0, 256.0 })
			{
				double const start = 800;
				double const force = ForceForArc(tiles * 10, start, end, slope) * 1.5 / 1.8;
				float x = 0, z = float(start), vx = 0, vz = 0;
				double first = -1; // the slope it leaves with
				for (int n = 0; n != 5000 && (z >= end || vz > 0); ++n)
				{
					float const ax = n == 0 ? float(force * 10 / 256) : 0;
					float const az = float((n == 0 ? force * slope : 0) - 9.8 * 2.5);
					for (int i = 0; i != sub_steps; ++i)
					{
						x += vx * 0.18f;
						z += vz * 0.18f;
						vx += ax * 0.18f / 60;
						vz += az * 0.18f / 60;
						if (z < end && vz < 0) break;
					}
					if (n == 0) first = (vz + 9.8 * 2.5 * 0.18 * sub_steps / 60) / (vx * 25.6); // (without gravity)
				}
				EXPECT_NEAR(x, tiles * 10, 5) << degrees << " degrees, " << tiles << " tiles, to " << end;
				EXPECT_NEAR(first, slope, 0.06) << degrees << " degrees, " << tiles << " tiles";
			}
		}
	}

	// a miss: 8% of the distance, 2 to 8 tiles, the more the worse the miss (I6)
	EXPECT_EQ(gamepolicy(howitzer_unseen_penalty), 30u);
	EXPECT_EQ(HowitzerScatter(15, 99), 2);
	EXPECT_EQ(HowitzerScatter(50, 30), 4);
	EXPECT_EQ(HowitzerScatter(100, 30), 8);
	EXPECT_EQ(HowitzerScatter(100, 15), 5);
	EXPECT_EQ(HowitzerScatter(100, 1), 2);
	EXPECT_EQ(HowitzerScatter(150, 99), 8);
	for (GridNo const target : { GridNo(80 * WORLD_COLS + 80), GridNo(0), GridNo(WORLD_MAX - 1), GridNo(80 * WORLD_COLS + 159) })
	{
		std::vector<GridNo> const tiles = TilesRound(target, 2, 8);
		EXPECT_GT(tiles.size(), 40u);
		for (GridNo const g : tiles)
		{
			ASSERT_TRUE(0 <= g && g < WORLD_MAX);
			double const away = std::hypot(g % WORLD_COLS - target % WORLD_COLS, g / WORLD_COLS - target / WORLD_COLS);
			EXPECT_TRUE(1.5 <= away && away < 8.5) << target << " " << g;
		}
	}

	// the mode: only the Paladin's howitzer in hand, and it is its default (I1)
	SOLDIERTYPE s{};
	s.bTeam       = OUR_TEAM;
	s.ubProfile   = 238; // the M109A6
	s.ubBodyType  = TANK_PLAYER5;
	s.uiStatusFlags = SOLDIER_VEHICLE;
	s.usAnimState = STANDING;
	s.sGridNo     = 80 * WORLD_COLS + 20;
	s.dXPos       = 205;
	s.dYPos       = 805;
	CreateItem(cm->getItemByName("HOWITZER_155MM")->getItemIndex(), 100, &s.inv[HANDPOS]);
	ASSERT_TRUE(IsPlayerTank(s));
	EXPECT_TRUE(HasArcMode(s));
	EXPECT_EQ(DefaultWeaponMode(s), WM_ARC);
	EXPECT_FALSE(FiresArc(s));
	ChangeWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_ARC);
	EXPECT_TRUE(FiresArc(s));
	EXPECT_FALSE(s.bDoBurst);
	// 15 to 100 tiles (I5)
	EXPECT_EQ(ArcRangeCheck(s, s.sGridNo + 14), -1);
	EXPECT_EQ(ArcRangeCheck(s, s.sGridNo + 15), 0);
	EXPECT_EQ(ArcRangeCheck(s, s.sGridNo + 100), 0);
	EXPECT_EQ(ArcRangeCheck(s, s.sGridNo + 101), 1);
	ChangeWeaponMode(&s);
	EXPECT_EQ(s.bWeaponMode, WM_NORMAL);
	// the machine gun and the tanks' cannon have no arc
	s.bWeaponMode = WM_ARC;
	CreateItem(MINIMI, 100, &s.inv[HANDPOS]);
	EnsureConsistentWeaponMode(&s);
	EXPECT_NE(s.bWeaponMode, WM_ARC);
	s.ubBodyType = TANK_PLAYER3;
	CreateItem(TANK_CANNON, 100, &s.inv[HANDPOS]);
	EXPECT_FALSE(HasArcMode(s));
	EXPECT_EQ(DefaultWeaponMode(s), WM_NORMAL);

	delete cm;
}
