#ifndef __WEAPONS_H
#define __WEAPONS_H

#include "Item_Types.h"
#include "JA2Types.h"
#include "Sound_Control.h"
#include <optional>
#include <vector>

struct CalibreModel;
struct ItemModel;
enum WeaponModes : INT8; // Soldier_Control.h


#define MAXCHANCETOHIT					(gamepolicy(chance_to_hit_maximum))
#define MINCHANCETOHIT					(gamepolicy(chance_to_hit_minimum))

#define BAD_DODGE_POSITION_PENALTY			20

#define GUN_BARREL_RANGE_BONUS				(gamepolicy(range_bonus_barrel_extender))
#define SILENCER_RANGE_PENALTY				(gamepolicy(range_penalty_silencer))

// Special deaths can only occur within a limited distance to the target
#define MAX_DISTANCE_FOR_MESSY_DEATH			7
// If you do a lot of damage with a close-range shot, instant kill
#define MIN_DAMAGE_FOR_INSTANT_KILL			55
// If you happen to kill someone with a close-range shot doing a lot of damage to the head, head explosion
#define MIN_DAMAGE_FOR_HEAD_EXPLOSION			45
// If you happen to kill someone with a close-range shot doing a lot of damage to the chest, chest explosion
// This value is lower than head because of the damage bonus for shooting the head
#define MIN_DAMAGE_FOR_BLOWN_AWAY			30
// If you happen to hit someone in the legs for enough damage, REGARDLESS of distance, person falls down
// Leg damage is halved for these purposes
#define MIN_DAMAGE_FOR_AUTO_FALL_OVER			20

// short range at which being prone provides to hit penalty when shooting standing people
#define MIN_PRONE_RANGE				20

// can't miss at this range?
#define POINT_BLANK_RANGE				16

#define BODY_IMPACT_ABSORPTION				20

#define BUCKSHOT_SHOTS					9

#define MIN_MORTAR_RANGE				150 // minimum range of a mortar

// WEAPON CLASSES
enum
{
	NOGUNCLASS,
	HANDGUNCLASS,
	SMGCLASS,
	RIFLECLASS,
	MGCLASS,
	SHOTGUNCLASS,
	KNIFECLASS,
	MONSTERCLASS,
	NUM_WEAPON_CLASSES
};

// ARMOUR CLASSES
enum
{
	ARMOURCLASS_HELMET,
	ARMOURCLASS_VEST,
	ARMOURCLASS_LEGGINGS,
	ARMOURCLASS_PLATE,
	ARMOURCLASS_MONST
};

enum
{
	AMMO_REGULAR = 0,
	AMMO_HP,
	AMMO_AP,
	AMMO_SUPER_AP,
	AMMO_BUCKSHOT,
	AMMO_FLECHETTE,
	AMMO_GRENADE,
	AMMO_MONSTER,
	AMMO_KNIFE,
	AMMO_HE,
	AMMO_HEAT,
	AMMO_SLEEP_DART,
	AMMO_FLAME,
	AMMO_EXPL, // explosive rounds: only a MINI_GRENADE explosion where the round hits or stops, no bullet damage
};

// Shotgun shells that fire NUM_BUCKSHOT_PELLETS pellets: buckshot and flechette.
inline bool IsPelletAmmo(UINT8 const ammo_type)
{
	return ammo_type == AMMO_BUCKSHOT || ammo_type == AMMO_FLECHETTE;
}

#define AMMO_DAMAGE_ADJUSTMENT_BUCKSHOT( x )	(x / 4)
#define NUM_BUCKSHOT_PELLETS			9

// hollow point bullets do lots of damage to people
#define AMMO_DAMAGE_ADJUSTMENT_HP( x )		( (x * 17) / 10 )
// but they SUCK at penetrating armour
#define AMMO_ARMOUR_ADJUSTMENT_HP( x )		( (x * 3) / 2 )
// armour piercing bullets are good at penetrating armour
#define AMMO_ARMOUR_ADJUSTMENT_AP( x )		((x * 3) / 4)
// "super" AP bullets are great at penetrating armour
#define AMMO_ARMOUR_ADJUSTMENT_SAP( x )	(x / 2)

// high explosive damage value (PRIOR to armour subtraction)
#define AMMO_DAMAGE_ADJUSTMENT_HE( x )		((x * 4) / 3)

// but they SUCK at penetrating armour
#define AMMO_STRUCTURE_ADJUSTMENT_HP( x )	(x * 2)
// armour piercing bullets are good at penetrating structure
#define AMMO_STRUCTURE_ADJUSTMENT_AP( x )	( (x * 3 ) / 4)
// "super" AP bullets are great at penetrating structures
#define AMMO_STRUCTURE_ADJUSTMENT_SAP( x )	( x / 2 )

// one quarter of punching damage is "real" rather than breath damage
#define PUNCH_REAL_DAMAGE_PORTION		4

#define AIM_BONUS_SAME_TARGET			10 // chance-to-hit bonus (in %)
#define AIM_BONUS_PER_AP			gamepolicy(aim_bonus_per_std_ap)
#define AIM_BONUS_CROUCHING			5
#define AIM_BONUS_PRONE				10
#define AIM_BONUS_TWO_HANDED_PISTOL		5
#define AIM_BONUS_FIRING_DOWN			15
#define AIM_PENALTY_ONE_HANDED_PISTOL		5
#define AIM_PENALTY_DUAL_PISTOLS		20
#define AIM_PENALTY_VEHICLE_PASSENGER		25
#define AIM_PENALTY_SMG				5
#define AIM_PENALTY_GASSED			50
#define AIM_PENALTY_GETTINGAID			20
#define AIM_PENALTY_PER_SHOCK			5      // 5% penalty per point of shock
#define AIM_BONUS_TARGET_HATED			20
#define AIM_BONUS_PSYCHO			15
#define AIM_PENALTY_TARGET_BUDDY		20
#define AIM_PENALTY_BURSTING			10
#define AIM_PENALTY_GENTLEMAN			15
#define AIM_PENALTY_TARGET_CROUCHED		20
#define AIM_PENALTY_TARGET_PRONE		40
#define AIM_PENALTY_BLIND			80
#define AIM_PENALTY_FIRING_UP			25

enum class FireWeaponResult
{
	FAILED, FIRED, FIREABLE, JAMMED, UNJAMMED
};

//GLOBALS

INT8 EffectiveArmour(const OBJECTTYPE* pObj);
INT8 ExplosiveEffectiveArmour(const OBJECTTYPE* pObj);
extern INT8 ArmourVersusExplosivesPercent( SOLDIERTYPE * pSoldier );
FireWeaponResult FireWeapon(SOLDIERTYPE * pSoldier, GridNo sTargetGridNo);
void WeaponHit(SOLDIERTYPE* target, UINT16 usWeaponIndex, INT16 sDamage, INT16 sBreathLoss, UINT16 usDirection, INT16 sXPos, INT16 sYPos, INT16 sZPos, INT16 sRange, SOLDIERTYPE* attacker, UINT8 ubSpecial, UINT8 ubHitLocation);
void StructureHit(BULLET* b, UINT16 usStructureID, INT32 iImpact, BOOLEAN fStopped);
extern void WindowHit( GridNo sGridNo, UINT16 usStructureID, BOOLEAN fBlowWindowSouth, BOOLEAN fLargeForce );
extern INT32 BulletImpact( SOLDIERTYPE *pFirer, SOLDIERTYPE * pTarget, UINT8 ubHitLocation, INT32 iImpact, INT16 sHitBy, UINT8 * pubSpecial );
BOOLEAN InRange(const SOLDIERTYPE* pSoldier, GridNo sGridNo);
void ShotMiss(const BULLET* b);
extern UINT32 CalcChanceToHitGun(SOLDIERTYPE *pSoldier, GridNo sGridNo, UINT8 ubAimTime, UINT8 ubAimPos, BOOLEAN fModify);
extern UINT32 AICalcChanceToHitGun(SOLDIERTYPE *pSoldier, GridNo sGridNo, UINT8 ubAimTime, UINT8 ubAimPos );
extern UINT32 CalcChanceToPunch(SOLDIERTYPE *pAttacker, SOLDIERTYPE * pDefender, UINT8 ubAimTime, bool skipSafetyCheck = false);
extern UINT32 CalcChanceToStab(SOLDIERTYPE * pAttacker,SOLDIERTYPE *pDefender, UINT8 ubAimTime);
void ReloadWeapon(SOLDIERTYPE*, UINT8 inv_pos);
bool IsGunBurstCapable(SOLDIERTYPE const*, UINT8 inv_pos);
// Can the item fire a single shot? False only for a burst-only gun
// ("singleShot": false, docs/burst-modes.md); true for every other item.
bool GunHasSingleShot(OBJECTTYPE const&);
// The mode a soldier takes with the item in hand: WM_NORMAL, for a burst-only
// gun its first burst mode (Short, Long, Full).
WeaponModes DefaultWeaponMode(SOLDIERTYPE const&);
// A howitzer's high arc (docs/m109a6-paladin-indirect-fire-plan.md): can the weapon
// in hand fire it (a player tank with vehicles.json "gunArc", its cannon in hand),
// is it set to
bool HasArcMode(SOLDIERTYPE const&);
bool FiresArc(SOLDIERTYPE const&);
// the distance to the middle of a tile, in tiles
double TilesToTarget(SOLDIERTYPE const&, GridNo);
// the arc's range is that of its table: -1 the target is too near, 1 too far, else 0
int ArcRangeCheck(SOLDIERTYPE const&, GridNo);
void EnsureConsistentWeaponMode(SOLDIERTYPE*);
void SetWeaponMode(SOLDIERTYPE*, WeaponModes);
bool IsBurstMode(WeaponModes);
WeaponModes GetActiveBurstMode(SOLDIERTYPE const&);
UINT8 CalcBurstLength(SOLDIERTYPE const&, OBJECTTYPE const&);
struct DualBurstLength { UINT8 first; UINT8 second; }; // HANDPOS, SECONDHANDPOS
DualBurstLength CalcDualBurstLength(SOLDIERTYPE const&);
bool HasLauncher(SOLDIERTYPE const*);
extern INT32 CalcBodyImpactReduction( UINT8 ubAmmoType, UINT8 ubHitLocation );

// Heavy weapons: launchers (IC_LAUNCHER), guns firing rockets (calibre
// AMMOROCKET: rocket rifles) or flames (calibre AMMOFLAME: flamethrower) and
// guns that are no real guns (LAW, tank cannon). Sorted together, named
// "Heavy Weapon" in the description box, reloaded for HEAVY_WEAPON AP.
bool IsHeavyWeapon(UINT16 usItem);

// AP to reload the weapon with a magazine of its own size: its ubAPCostPerReload, else
// game.json weapon_reload_ap by its type (docs/weapon-reload-ap-plan.md)
UINT8 WeaponReloadAPs(UINT16 usItem);
INT32 TotalArmourProtection(SOLDIERTYPE&, UINT8 ubHitLocation, INT32 iImpact, UINT8 ubAmmoType);
INT8 ArmourPercent(const SOLDIERTYPE* pSoldier);

extern void GetTargetWorldPositions( SOLDIERTYPE *pSoldier, GridNo sTargetGridNo, FLOAT *pdXPos, FLOAT *pdYPos, FLOAT *pdZPos );

FireWeaponResult OKFireWeapon(SOLDIERTYPE *);
FireWeaponResult CheckForGunJam(SOLDIERTYPE *);

INT32 CalcMaxTossRange(const SOLDIERTYPE* pSoldier, UINT16 usItem, BOOLEAN fArmed);

// docs/throw-range-display-plan.md: the throw range in tiles the interface shows for a
// throwing knife, a hand grenade (no launcher fires it) or a rock (IC_THROWN), from
// CalcMaxTossRange(); empty for any other item, without a soldier, for a vehicle and
// for a soldier without bLifeMax
std::optional<INT32> GetThrowRangeForDisplay(SOLDIERTYPE const* s, UINT16 usItem);

/** The items a merc takes in hand, in this order, after throwing the last of usThrown
 * (docs/throwing-items-plan.md, R3): its pair bloody first, as the original knife did,
 * or the item itself when it has no pair; never another kind. */
std::vector<UINT16> ThrowingItemsToTakeInHand(UINT16 usThrown);
// level: the target's, only for a howitzer's arc; -1: the soldier's bTargetLevel
extern UINT32 CalcThrownChanceToHit(SOLDIERTYPE *pSoldier, GridNo sGridNo, UINT8 ubAimTime, UINT8 ubAimPos, INT8 level = -1 );

extern void ChangeWeaponMode( SOLDIERTYPE * pSoldier );

void UseHandToHand(SOLDIERTYPE* pSoldier, GridNo sTargetGridNo, BOOLEAN fStealing);

void DishoutQueenSwipeDamage( SOLDIERTYPE *pQueenSoldier );

INT32 HTHImpact(const SOLDIERTYPE* pSoldier, const SOLDIERTYPE* pTarget, INT32 iHitBy, BOOLEAN fBladeAttack);

// Effects of weapon attachments (docs/weapon-attachments-plan.md, stage 3)
enum class AttachmentEffect { Range, Aim, AimedShot, Prone, AttackVolumePercent, APPerShot, BurstShots };
// An effect of an attachment: its own value from the data, else its family's
// default (the original game's value for the original families), else none
// (0; 100 for AttackVolumePercent). Items without a family have no effects.
int  AttachmentEffectValue(ItemModel const&, AttachmentEffect);
// The sum of an effect over the attachments of the object (no condition)
int  AttachmentEffectSum(OBJECTTYPE const&, AttachmentEffect);
// Position of an attachment of the given family on the object, or ITEM_NOT_FOUND
INT8 FindAttachmentOfFamily(OBJECTTYPE const&, char const* family);

UINT16 GunRange(OBJECTTYPE const&);
UINT8  GunShotsPerBurst(OBJECTTYPE const&, WeaponModes);
UINT8  GunAttackVolume(OBJECTTYPE const&);
bool   HasLaserScope(OBJECTTYPE const&);
INT8   GunLaserScopeBonus(OBJECTTYPE const&);
bool   HasBipod(OBJECTTYPE const&);
INT8   GunBipodDisplayBonus(OBJECTTYPE const&);
UINT8  GunProneBurstPenalty(OBJECTTYPE const&); // "Brst Pen Prone" of the item description, in %
bool   HasSniperScope(OBJECTTYPE const&);
INT8   GunSniperScopeDisplayBonus(OBJECTTYPE const&);
INT8   GunProneStanceBonus(SOLDIERTYPE const*);
INT8   GunCrouchStanceBonus(SOLDIERTYPE const*);
INT8   GunRoofBonus(SOLDIERTYPE const*);
INT8   GunVehiclePassengerPenalty(SOLDIERTYPE const*);

extern BOOLEAN gfNextFireJam;
extern BOOLEAN gfNextShotKills;
extern BOOLEAN gfReportHitChances;

#endif
