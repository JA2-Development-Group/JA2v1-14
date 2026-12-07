#pragma once

#include "ItemModel.h"
#include "ItemStrings.h"
#include "Sound_Control.h"

#include <string_theory/string>

#include <map>
#include <optional>
#include <set>
#include <stdint.h>
#include <vector>

enum SoundID;
class ExplosiveCalibreModel;
struct CalibreModel;
struct MagazineModel;

#define NO_WEAPON_SOUND ((SoundID)-1)
#define NO_WEAPON_SOUND_STR ("")

#define WEAPON_TYPE_NOWEAPON ("NOWEAPON")
#define WEAPON_TYPE_PUNCH ("PUNCH")
#define WEAPON_TYPE_THROWN ("THROWN")

// exact gun types (ubWeaponType of a weapon)
// used as an index in WeaponType[] string array
enum
{
	NOT_GUN = 0,
	GUN_PISTOL,
	GUN_M_PISTOL,
	GUN_SMG,
	GUN_RIFLE,
	GUN_SN_RIFLE,
	GUN_AS_RIFLE,
	GUN_LMG,
	GUN_SHOTGUN
};

// Not a ubWeaponType: the rocket launchers (internal type LAW) in the weapon
// class animations, weapon-class-animations.json's type name "LAW"
// (docs/rocket-launcher-animations-plan.md, D2)
constexpr uint8_t GUN_LAW = GUN_SHOTGUN + 1;

struct WeaponModel : ItemModel
{
	WeaponModel(uint32_t itemClass,
			uint8_t weaponType,
			uint8_t cursor,
			uint16_t itemIndex,
			ST::string&& internalName);

	virtual JsonValue serialize() const;
	virtual void serializeTo(JsonObject &obj) const;

	static WeaponModel* deserialize(const JsonValue &json,
	const std::map<ST::string, const CalibreModel*> &calibreMap,
	const std::vector<const ExplosiveCalibreModel*> &explosiveCalibres,
	const BinaryData& vanillaItemStrings);

	virtual const WeaponModel* asWeapon() const   { return this; }
	virtual uint8_t getAPCostPerThrow() const    { return ubAPCostPerThrow; }

	bool shootsExplosiveCalibre() const;
	bool matches(const CalibreModel *calibre) const;
	bool matches(const MagazineModel *mag) const;
	bool matches(const ExplosiveCalibreModel *explosiveCalibre) const;
	bool isSameMagCapacity(const MagazineModel *mag) const;

	/** Check if the given attachment can be attached to the item. */
	virtual bool canBeAttached(const GamePolicy* policy, const ItemModel* attachment) const;

	/** Has the weapon at least one burst mode? */
	bool canBurst() const;

	/** Can the weapon fire a single shot? A burst-only gun ("singleShot": false,
	 * docs/burst-modes.md) fires bursts only. */
	bool hasSingleShot() const { return singleShot; }

	/** A launcher, a rocket gun, a flame gun or a weapon without a gun type (LAW, tank cannon) */
	bool isHeavyWeapon() const;

	/** A gun of the flame calibre AMMOFLAME (the flamethrower, docs/explosives-plan.md E10) */
	bool isFlameGun() const;

	/** Does the weapon take a magazine or a launcher round (not blades, thrown
	 * items or creature attacks)? */
	bool reloads() const;

	/** The key of game.json weapon_reload_ap for this weapon: HEAVY_WEAPON or its
	 * internalType (docs/weapon-reload-ap-plan.md, R3) */
	ST::string reloadType() const;

	ST::string sound;
	ST::string burstSound;
	ST::string silencedSound;
	ST::string silencedBurstSound;
	bool attachSilencer;
	bool attachSniperScope;
	bool attachLaserScope;
	bool attachBipod;
	bool attachDuckbill;
	bool attachUnderGLauncher;
	bool attachSpringAndBoltUpgrade;
	bool attachGunBarrelExtender;
	bool attachBurstExtenderAttachment;
	// attachment families this weapon takes / refuses regardless of the family
	// rules (docs/weapon-attachments-plan.md, W3)
	std::set<ST::string> attachmentsAllow;
	std::set<ST::string> attachmentsDeny;
	// how many of this gun share one sector inventory slot (and a vehicle
	// cargo slot, within the vehicle's own limits); unset = game.json
	// gun_stack_size (docs/gun-stacking-plan.md, G3)
	std::optional<uint8_t> stackSize;
	// AP to reload this weapon; unset = game.json weapon_reload_ap by reloadType()
	// (docs/weapon-reload-ap-plan.md, R1)
	std::optional<uint8_t> apCostPerReload;
	// throwing items (docs/throwing-items-plan.md, R1): the clean item names its bloody
	// one in "bloodyItem"; ResolveBloodyItems() links both ways after loading
	ST::string bloodyItemName;
	const WeaponModel* bloodyItem = nullptr; // set on the clean item
	const WeaponModel* cleanItem  = nullptr; // set on the bloody item
	/** The item that lands after a hit: the bloody one of a clean item, else the item
	 * itself (a bloody item, or one without a pair, R6). */
	const WeaponModel* itemAfterHit() const { return bloodyItem ? bloodyItem : this; }
	/** The item that lands after a miss: the clean one of a bloody item, else the item
	 * itself (R2, R6). */
	const WeaponModel* itemAfterMiss() const { return cleanItem ? cleanItem : this; }
	// rocket launchers (type LAW, docs/explosives-plan.md E4, E5): the explosion of the
	// rocket of a single-use one ("impactExplosive", unset: C1) and the item it becomes
	// after the shot ("discardedItem"); a reloadable one has an explosive calibre
	// ("calibre") and its loaded warhead explodes. ResolveRocketItems() links them.
	// A flame gun (E10) may have "impactExplosive" too: its flame explodes as it where
	// it hits (unset: bullet damage).
	ST::string impactExplosiveName;
	ST::string discardedItemName;
	const ItemModel* impactExplosive = nullptr;
	const ItemModel* discardedItem   = nullptr;

	ST::string internalType;
	UINT8    ubWeaponClass;    // handgun/shotgun/rifle/knife
	UINT8    ubWeaponType;     // exact type (for display purposes)
	const CalibreModel *calibre;  // type of ammunition needed
	const ExplosiveCalibreModel *explosiveCalibre;  // type of ammunition needed
	UINT8    ubReadyTime;      // APs to ready/unready weapon
	UINT8    ubAPCostPerSingleShot; // AP cost of a single shot or stab, the same for everyone
	UINT8    ubAPCostPerThrow; // AP cost of a throw (THROWN items, rocks), the same for everyone
	UINT8    ubAPCostPerShortBurst; // AP cost of the whole burst, 0 = ubAPCostPerSingleShot + 4
	UINT8    ubAPCostPerLongBurst;
	UINT8    ubAPCostPerFullBurst;
	UINT8    ubShotsPerShortBurst; // 0 = no such burst mode
	UINT8    ubShotsPerLongBurst;
	UINT8    ubShotsPerFullBurst;  // factory magazine, a larger magazine doesn't lengthen it
	bool     singleShot = true;    // false: bursts only, no single shot (docs/burst-modes.md)
	UINT8    ubBurstPenalty;   // % penalty per shot after first
	UINT8    ubBulletSpeed;    // bullet's travelling speed
	UINT8    ubImpact;         // weapon's max damage impact (size & speed)
	UINT8    ubDeadliness;     // comparative ratings of guns
	UINT16   ubMagSize;        // up to MAX_MAGAZINE_ROUNDS (docs/large-magazines-plan.md)
	UINT16   usRange;
	UINT16   usReloadDelay;
	UINT8    ubAttackVolume;
	UINT8    ubHitVolume;
	SoundID  sReloadSound;
	SoundID  sLocknLoadSound;
	UINT16   usSmokeEffect;    // item index of the smoke effect on ammo miss

protected:
	void serializeAttachments(JsonObject &obj) const;
	void serializeBurstModes(JsonObject &obj) const;
	void deserializeBurstModes(JsonObject const& obj);
};

struct NoWeapon : WeaponModel
{
	NoWeapon(uint16_t indexIndex, ST::string&& internalName);

	NoWeapon(uint16_t itemIndex, ST::string&& internalName, uint32_t itemClass, uint8_t cursor);

	virtual JsonValue serialize() const;
};

struct Pistol : WeaponModel
{
	Pistol(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& SilencedSound);

	JsonValue serialize() const override;
};



struct MPistol : WeaponModel
{
	MPistol(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t ShotsPerShortBurst,
		uint8_t BurstPenalty,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& BurstSound,
		ST::string&& SilencedSound,
		ST::string&& SilencedBurstSound);

	JsonValue serialize() const override;
};



struct SMG : WeaponModel
{
	SMG(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t ShotsPerShortBurst,
		uint8_t BurstPenalty,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& BurstSound,
		ST::string&& SilencedSound,
		ST::string&& SilencedBurstSound);

	JsonValue serialize() const override;
};


struct SniperRifle : WeaponModel
{
	SniperRifle(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& SilencedSound);

	JsonValue serialize() const override;
};


struct Rifle : WeaponModel
{
	Rifle(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& SilencedSound);

	JsonValue serialize() const override;
};


struct AssaultRifle : WeaponModel
{
	AssaultRifle(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t ShotsPerShortBurst,
		uint8_t BurstPenalty,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& BurstSound,
		ST::string&& SilencedSound,
		ST::string&& SilencedBurstSound);

	JsonValue serialize() const override;
};


struct Shotgun : WeaponModel
{
	Shotgun(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t ShotsPerShortBurst,
		uint8_t BurstPenalty,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& BurstSound,
		ST::string&& SilencedSound,
		ST::string&& SilencedBurstSound);

	JsonValue serialize() const override;
};


struct LMG : WeaponModel
{
	LMG(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t ShotsPerShortBurst,
		uint8_t BurstPenalty,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		ST::string&& BurstSound,
		ST::string&& SilencedSound,
		ST::string&& SilencedBurstSound);

	JsonValue serialize() const override;
};


struct Blade : WeaponModel
{
	Blade(uint16_t indexIndex,
		ST::string&& internalName,
		uint8_t Impact,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t Range,
		uint8_t AttackVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


struct ThrowingBlade : WeaponModel
{
	ThrowingBlade(uint16_t indexIndex,
		ST::string&& internalName,
		uint8_t Impact,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t Range,
		uint8_t AttackVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


struct PunchWeapon : WeaponModel
{
	PunchWeapon(uint16_t indexIndex,
		ST::string&& internalName,
		uint8_t Impact,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint8_t AttackVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


struct Launcher : WeaponModel
{
	Launcher(uint16_t indexIndex,
		ST::string&& internalName,
		const ExplosiveCalibreModel* explosiveCalibre,
		uint8_t BulletSpeed,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


struct LAW : WeaponModel
{
	LAW(uint16_t indexIndex,
		ST::string&& internalName,
		uint8_t BulletSpeed,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


// A flame gun (FLAMEGUN): a heavy weapon of the calibre AMMOFLAME, no gun type (no
// shotgun class, no bursts, no gun attachments); one flame per shot
struct FlameGun : WeaponModel
{
	FlameGun(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t BulletSpeed,
		uint8_t Impact,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


struct Cannon : WeaponModel
{
	Cannon(uint16_t indexIndex,
		ST::string&& internalName,
		const ExplosiveCalibreModel* explosiveCalibre,
		uint8_t BulletSpeed,
		uint8_t ReadyTime,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound);

	JsonValue serialize() const override;
};


struct MonsterSpit : WeaponModel
{
	MonsterSpit(uint16_t indexIndex,
		ST::string&& internalName,
		const CalibreModel *calibre,
		uint8_t Impact,
		uint8_t APCostPerSingleShot,
		uint8_t Deadliness,
		uint16_t MagSize,
		uint16_t Range,
		uint8_t AttackVolume,
		uint8_t HitVolume,
		ST::string&& Sound,
		uint16_t smokeEffect);

	JsonValue serialize() const override;
};

/** Every weapon that reloads has a reload cost: its own ubAPCostPerReload or an entry of
 * game.json weapon_reload_ap for its reloadType(); throws DataError naming the first one
 * without (docs/weapon-reload-ap-plan.md, R4). */
void CheckWeaponReloadAPs(std::vector<const ItemModel*> const& items, std::map<ST::string, uint8_t> const& table);

/** Links the throwing items' pairs ("bloodyItem", docs/throwing-items-plan.md, R1): sets
 * bloodyItem on the clean and cleanItem on the bloody item. Throws DataError when the named
 * item doesn't exist, isn't a THROWINGBLADE, is the item itself, is named by two items or
 * names a bloody item itself. */
void ResolveBloodyItems(std::vector<const ItemModel*> const& items);

/** Links the rocket launchers' "impactExplosive" and "discardedItem" (docs/explosives-plan.md
 * E4, E5). Throws DataError when a named item doesn't exist, the impact item isn't an
 * explosive, or a reloadable launcher (one with an explosive calibre) has either field.
 * A flame gun may have "impactExplosive" (not "discardedItem"); other weapons neither.
 * The old ROCKET_LAUNCHER without any of them becomes DISCARDED_LAW, as before. */
void ResolveRocketItems(std::vector<const ItemModel*> const& items);

