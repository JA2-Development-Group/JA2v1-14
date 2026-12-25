#include "Inventory_Choosing.h"
#include "ArmourModel.h"
#include "Animation_Data.h"
#include "Items.h"
#include "Random.h"
#include "Weapons.h"
#include "Strategic_Status.h"
#include "Campaign.h"
#include "GameSettings.h"
#include "StrategicMap.h"
#include "Auto_Resolve.h"
#include "Map_Screen_Interface_Map.h"
#include "Debug.h"
#include "Soldier_Create.h"

#include "AmmoTypeModel.h"
#include "ContentManager.h"
#include "GameInstance.h"
#include "MagazineModel.h"
#include "ExplosiveModel.h"
#include "WeaponModels.h"
#include "policy/GamePolicy.h"
#include "Logger.h"

#include <algorithm>
#include <map>

#define ENEMYAMMODROPRATE       50 // % of time enemies drop ammunition
#define ENEMYGRENADEDROPRATE    25 // % of time enemies drop grenades
#define ENEMYEQUIPDROPRATE      15 // % of stuff enemies drop equipment

// militia never leave anything behind (see also TurnSoldierIntoCorpse(),
// AddDeadSoldierToUnLoadedSector() and the weapon drop in SoldierTakeDamage())
#define MILITIAAMMODROPRATE      0 // % of time militia drop ammunition
#define MILITIAGRENADEDROPRATE   0 // % of time militia drop grenades
#define MILITIAEQUIPDROPRATE     0 // % of stuff militia drop equipment

#define MAX_MORTARS_PER_TEAM     1 // one team can't randomly roll more than this many mortars per sector


UINT32 guiMortarsRolledByTeam = 0;
static const SGPSector tixa(TIXA_SECTOR_X, TIXA_SECTOR_Y);


void InitArmyGunTypes(void)
{
	// set all flags that track whether this weapon type has been dropped before to FALSE
	ClearAllWeaponsAlreadyDropped();

	// avoid auto-drops for the guns of the lowest tier
	// (docs/enemy-equipment-progress-plan.md, O3)
	for (UINT16 const gun : LowestEnemyGunTier()) SetWeaponAlreadyDropped(GCM->getWeapon(gun));
}


// docs/enemy-equipment-progress-plan.md (O3): no gun classes, only this weapon
static void MarkWeaponAsDropped(UINT16 const usWeapon)
{
	auto * const itemModel{ GCM->getItem(usWeapon) };
	if (itemModel->isWeapon()) SetWeaponAlreadyDropped(itemModel->asWeapon());
}


static void ChooseArmourForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bHelmetClass, INT8 bVestClass, INT8 bLeggingsClass, int iProgress, INT8 bProgressClass);
static void ChooseBombsForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bBombClass, int iProgress, INT8 bProgressClass);
static void ChooseFaceGearForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp);
static void ChooseGrenadesForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bGrenades, INT8 bGrenadeClass, UINT16 usLauncher, int iProgress, INT8 bProgressClass);
static void ChooseKitsForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bKitClass, int iProgress, INT8 bProgressClass);
static void ChooseLocationSpecificGearForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp);
static void ChooseMiscGearForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bMiscClass, int iProgress, INT8 bProgressClass);
static void ChooseSpecialWeaponsForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bKnifeClass, UINT16 usLauncher, UINT16 usRocketLauncher, int iProgress, INT8 bProgressClass);
static void ChooseWeaponForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bWeaponClass, INT8 bAmmoClips, INT8 bAttachClass, BOOLEAN fAttachment, int iProgress, INT8 bProgressClass);
static void EquipTank(SOLDIERCREATE_STRUCT* pp);
static void LimitLoadToStrength(SOLDIERCREATE_STRUCT& pp);
static void RandomlyChooseWhichItemsAreDroppable(SOLDIERCREATE_STRUCT* pp, INT8 bSoldierClass);
static UINT8 RollEnemyEquipmentProgress(INT8 bSoldierClass, INT8 bEquipmentLevel);
static int CategoryProgress(int iProgress, INT8 bCategoryClass, INT8 bProgressClass);
static void EquipEliteHeavyMilitia(SOLDIERCREATE_STRUCT* pp, int progress);
static void LoadEnemyRocketLauncher(OBJECTTYPE& launcher, UINT16 usWarhead, INT8 bStatus);


//Chooses equipment based on the relative equipment level (0-4) with best being 4.  It allocates a range
//of equipment to choose from.
//NOTE:  I'm just winging it for the decisions on which items that different groups can have.  Basically,
// there are variations, so a guy at a certain level may get a better gun and worse armour or vice versa.
void GenerateRandomEquipment( SOLDIERCREATE_STRUCT *pp, INT8 bSoldierClass, INT8 bEquipmentRating )
{
	OBJECTTYPE *pItem;
	//general rating information
	int bRating = 0;
	//numbers of items
	INT8 bAmmoClips = 0;
	INT8 bGrenades = 0;
	BOOLEAN fAttachment = FALSE;
	//item levels
	INT8 bWeaponClass = 0;
	INT8 bHelmetClass = 0;
	INT8 bVestClass = 0;
	INT8 bLeggingClass = 0;
	INT8 bAttachClass = 0;
	INT8 bGrenadeClass = 0;
	INT8 bKnifeClass = 0;
	INT8 bKitClass = 0;
	INT8 bMiscClass = 0;
	INT8 bBombClass = 0;
	//special weapons
	BOOLEAN fMortar = FALSE;
	BOOLEAN fGrenadeLauncher = FALSE;
	BOOLEAN fLAW = FALSE;
	INT32 i;
	UINT8 ubMaxSpecialWeaponRoll;


	Assert( pp );

	// kids don't get anything 'cause they don't have any weapon animations and the rest is inappropriate
	if ( ( pp->bBodyType == HATKIDCIV ) || ( pp->bBodyType == KIDCIV ) )
	{
		return;
	}


	if ( ( pp->bBodyType == TANK_NE ) || ( pp->bBodyType == TANK_NW ) || IsPlayerTankBody( pp->bBodyType ) )
	{
		EquipTank( pp );
		return;
	}

	if ( bSoldierClass == SOLDIER_CLASS_ELITE_HEAVY_MILITIA )
	{
		// fixed kit, the equipment rating doesn't matter
		EquipEliteHeavyMilitia( pp, RollEnemyEquipmentProgress( SOLDIER_CLASS_ELITE_MILITIA, bEquipmentRating ) );
		return;
	}

	if ( bSoldierClass == SOLDIER_CLASS_ELITE_HEAVY )
	{
		// enemy Elite Heavy (docs/enemy-elite-heavy-plan.md): fixed kit, LAWs or the mortar
		EquipEliteHeavyEnemy( pp, NextEnemyEliteHeavyGetsMortar(), RollEnemyEquipmentProgress( SOLDIER_CLASS_ELITE, bEquipmentRating ) );
		return;
	}


	Assert( ( ( bSoldierClass >= SOLDIER_CLASS_NONE ) && ( bSoldierClass <= SOLDIER_CLASS_ELITE_MILITIA ) ) || ( bSoldierClass == SOLDIER_CLASS_ELITE_HEAVY_MILITIA ) );
	bool const fByProgress = bSoldierClass != SOLDIER_CLASS_NONE; // civilians: no P, nothing chosen
	Assert( ( ( bEquipmentRating >= 0 ) && ( bEquipmentRating <= 4 ) ) || ( fByProgress && bEquipmentRating == NO_EQUIPMENT_LEVEL ) );


	// docs/enemy-equipment-progress-plan.md: the class comes from the soldier's P (E6, E13)
	// instead of type + level + difficulty modifier; the rules below stay the same
	int const iProgress = fByProgress ? RollEnemyEquipmentProgress(bSoldierClass, bEquipmentRating) : -1;
	INT8 const bProgressClass = fByProgress ? EnemyEquipmentClass(static_cast<UINT8>(iProgress)) : 0;

	switch( bSoldierClass )
	{
		case SOLDIER_CLASS_NONE:
			// ammo is here only so that civilians with pre-assigned ammo will get some clips for it!
			bAmmoClips = (INT8)(1 + Random( 2 ));

			// civilians get nothing, anyone who should get something should be preassigned by Linda
			break;

		case SOLDIER_CLASS_ADMINISTRATOR:
		case SOLDIER_CLASS_GREEN_MILITIA:
			bRating = bProgressClass;

			bWeaponClass = bRating;

			//Note:  in some cases the class of armour and/or helmet won't be high enough to make
			//       the lowest level.
			bVestClass = bRating;
			bHelmetClass = bRating;
			// no leggings

			if( Random( 2 ) )
				bKnifeClass = bRating;

			bAmmoClips = (INT8)(1 + Random( 2 ));

			if( bRating >= GOOD_ADMINISTRATOR_EQUIPMENT_RATING )
			{
				bAmmoClips++;

				bKitClass = bRating;
				bMiscClass = bRating;
			}

			if( bRating >= GREAT_ADMINISTRATOR_EQUIPMENT_RATING )
			{
				bGrenades = 1, bGrenadeClass = bRating;
			}

			if( ( bRating > MIN_EQUIPMENT_CLASS ) && bRating < MAX_EQUIPMENT_CLASS )
			{
				//Randomly decide if there is to be an upgrade of guns vs armour (one goes up, the other down)
				switch( Random( 5 ) )
				{
					case 0:
						bWeaponClass++, bVestClass--;
						break; //better gun, worse armour
					case 1:
						bWeaponClass--, bVestClass++;
						break; //worse gun, better armour
				}
			}
			break;

		case SOLDIER_CLASS_ARMY:
		case SOLDIER_CLASS_REG_MILITIA:
			//army guys tend to have a broad range of equipment
			bRating = bProgressClass;

			bWeaponClass = bRating;
			bVestClass = bRating;
			bHelmetClass = bRating;
			bGrenadeClass = bRating;

			if( ( bRating >= GOOD_ARMY_EQUIPMENT_RATING ) && ( Random( 100 ) < 33 ) )
			{
				fAttachment = TRUE;
				bAttachClass = bRating;
			}

			bAmmoClips = (INT8)(2 + Random( 2 ));

			if( bRating >= AVERAGE_ARMY_EQUIPMENT_RATING )
			{
				bGrenades = (INT8)Random( 2 );
				bKitClass = bRating;
				bMiscClass = bRating;
			}

			if( bRating >= GOOD_ARMY_EQUIPMENT_RATING )
			{
				bGrenades++;
			}

			if( bRating >= GREAT_ARMY_EQUIPMENT_RATING )
			{
				bGrenades++;

				bLeggingClass = bRating;

				if ( Chance( 25 ) )
				{
					bBombClass = bRating;
				}
			}

			if( Random( 2 ) )
				bKnifeClass = bRating;

			if( ( bRating > MIN_EQUIPMENT_CLASS ) && bRating < MAX_EQUIPMENT_CLASS )
			{
				switch( Random( 7 ) )
				{
					case 3:
						bWeaponClass++, bVestClass--;
						break; //better gun, worse armour
					case 4:
						bWeaponClass--, bVestClass++;
						break; //worse gun, better armour
					case 5:
						bVestClass++, bHelmetClass--;
						break; //better armour, worse helmet
					case 6:
						bVestClass--, bHelmetClass++;
						break; //worse armour, better helmet
				}
			}

			// if well-enough equipped, 1/5 chance of something really special
			if( ( bRating >= GREAT_ARMY_EQUIPMENT_RATING ) && ( Random( 100 ) < 20 ) )
			{
				//give this man a special weapon!  No mortars if underground, however
				ubMaxSpecialWeaponRoll = (!IsAutoResolveActive() && gWorldSector.z != 0) ? 6 : 7;
				switch ( Random ( ubMaxSpecialWeaponRoll ) )
				{
					case 0:
					case 1:
					case 2:
						if ( pp->bExpLevel >= 3 )
						{
							//grenade launcher
							fGrenadeLauncher = TRUE;
							bGrenades = 3 + (INT8)(Random( 3 )); //3-5
						}
						break;

					case 3:
					case 4:
					case 5:
						if ( pp->bExpLevel >= 4 )
						{
							// LAW rocket launcher
							fLAW = TRUE;
						}
						break;

					case 6:
						// one per team maximum!
						if ( ( pp->bExpLevel >= 5 ) && ( guiMortarsRolledByTeam < MAX_MORTARS_PER_TEAM ) )
						{
							//mortar
							fMortar = TRUE;
							guiMortarsRolledByTeam++;

							// the grenades will actually represent mortar shells in this case
							bGrenades = 2 + (INT8)(Random( 3 )); //2-4
							bGrenadeClass = MORTAR_GRENADE_CLASS;
						}
						break;
				}
			}
			break;

		case SOLDIER_CLASS_ELITE:
		case SOLDIER_CLASS_ELITE_MILITIA:
			bRating = bProgressClass;

			bWeaponClass = bRating;
			bHelmetClass = bRating;
			bVestClass = bRating;
			bLeggingClass = bRating;
			bAttachClass = bRating;
			bGrenadeClass = bRating;
			bKitClass = bRating;
			bMiscClass = bRating;

			if ( Chance( 25 ) )
			{
				bBombClass = bRating;
			}

			bAmmoClips = (INT8)(3 + Random( 2 ));
			bGrenades = (INT8)(1 + Random( 3 ));

			if( ( bRating >= AVERAGE_ELITE_EQUIPMENT_RATING ) && ( Random( 100 ) < 75 ) )
			{
				fAttachment = TRUE;
				bAttachClass = bRating;
			}

			if( Random( 2 ) )
				bKnifeClass = bRating;

			if( ( bRating > MIN_EQUIPMENT_CLASS ) && bRating < MAX_EQUIPMENT_CLASS )
			{
				switch( Random( 11 ) )
				{
					case 4:
						bWeaponClass++, bVestClass--;
						break;
					case 5:
						bWeaponClass--, bVestClass--;
						break;
					case 6:
						bVestClass++, bHelmetClass--;
						break;
					case 7:
						bGrenades += 2;
						break;
					case 8:
						bHelmetClass++;
						break;
					case 9:
						bVestClass++;
						break;
					case 10:
						bWeaponClass++;
						break;
				}
			}

			// if well-enough equipped, 1/3 chance of something really special
			if( ( bRating >= GOOD_ELITE_EQUIPMENT_RATING ) && ( Random( 100 ) < 33 ) )
			{
				//give this man a special weapon!  No mortars if underground, however
				ubMaxSpecialWeaponRoll = (!IsAutoResolveActive() && gWorldSector.z != 0) ? 6 : 7;
				switch ( Random ( ubMaxSpecialWeaponRoll ) )
				{
					case 0:
					case 1:
					case 2:
						//grenade launcher
						fGrenadeLauncher = TRUE;
						bGrenades = 4 + (INT8)(Random( 4 )); //4-7
						break;
					case 3:
					case 4:
					case 5:
						// LAW rocket launcher
						fLAW = TRUE;
						break;
					case 6:
						// one per team maximum!
						if ( guiMortarsRolledByTeam < MAX_MORTARS_PER_TEAM )
						{
							//mortar
							fMortar = TRUE;
							guiMortarsRolledByTeam++;

							// the grenades will actually represent mortar shells in this case
							bGrenades = 3 + (INT8)(Random( 5 )); //3-7
							bGrenadeClass = MORTAR_GRENADE_CLASS;
						}
						break;
				}
			}
			break;
	}

	for ( i = 0; i < NUM_INV_SLOTS; i++ )
	{
		//clear items, but only if they have write status.
		if( !(pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE) )
		{
			pp->Inv[ i ] = OBJECTTYPE{};
			pp->Inv[ i ].fFlags |= OBJECT_UNDROPPABLE;
		}
		else
		{
			//check to see what kind of item is here.  If we find a gun, for example, it'll make the
			//bWeaponClass negative to signify that a gun has already been specified, and later
			//code will use that to determine that and to pick ammo for it.
			pItem = &pp->Inv[ i ];
			if( !pItem )
				continue;
			switch( GCM->getItem(pItem->usItem)->getItemClass() )
			{
				case IC_GUN:
					if ( !IsRocketLauncher( pItem->usItem ) )
					{
						bWeaponClass *= -1;
					}
					else	// rocket launcher!
					{
						fLAW = FALSE;
					}
					break;
				case IC_AMMO:
					bAmmoClips = 0;
					break;
				case IC_BLADE:
				case IC_THROWING_KNIFE:
					bKnifeClass = 0;
					break;
				case IC_LAUNCHER:
					fGrenadeLauncher = FALSE;
					fMortar = FALSE;
					break;
				case IC_ARMOUR:
					if( i == HELMETPOS )
						bHelmetClass = 0;
					else if( i == VESTPOS )
						bVestClass = 0;
					else if( i == LEGPOS )
						bLeggingClass = 0;
					break;
				case IC_GRENADE:
					bGrenades = 0;
					bGrenadeClass = 0;
					break;
				case IC_MEDKIT:
				case IC_KIT:
					bKitClass = 0;
					break;
				case IC_MISC:
					bMiscClass = 0;
					break;
				case IC_BOMB:
					bBombClass = 0;
					break;
			}
		}
	}


	// special: militia shouldn't drop bombs
	if ( !( SOLDIER_CLASS_ENEMY( bSoldierClass ) ) )
	{
		bBombClass = 0;
	}


	// docs/explosives-plan.md stage 8 (H1): the weapon of the rolled kind by tiers; below
	// the kind's lowest tier none (a launcher's grenades become hand grenades, a mortar's
	// shells nothing)
	UINT16 usLauncher       = NOTHING; // grenade launcher or mortar
	UINT16 usRocketLauncher = NOTHING;
	if (fGrenadeLauncher)
	{
		usLauncher = PickEnemyHeavyWeapon(HeavyWeaponKind::GRENADE_LAUNCHER, iProgress, false);
	}
	if (fMortar)
	{
		usLauncher = PickEnemyHeavyWeapon(HeavyWeaponKind::MORTAR, iProgress, false);
		if (usLauncher == NOTHING) bGrenades = 0;
	}
	if (fLAW)
	{
		usRocketLauncher = PickEnemyHeavyWeapon(HeavyWeaponKind::ROCKET_LAUNCHER, iProgress, false);
	}

	//Now actually choose the equipment!
	ChooseWeaponForSoldierCreateStruct( pp, bWeaponClass, bAmmoClips, bAttachClass, fAttachment, iProgress, bProgressClass );
	ChooseGrenadesForSoldierCreateStruct( pp, bGrenades, bGrenadeClass, usLauncher, iProgress, bProgressClass );
	ChooseArmourForSoldierCreateStruct( pp, bHelmetClass, bVestClass, bLeggingClass, iProgress, bProgressClass );
	ChooseSpecialWeaponsForSoldierCreateStruct( pp, bKnifeClass, usLauncher, usRocketLauncher, iProgress, bProgressClass );
	ChooseFaceGearForSoldierCreateStruct( pp );
	ChooseKitsForSoldierCreateStruct( pp, bKitClass, iProgress, bProgressClass );
	ChooseMiscGearForSoldierCreateStruct( pp, bMiscClass, iProgress, bProgressClass );
	ChooseBombsForSoldierCreateStruct( pp, bBombClass, iProgress, bProgressClass );
	ChooseLocationSpecificGearForSoldierCreateStruct( pp );
	LimitLoadToStrength( *pp );
	RandomlyChooseWhichItemsAreDroppable( pp, bSoldierClass );
}


static BOOLEAN PlaceObjectInSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, OBJECTTYPE* pObject);
static UINT16 SelectStandardArmyGun(UINT8 uiGunLevel);


// ELITE_HEAVY militia may carry up to this percentage of what their strength allows
#define ELITE_HEAVY_MILITIA_MAX_LOAD_PERCENT 100
// ...their ammunition (more LAWs, mortar shells) only in this many big pockets
// (BIGPOCK1POS on); the last big pocket stays free for the militia man's own use
#define ELITE_HEAVY_MILITIA_AMMO_BIG_POCKETS 9
// ...and everything of theirs is in perfect condition at the start
#define ELITE_HEAVY_MILITIA_ITEM_STATUS 100

// What the soldier would carry, the same way CalculateCarriedWeight() counts it
static grams CarriedWeight(SOLDIERCREATE_STRUCT const* const pp)
{
	grams total = 0;
	for (OBJECTTYPE const& o : pp->Inv)
	{
		if (o.usItem == NOTHING) continue;
		grams weight = Weight(o);
		if (GCM->getItem(o.usItem)->getPerPocket() > 1 || GCM->getItem(o.usItem)->isGun()) weight *= o.ubNumberOfObjects;
		total += weight;
	}
	return total;
}

// The weight limit for this strength, the same formula as CalculateCarriedWeight() uses
static grams MaxLoadOfStrength(UINT32 strength)
{
	if (strength > 80) strength += strength - 80;
	return (grams)(strength * 500);
}

static grams MaxLoad(SOLDIERCREATE_STRUCT const* const pp, UINT32 const percent)
{
	return MaxLoadOfStrength(pp->bStrength) * percent / 100;
}

UINT32 CarriedLoadPercent(SOLDIERCREATE_STRUCT const& pp)
{
	return (UINT32)(100 * CarriedWeight(&pp) / std::max<UINT32>(MaxLoad(&pp, 100), 1));
}


// What a generated soldier gets beside his gun only as far as his strength carries it
// (100%, no penalty): an overloaded man runs out of breath after a few tiles and hardly
// gets it back (docs/enemy-equipment-progress-plan.md, section 8). First go the spare
// magazines, the heaviest first (the M134's belts of 33 kg took him to 5 times his load),
// then the second heavy weapon with its ammunition (a mortar beside a minigun). The loaded
// gun stays, and so does everything the map gives him.
static void LimitLoadToStrength(SOLDIERCREATE_STRUCT& pp)
{
	if (pp.bStrength <= 0) return; // not known

	auto const heaviest = [&pp](auto const& wanted) -> OBJECTTYPE*
	{
		OBJECTTYPE* found = nullptr;
		for (OBJECTTYPE& o : pp.Inv)
		{
			if (&o == &pp.Inv[HANDPOS] || o.usItem == NOTHING || o.fFlags & OBJECT_NO_OVERWRITE || !wanted(o)) continue;
			if (!found || Weight(o) > Weight(*found)) found = &o;
		}
		return found;
	};
	auto const remove = [](OBJECTTYPE& o, int const left)
	{
		if (left > 0)
		{
			RemoveObjFrom(&o, static_cast<UINT8>(left));
			return;
		}
		DeleteObj(&o);
		o.fFlags |= OBJECT_UNDROPPABLE; // as every empty slot
	};

	while (CarriedLoadPercent(pp) > 100)
	{
		OBJECTTYPE* const magazines = heaviest([](OBJECTTYPE const& o) { return GCM->getItem(o.usItem)->isAmmo(); });
		if (!magazines) break;
		remove(*magazines, magazines->ubNumberOfObjects - 1);
	}

	while (CarriedLoadPercent(pp) > 100)
	{
		OBJECTTYPE* const launcher = heaviest([](OBJECTTYPE const& o)
			{ return IsMortar(o.usItem) || IsRocketLauncher(o.usItem) || IsGrenadeLauncher(o.usItem); });
		if (!launcher) break;
		UINT16 const usLauncher = launcher->usItem;
		remove(*launcher, 0);
		while (OBJECTTYPE* const shells = heaviest([usLauncher](OBJECTTYPE const& o) { return ValidLaunchable(o.usItem, usLauncher); }))
		{
			remove(*shells, 0);
		}
	}
}

// ELITE_HEAVY militia: Spectra helmet and vest (both treated with Compound 18, ceramic plates on
// the vest), gas mask, UV goggles and exactly ONE heavy weapon
// (mortar or LAW, equal chances) in the hand, with as much of its ammunition (mortar shells, more
// LAWs) as fits into ELITE_HEAVY_MILITIA_MAX_LOAD_PERCENT of the strength limit (the rest of the
// equipment included) and into the first ELITE_HEAVY_MILITIA_AMMO_BIG_POCKETS big pockets (as many
// per pocket as a soldier's big pocket takes).  Nothing else.
static void EquipEliteHeavyMilitia(SOLDIERCREATE_STRUCT* const pp, int const progress)
{
	CreateItem(SPECTRA_HELMET_18, ELITE_HEAVY_MILITIA_ITEM_STATUS, &pp->Inv[HELMETPOS]);
	pp->Inv[HELMETPOS].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem(SPECTRA_VEST_18, ELITE_HEAVY_MILITIA_ITEM_STATUS, &pp->Inv[VESTPOS]);
	pp->Inv[VESTPOS].fFlags |= OBJECT_UNDROPPABLE;
	{
		OBJECTTYPE Plates;
		CreateItem(CERAMIC_PLATES, ELITE_HEAVY_MILITIA_ITEM_STATUS, &Plates);
		Plates.fFlags |= OBJECT_UNDROPPABLE;
		AttachObject(NULL, &pp->Inv[VESTPOS], &Plates);
	}

	CreateItem(GASMASK, ELITE_HEAVY_MILITIA_ITEM_STATUS, &pp->Inv[HEAD1POS]);
	pp->Inv[HEAD1POS].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem(UVGOGGLES, ELITE_HEAVY_MILITIA_ITEM_STATUS, &pp->Inv[HEAD2POS]);
	pp->Inv[HEAD2POS].fFlags |= OBJECT_UNDROPPABLE;

	// one heavy weapon, equal chances; in the hand; the weapon of the kind by progress
	// (docs/explosives-plan.md stage 8, H5)
	bool const   fMortar  = Random(2) == 0;
	UINT16       usWeapon = PickEnemyHeavyWeapon(fMortar ? HeavyWeaponKind::MORTAR : HeavyWeaponKind::ROCKET_LAUNCHER, progress, true);
	if (usWeapon == NOTHING) usWeapon = fMortar ? MORTAR : ROCKET_LAUNCHER;
	UINT16 const usAmmo   = HeavyWeaponAmmo(usWeapon, progress); // a single-use launcher's "ammunition" is more of them
	INT8 const bWeaponStatus = ELITE_HEAVY_MILITIA_ITEM_STATUS;
	CreateItem(usWeapon, bWeaponStatus, &pp->Inv[HANDPOS]);
	pp->Inv[HANDPOS].fFlags |= OBJECT_UNDROPPABLE;
	LoadEnemyRocketLauncher(pp->Inv[HANDPOS], usAmmo, ELITE_HEAVY_MILITIA_ITEM_STATUS);
	if (usAmmo == NOTHING)
	{
		RandomlyChooseWhichItemsAreDroppable(pp, SOLDIER_CLASS_ELITE_HEAVY_MILITIA);
		return;
	}
	bool const fAmmoIsWeapon = GCM->getItem(usAmmo)->isWeapon();

	// the ammunition: pocket by pocket, as much as the weight limit allows
	grams const max_load = MaxLoad(pp, ELITE_HEAVY_MILITIA_MAX_LOAD_PERCENT);
	grams       load     = CarriedWeight(pp);
	OBJECTTYPE  One;
	CreateItem(usAmmo, 100, &One);
	grams const unit     = Weight(One);
	for (INT8 slot = BIGPOCK1POS; slot != BIGPOCK1POS + ELITE_HEAVY_MILITIA_AMMO_BIG_POCKETS; ++slot)
	{
		OBJECTTYPE& o = pp->Inv[slot];
		if (o.usItem != NOTHING) continue;

		// how many fit into this pocket (a launcher doesn't stack), and into the weight limit
		int per_pocket = 1;
		if (!fAmmoIsWeapon)
		{
			per_pocket = std::min(int(ApplyBigPerPocketOverride(usAmmo, slot, ItemSlotLimit(usAmmo, slot))), int(MAX_OBJECTS_PER_SLOT));
			per_pocket = std::max(per_pocket, 1);
		}
		int const by_weight = unit > 0 ? (max_load - load) / unit : per_pocket;
		int const n         = std::min(per_pocket, by_weight);
		if (n <= 0) break;

		if (fAmmoIsWeapon)
		{
			CreateItem(usAmmo, bWeaponStatus, &o);
		}
		else
		{
			CreateItems(usAmmo, ELITE_HEAVY_MILITIA_ITEM_STATUS, (UINT8)n, &o);
		}
		o.fFlags |= OBJECT_UNDROPPABLE;
		load     += n * unit;
	}

	RandomlyChooseWhichItemsAreDroppable(pp, SOLDIER_CLASS_ELITE_HEAVY_MILITIA);
}


// n pieces of usItem into the free pockets from bFirst to bLast, as many per pocket as fit;
// returns how many did not fit
static int PutIntoPockets(SOLDIERCREATE_STRUCT* const pp, UINT16 const usItem, int n, INT8 const bFirst, INT8 const bLast)
{
	for (INT8 slot = bFirst; slot <= bLast && n > 0; ++slot)
	{
		OBJECTTYPE& o = pp->Inv[slot];
		if (o.usItem != NOTHING) continue;
		int per = 1; // guns and LAWs: one per pocket
		if (!GCM->getItem(usItem)->isWeapon())
		{
			per = std::min(int(ApplyBigPerPocketOverride(usItem, slot, ItemSlotLimit(usItem, slot))), int(MAX_OBJECTS_PER_SLOT));
			per = std::max(per, 1);
		}
		int const k = std::min(per, n);
		CreateItems(usItem, 100, (UINT8)k, &o);
		o.fFlags |= OBJECT_UNDROPPABLE;
		n -= k;
	}
	return n;
}


// Enemy Elite Heavy (docs/enemy-elite-heavy-plan.md, section 6): plain Spectra helmet, vest with
// ceramic plates and leggings, gas mask, UV goggles; a rocket launcher (3 single-use ones, or a
// reloadable one loaded with 2 more warheads) or a mortar with 3 shells, by progress
// (docs/explosives-plan.md stage 8, H5); a loaded FN Minimi with 2 magazines, used only once the
// heavy weapon is spent. Everything at 100%.
void EquipEliteHeavyEnemy(SOLDIERCREATE_STRUCT* const pp, bool const fMortar, int const progress)
{
	CreateItem(SPECTRA_HELMET, 100, &pp->Inv[HELMETPOS]);
	pp->Inv[HELMETPOS].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem(SPECTRA_VEST, 100, &pp->Inv[VESTPOS]);
	pp->Inv[VESTPOS].fFlags |= OBJECT_UNDROPPABLE;
	{
		OBJECTTYPE Plates;
		CreateItem(CERAMIC_PLATES, 100, &Plates);
		Plates.fFlags |= OBJECT_UNDROPPABLE;
		AttachObject(NULL, &pp->Inv[VESTPOS], &Plates);
	}
	CreateItem(SPECTRA_LEGGINGS, 100, &pp->Inv[LEGPOS]);
	pp->Inv[LEGPOS].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem(GASMASK, 100, &pp->Inv[HEAD1POS]);
	pp->Inv[HEAD1POS].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem(UVGOGGLES, 100, &pp->Inv[HEAD2POS]);
	pp->Inv[HEAD2POS].fFlags |= OBJECT_UNDROPPABLE;

	// the heavy weapon in the hand, its ammunition first in the big pockets (the AI
	// takes the next launcher or warhead from there before it ever finds the Minimi)
	UINT16 usWeapon = PickEnemyHeavyWeapon(fMortar ? HeavyWeaponKind::MORTAR : HeavyWeaponKind::ROCKET_LAUNCHER, progress, true);
	if (usWeapon == NOTHING) usWeapon = fMortar ? MORTAR : ROCKET_LAUNCHER;
	UINT16 const usAmmo = HeavyWeaponAmmo(usWeapon, progress);
	CreateItem(usWeapon, 100, &pp->Inv[HANDPOS]);
	pp->Inv[HANDPOS].fFlags |= OBJECT_UNDROPPABLE;
	LoadEnemyRocketLauncher(pp->Inv[HANDPOS], usAmmo, 100);
	if (usAmmo != NOTHING) PutIntoPockets(pp, usAmmo, fMortar ? 3 : 2, BIGPOCK1POS, BIGPOCK10POS);

	// the backup weapon (loaded) and two magazines
	PutIntoPockets(pp, MINIMI, 1, BIGPOCK1POS, BIGPOCK10POS);
	UINT16 const usMag = DefaultMagazine(MINIMI);
	if (usMag != NOTHING) PutIntoPockets(pp, usMag, 2, SMALLPOCK1POS, NUM_INV_SLOTS - 1);

	RandomlyChooseWhichItemsAreDroppable(pp, SOLDIER_CLASS_ELITE_HEAVY);
}


void GiveEnemyOnlyHeavyWeapon(SOLDIERTYPE& s, UINT16 const usWeapon)
{
	for (OBJECTTYPE& o : s.inv)
	{
		if (o.usItem == NOTHING) continue;
		switch (GCM->getItem(o.usItem)->getItemClass())
		{
			case IC_GUN:
			case IC_BLADE:
			case IC_THROWING_KNIFE:
			case IC_LAUNCHER:
			case IC_AMMO:
			case IC_GRENADE:
			case IC_BOMB:
				DeleteObj(&o);
				break;
			default:
				break;
		}
	}

	// the hand may still hold something else (a kit...): it goes
	DeleteObj(&s.inv[HANDPOS]);
	CreateItem(usWeapon, 100, &s.inv[HANDPOS]);

	// the ammunition by progress (docs/explosives-plan.md stage 8, H3, H5); a
	// single-use launcher's "ammunition" is more of them, a reloadable one comes loaded
	UINT16 const usAmmo = HeavyWeaponAmmo(usWeapon, GameProgressPercentage());
	LoadEnemyRocketLauncher(s.inv[HANDPOS], usAmmo, 100);
	if (usAmmo == NOTHING) return;
	bool const fAmmoIsWeapon = GCM->getItem(usAmmo)->isWeapon();
	bool ammo_given = false;
	for (INT8 slot = BIGPOCK1POS; slot <= BIGPOCK10POS; ++slot)
	{
		OBJECTTYPE& o = s.inv[slot];
		if (o.usItem != NOTHING) continue;

		int per_pocket = 1; // a launcher doesn't stack
		if (!fAmmoIsWeapon)
		{
			per_pocket = std::min(int(ApplyBigPerPocketOverride(usAmmo, slot, ItemSlotLimit(usAmmo, slot))), int(MAX_OBJECTS_PER_SLOT));
			per_pocket = std::max(per_pocket, 1);
		}
		// as many as the strength carries
		int n = per_pocket;
		for (; n > 0; --n)
		{
			CreateItems(usAmmo, 100, (UINT8)n, &o);
			if (CalculateCarriedWeight(&s) <= 100) break;
		}
		if (n == 0)
		{
			DeleteObj(&o);
			break;
		}
		ammo_given = true;
	}

	// a mortar always gets a few shells, even over the weight limit
	if (IsMortar(usWeapon) && !ammo_given)
	{
		for (INT8 slot = BIGPOCK1POS; slot <= BIGPOCK10POS; ++slot)
		{
			if (s.inv[slot].usItem != NOTHING) continue;
			CreateItems(usAmmo, 100, 2, &s.inv[slot]);
			break;
		}
	}
}


//When using the class values, they should all range from 0-11, 0 meaning that there will be no
//selection for that particular type of item, and 1-11 means to choose an item if possible.  1 is
//the worst class of item, while 11 is the best.
// iProgress: the soldier's P, -1 = a civilian, who gets no equipment chosen (docs/enemy-equipment-progress-plan.md)
// docs/enemy-ammo-chances-plan.md (A5): a gun loaded with this magazine type instead of
// its default one; the rounds in it stay (the magazine sizes are the same)
static void LoadGunWithMagazine(OBJECTTYPE& gun, UINT16 const usMagazine)
{
	if (usMagazine == NOTHING || !GCM->getItem(gun.usItem)->isGun()) return;
	if (gun.usGunAmmoItem == NOTHING) return; // rocket launcher, tank cannon: no magazine
	gun.usGunAmmoItem = usMagazine;
	gun.ubGunAmmoType = GCM->getItem(usMagazine)->asAmmo()->ammoType->index;
}


static void ChooseWeaponForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bWeaponClass, INT8 bAmmoClips, INT8 bAttachClass, BOOLEAN fAttachment, int const iProgress, INT8 const bProgressClass)
{
	OBJECTTYPE Object;
	UINT16 usGunIndex = 0;
	UINT16 usAmmoIndex = 0;
	UINT16 usAttachIndex = 0;
	int bStatus;
	// docs/enemy-ammo-chances-plan.md (A1): the ammo row by the soldier's equipment
	// progress, the game progress when it is not rolled
	UINT8 const ubAmmoProgress = static_cast<UINT8>(iProgress >= 0 ? iProgress : GameProgressPercentage());

	// Choose weapon:
	// WEAPONS are very important, and are therefore handled differently using special pre-generated tables.
	// It was requested that enemies use only a small subset of guns with a lot duplication of the same gun type.

	// if gun was pre-selected (rcvd negative weapon class) and needs ammo
	if( bWeaponClass < 0 && bAmmoClips )
	{
		//Linda has added a specific gun to the merc's inventory, but no ammo.  So, we
		//will choose ammunition that works with the gun.
		for( UINT16 i = 0; i < NUM_INV_SLOTS; i++ )
		{
			if( GCM->getItem(pp->Inv[ i ].usItem)->getItemClass() == IC_GUN )
			{
				usGunIndex = pp->Inv[ i ].usItem;
				usAmmoIndex = EnemyMagazineForGun(usGunIndex, ubAmmoProgress);
				LoadGunWithMagazine(pp->Inv[i], usAmmoIndex); // A5: loaded like the spare ones

				if ( usGunIndex == ROCKET_RIFLE )
				{
					pp->Inv[ i ].ubImprintID = (NO_PROFILE + 1);
				}

				break;
			}
		}
		if( bAmmoClips && usAmmoIndex )
		{
			CreateItems( usAmmoIndex, 100, bAmmoClips, &Object );
			Object.fFlags |= OBJECT_UNDROPPABLE;
			PlaceObjectInSoldierCreateStruct( pp, &Object );
		}

		return;
	}

	if (bWeaponClass < 1)
		return; //empty handed / pre-selected

	// reduce anything over 11 to 11
	if (bWeaponClass > ARMY_GUN_LEVELS)
	{
		bWeaponClass = ARMY_GUN_LEVELS;
	}


	// stage 3: the gun from the catalogue by enemyUseUnlockAtProgress tiers (E12); the old
	// better-gun/worse-gun trade-off of one class moves P by 10 points
	int const iGunProgress = std::clamp(iProgress + (bWeaponClass - bProgressClass) * 10, 0, 100);
	usGunIndex = SelectEnemyGunByProgress(iGunProgress);
	if (usGunIndex == NOTHING)
	{
		// the weapon class here ranges from 1 to 11, so subtract 1 to get a gun level
		usGunIndex = SelectStandardArmyGun( (UINT8) (bWeaponClass - 1));
	}


	if( bAmmoClips )
	{
		//We have a gun, so choose ammo clips

		// docs/enemy-ammo-chances-plan.md: one roll by the chance table
		usAmmoIndex = EnemyMagazineForGun(usGunIndex, ubAmmoProgress);
	}

	//Choose attachment
	if (bAttachClass && fAttachment)
	{
		// stage 4: valid attachments of this gun by enemyUseUnlockAtProgress tiers
		std::vector<UINT16> candidates;
		for (auto pItem : GCM->getItems())
		{
			if (pItem->getItemClass() == IC_MISC && ValidAttachment(pItem->getItemIndex(), usGunIndex)) candidates.push_back(pItem->getItemIndex());
		}
		usAttachIndex = PickEnemyItemByProgress(candidates, CategoryProgress(iProgress, bAttachClass, bProgressClass));
	}
	//Now, we have chosen all of the correct items.  Now, we will assign them into the slots.
	//Because we are dealing with enemies, automatically give them full ammo in their weapon.
	if( !(pp->Inv[ HANDPOS ].fFlags & OBJECT_NO_OVERWRITE) )
	{
		switch( pp->ubSoldierClass )
		{
			case SOLDIER_CLASS_ADMINISTRATOR:
			case SOLDIER_CLASS_ARMY:
			case SOLDIER_CLASS_GREEN_MILITIA:
			case SOLDIER_CLASS_REG_MILITIA:
				//Admins/Troops: 60-75% + 1% every 4% progress
				bStatus = 60 + Random(16);
				bStatus += iProgress / 4;
				bStatus = std::min(100, bStatus);
				break;
			case SOLDIER_CLASS_ELITE:
			case SOLDIER_CLASS_ELITE_MILITIA:
				//85-90% +  1% every 10% progress
				bStatus = 85 + Random(6);
				bStatus += iProgress / 10;
				bStatus = std::min(100, bStatus);
				break;
			default:
				bStatus = 50 + Random(51);
				break;
		}
		// don't allow it to be lower than marksmanship, we don't want it to affect their chances of hitting
		bStatus = std::max(int(pp->bMarksmanship), bStatus);
		bStatus = std::max(bStatus, (int) gamepolicy(enemy_weapon_minimal_status));

		CreateItem( usGunIndex, bStatus, &(pp->Inv[ HANDPOS ]) );
		pp->Inv[ HANDPOS ].fFlags |= OBJECT_UNDROPPABLE;
		// A5, A6: loaded with the same magazine type as the spare ones
		LoadGunWithMagazine(pp->Inv[HANDPOS], usAmmoIndex);

		// Rocket Rifles must come pre-imprinted, in case carrier gets killed without getting a shot off
		if ( usGunIndex == ROCKET_RIFLE )
		{
			pp->Inv[ HANDPOS ].ubImprintID = (NO_PROFILE + 1);
		}
	}
	else
	{
		//slot locked, so don't add any attachments to it!
		usAttachIndex = 0;
	}
	//Ammo
	if( bAmmoClips && usAmmoIndex )
	{
		CreateItems( usAmmoIndex, 100, bAmmoClips, &Object );
		Object.fFlags |= OBJECT_UNDROPPABLE;
		PlaceObjectInSoldierCreateStruct( pp, &Object );
	}
	if( usAttachIndex )
	{
		CreateItem( usAttachIndex, 100, &Object );
		Object.fFlags |= OBJECT_UNDROPPABLE;
		AttachObject( NULL, &(pp->Inv[ HANDPOS ]), &Object );
	}
}


static void ChooseGrenadesForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bGrenades, INT8 bGrenadeClass, UINT16 const usLauncher, int const iProgress, INT8 const bProgressClass)
{
	OBJECTTYPE Object;
	if (bGrenades == 0 || bGrenadeClass == 0 || iProgress < 0) return;

	// stage 5: bGrenades grenades (the count of the old rules), each one by
	// enemyUseUnlockAtProgress tiers among hand grenades, grenade launcher grenades
	// or mortar shells
	bool const fMortar = bGrenadeClass == MORTAR_GRENADE_CLASS;
	std::vector<UINT16> const candidates = EnemyGrenadeCandidates(usLauncher);
	int const progress = fMortar ? iProgress : CategoryProgress(iProgress, bGrenadeClass, bProgressClass);
	UINT8 const ubBase = fMortar ? 80 : (UINT8) std::min(45 + bGrenadeClass * 5, 90);
	UINT8 const ubVariation = 101 - ubBase;

	std::map<UINT16, UINT8> counts;
	for (INT8 i = 0; i < bGrenades; ++i)
	{
		// B2: a grenade launcher or a mortar always gets something to fire;
		// hand grenades below their lowest tier: none
		UINT16 const usPick = PickEnemyItemByProgress(candidates, progress, usLauncher != NOTHING);
		if (usPick == NOTHING) break;
		++counts[usPick];
	}
	for (auto const& [usType, ubCount] : counts)
	{
		CreateItems(usType, (INT8)(ubBase + Random(ubVariation)), ubCount, &Object);
		Object.fFlags |= OBJECT_UNDROPPABLE;
		PlaceObjectInSoldierCreateStruct(pp, &Object);
	}
}


// stage 4: one armour slot by enemyUseUnlockAtProgress tiers
static void ChooseArmourPieceByProgress(SOLDIERCREATE_STRUCT* const pp, UINT8 const armourClass, int const slot, int const progress)
{
	std::vector<UINT16> candidates;
	for (auto pItem : GCM->getItems())
	{
		if (pItem->isArmour() && pItem->asArmour()->getArmourClass() == armourClass) candidates.push_back(pItem->getItemIndex());
	}
	UINT16 const usItem = PickEnemyItemByProgress(candidates, progress);
	if (usItem == NOTHING || pp->Inv[slot].fFlags & OBJECT_NO_OVERWRITE) return;

	CreateItem(usItem, (INT8)(70 + Random(31)), &(pp->Inv[slot]));
	pp->Inv[slot].fFlags |= OBJECT_UNDROPPABLE;

	if (armourClass == ARMOURCLASS_VEST && (usItem == KEVLAR_VEST || usItem == SPECTRA_VEST))
	{
		// ceramic plates, more likely the further the soldier's P is above the vest's tier
		// (the old 15% per class); only once the plates' own tier is reached
		ItemModel const* const plates = GCM->getItem(CERAMIC_PLATES);
		int const chance = 15 * (progress - GCM->getItem(usItem)->getEnemyUseUnlockAtProgress()) / 10;
		if (plates->hasEnemyUseUnlock() && plates->getEnemyUseUnlockAtProgress() <= progress && (int)Random(100) < chance)
		{
			OBJECTTYPE Object;
			CreateItem(CERAMIC_PLATES, (INT8)(70 + Random(31)), &Object);
			Object.fFlags |= OBJECT_UNDROPPABLE;
			AttachObject(NULL, &(pp->Inv[slot]), &Object);
		}
	}
}


static void ChooseArmourForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bHelmetClass, INT8 bVestClass, INT8 bLeggingsClass, int const iProgress, INT8 const bProgressClass)
{
	if (bHelmetClass   > 0) ChooseArmourPieceByProgress(pp, ARMOURCLASS_HELMET,   HELMETPOS, CategoryProgress(iProgress, bHelmetClass,   bProgressClass));
	if (bVestClass     > 0) ChooseArmourPieceByProgress(pp, ARMOURCLASS_VEST,     VESTPOS,   CategoryProgress(iProgress, bVestClass,     bProgressClass));
	if (bLeggingsClass > 0) ChooseArmourPieceByProgress(pp, ARMOURCLASS_LEGGINGS, LEGPOS,    CategoryProgress(iProgress, bLeggingsClass, bProgressClass));
}


// a drum launcher (docs/explosives-plan.md E3, stage 8 H3) takes as many grenades of one
// kind as fit, from the biggest stack the soldier got; the rest stay in the pockets
static void FillEnemyLauncherDrum(SOLDIERCREATE_STRUCT* const pp, OBJECTTYPE& launcher)
{
	if (LauncherDrumSize(launcher.usItem) <= 1) return;
	INT8 best = NO_SLOT;
	for (INT8 i = 0; i < NUM_INV_SLOTS; ++i)
	{
		OBJECTTYPE const& o = pp->Inv[i];
		if (o.usItem == NOTHING || !ValidLaunchable(o.usItem, launcher.usItem)) continue;
		if (best == NO_SLOT || o.ubNumberOfObjects > pp->Inv[best].ubNumberOfObjects) best = i;
	}
	if (best != NO_SLOT) AttachObject(NULL, &launcher, &pp->Inv[best]);
}


// a reloadable rocket launcher (E4) gets its first warhead loaded
static void LoadEnemyRocketLauncher(OBJECTTYPE& launcher, UINT16 const usWarhead, INT8 const bStatus)
{
	if (usWarhead == NOTHING || !IsReloadableRocketLauncher(launcher.usItem)) return;
	OBJECTTYPE warhead;
	CreateItem(usWarhead, bStatus, &warhead);
	AttachObject(NULL, &launcher, &warhead);
}


static void ChooseSpecialWeaponsForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bKnifeClass, UINT16 const usLauncher, UINT16 const usRocketLauncher, int const iProgress, INT8 const bProgressClass)
{
	UINT16 usKnifeIndex = 0;
	OBJECTTYPE Object;

	if (bKnifeClass > 0)
	{
		// stage 4: knives by enemyUseUnlockAtProgress tiers
		std::vector<UINT16> candidates;
		for (auto pItem : GCM->getItems())
		{
			auto const itemClass = pItem->getItemClass();
			if (itemClass == IC_BLADE || itemClass == IC_THROWING_KNIFE) candidates.push_back(pItem->getItemIndex());
		}
		usKnifeIndex = PickEnemyItemByProgress(candidates, CategoryProgress(iProgress, bKnifeClass, bProgressClass));
	}

	if( usKnifeIndex )
	{
		CreateItem( usKnifeIndex, (INT8)(70 + Random( 31 )), &Object );
		Object.fFlags |= OBJECT_UNDROPPABLE;
		PlaceObjectInSoldierCreateStruct( pp, &Object );
	}

	if (usLauncher != NOTHING)
	{
		// make sure we're not distributing mortars underground!
		Assert(!IsMortar(usLauncher) || IsAutoResolveActive() || gWorldSector.z == 0);

		// give the grenade launcher or the mortar; a drum is filled from the grenades
		CreateItem( usLauncher, (INT8)(50 + Random( 51 )), &Object );
		Object.fFlags |= OBJECT_UNDROPPABLE;
		FillEnemyLauncherDrum( pp, Object );
		PlaceObjectInSoldierCreateStruct( pp, &Object );
	}

	if (usRocketLauncher != NOTHING)
	{
		// give the rocket launcher; a reloadable one is loaded and gets 1-2 more warheads
		CreateItem( usRocketLauncher, (INT8)(50 + Random( 51 )), &Object );
		Object.fFlags |= OBJECT_UNDROPPABLE;
		UINT16 const usWarhead = IsReloadableRocketLauncher( usRocketLauncher ) ? HeavyWeaponAmmo( usRocketLauncher, iProgress ) : UINT16(NOTHING);
		LoadEnemyRocketLauncher( Object, usWarhead, (INT8)(80 + Random( 21 )) );
		PlaceObjectInSoldierCreateStruct( pp, &Object );
		if (usWarhead != NOTHING)
		{
			CreateItems( usWarhead, (INT8)(80 + Random( 21 )), (UINT8)(1 + Random( 2 )), &Object );
			Object.fFlags |= OBJECT_UNDROPPABLE;
			PlaceObjectInSoldierCreateStruct( pp, &Object );
		}
	}
}


static void ChooseFaceGearForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp)
{
	INT32 i;
	INT8 bDifficultyRating = CalcDifficultyModifier( pp->ubSoldierClass );

	if (gWorldSector == tixa && StrategicMap[tixa.AsStrategicIndex()].fEnemyControlled)
	{
		//Tixa is a special case that is handled differently.
		return;
	}

	//Look for any face item in the big pocket positions (the only place they can be added in the editor)
	//If any are found, then don't assign any
	for( i = BIGPOCK1POS; i < BIGPOCK10POS; i++ )
	{
		if( GCM->getItem(pp->Inv[ i ].usItem)->getItemClass() == IC_FACE )
		{
			return;
		}
	}

	//KM: (NEW)
	//Note the lack of overwritable item checking here.  This is because faceitems are not
	//supported in the editor, hence they can't have this status.
	switch( pp->ubSoldierClass )
	{
		case SOLDIER_CLASS_ELITE:
		case SOLDIER_CLASS_ELITE_MILITIA:
			//All elites get a gasmask and either night goggles or uv goggles.
			if( Chance( 75 ) )
			{
				CreateItem( GASMASK, (INT8)(70+Random(31)), &(pp->Inv[ HEAD1POS ]) );
				pp->Inv[ HEAD1POS ].fFlags |= OBJECT_UNDROPPABLE;
			}
			else
			{
				CreateItem( EXTENDEDEAR, (INT8)(70+Random(31)), &(pp->Inv[ HEAD1POS ]) );
				pp->Inv[ HEAD1POS ].fFlags |= OBJECT_UNDROPPABLE;
			}
			if( Chance( 75 ) )
			{
				CreateItem( NIGHTGOGGLES, (INT8)(70+Random(31)), &(pp->Inv[ HEAD2POS ]) );
				pp->Inv[ HEAD2POS ].fFlags |= OBJECT_UNDROPPABLE;
			}
			else
			{
				CreateItem( UVGOGGLES, (INT8)(70+Random(31)), &(pp->Inv[ HEAD2POS ]) );
				pp->Inv[ HEAD2POS ].fFlags |= OBJECT_UNDROPPABLE;
			}
			break;
		case SOLDIER_CLASS_ARMY:
		case SOLDIER_CLASS_REG_MILITIA:
			if( Chance( bDifficultyRating / 2 ) )
			{
				//chance of getting a face item
				if( Chance( 50 ) )
				{
					CreateItem( GASMASK, (INT8)(70+Random(31)), &(pp->Inv[ HEAD1POS ]) );
					pp->Inv[ HEAD1POS ].fFlags |= OBJECT_UNDROPPABLE;
				}
				else
				{
					CreateItem( NIGHTGOGGLES, (INT8)(70+Random(31)), &(pp->Inv[ HEAD1POS ]) );
					pp->Inv[ HEAD1POS ].fFlags |= OBJECT_UNDROPPABLE;
				}
			}
			if( Chance( bDifficultyRating / 3 ) )
			{
				//chance of getting a extended ear
				CreateItem( EXTENDEDEAR, (INT8)(70+Random(31)), &(pp->Inv[ HEAD2POS ]) );
				pp->Inv[ HEAD2POS ].fFlags |= OBJECT_UNDROPPABLE;
			}
			break;
		case SOLDIER_CLASS_ADMINISTRATOR:
		case SOLDIER_CLASS_GREEN_MILITIA:
			break;
	}
}


static void ChooseKitsForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bKitClass, int const iProgress, INT8 const bProgressClass)
{
	OBJECTTYPE Object;
	UINT16 usKitItem = 0;


	// we want these mostly to be first aid and medical kits, and for those kit class doesn't matter, they're always useful;
	// stage 4: first aid and medical kits as before (when they have enemyUseUnlockAtProgress),
	// other kits by enemyUseUnlockAtProgress tiers (civilians, iProgress -1: none)
	if (Chance(50))
	{
		usKitItem = FIRSTAIDKIT;
	}
	else if (Chance(25))
	{
		usKitItem = MEDICKIT;
	}
	else if (iProgress >= 0)
	{
		std::vector<UINT16> candidates;
		for (auto pItem : GCM->getItems())
		{
			if (pItem->getItemClass() == IC_KIT) candidates.push_back(pItem->getItemIndex());
		}
		usKitItem = PickEnemyItemByProgress(candidates, CategoryProgress(iProgress, bKitClass, bProgressClass));
	}
	if (iProgress >= 0 && usKitItem != NOTHING && !GCM->getItem(usKitItem)->hasEnemyUseUnlock()) usKitItem = NOTHING;

	if ( usKitItem != 0 )
	{
		CreateItem( usKitItem, (INT8)(80 + Random( 21 )), &Object );
		Object.fFlags |= OBJECT_UNDROPPABLE;
		PlaceObjectInSoldierCreateStruct( pp, &Object );
	}
}


static void ChooseMiscGearForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bMiscClass, int const iProgress, INT8 const bProgressClass)
{
	// not all of these are IC_MISC, some are IC_PUNCH (not covered anywhere else)
	static const INT32 iMiscItemsList[] =
	{
		CANTEEN,
		CANTEEN,
		CANTEEN,
		CANTEEN,
		ALCOHOL,
		ALCOHOL,
		ADRENALINE_BOOSTER,
		ADRENALINE_BOOSTER,
		REGEN_BOOSTER,
		BRASS_KNUCKLES,
		CHEWING_GUM,
		CIGARS,
		GOLDWATCH,
		NOTHING
	};

	// stage 4: the same list (repeats keep their weight) by enemyUseUnlockAtProgress tiers
	if (bMiscClass <= 0) return;
	std::vector<UINT16> candidates;
	for (const INT32* i = iMiscItemsList; *i != NOTHING; ++i)
	{
		if (*i != REGEN_BOOSTER || gGameOptions.fSciFi) candidates.push_back(static_cast<UINT16>(*i));
	}
	UINT16 const usItem = PickEnemyItemByProgress(candidates, CategoryProgress(iProgress, bMiscClass, bProgressClass));
	if (usItem == NOTHING) return;
	OBJECTTYPE Object;
	CreateItem(usItem, 80 + Random(21), &Object);
	Object.fFlags |= OBJECT_UNDROPPABLE;
	PlaceObjectInSoldierCreateStruct(pp, &Object);
}


static void ChooseBombsForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, INT8 bBombClass, int const iProgress, INT8 const bProgressClass)
{
	OBJECTTYPE Object;

	// stage 4: bombs by enemyUseUnlockAtProgress tiers
	if (bBombClass <= 0) return;
	std::vector<UINT16> candidates;
	for (auto pItem : GCM->getItems())
	{
		// not the launchers' ammunition (mortar shells, rocket warheads)
		if (pItem->getItemClass() == IC_BOMB && !(pItem->asExplosive() && pItem->asExplosive()->isLaunchable()))
		{
			candidates.push_back(pItem->getItemIndex());
		}
	}
	UINT16 const usItem = PickEnemyItemByProgress(candidates, CategoryProgress(iProgress, bBombClass, bProgressClass));
	if (usItem == NOTHING) return;
	CreateItem(usItem, (INT8)(80 + Random(21)), &Object);
	Object.fFlags |= OBJECT_UNDROPPABLE;
	PlaceObjectInSoldierCreateStruct(pp, &Object);
}


static void ChooseLocationSpecificGearForSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp)
{
	OBJECTTYPE Object;

	// If this is Tixa and the player doesn't control Tixa then give all enemies gas masks,
	// but somewhere on their person, not in their face positions
	if (gWorldSector == tixa && StrategicMap[tixa.AsStrategicIndex()].fEnemyControlled)
	{
		CreateItem( GASMASK, (INT8) (95+Random(6)), &Object );
		PlaceObjectInSoldierCreateStruct( pp, &Object );
	}
}


static BOOLEAN PlaceObjectInSoldierCreateStruct(SOLDIERCREATE_STRUCT* pp, OBJECTTYPE* pObject)
{
	INT8 i;
	if( !GCM->getItem(pObject->usItem )->getPerPocket() )
	{
		//ubPerPocket == 0 will only fit in large pockets.
		pObject->ubNumberOfObjects = 1;
		for( i = BIGPOCK1POS; i <= BIGPOCK10POS; i++ )
		{
			if( !(pp->Inv[ i ].usItem) && !(pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE) )
			{
				pp->Inv[i] = *pObject;
				return TRUE;
			}
		}
		return FALSE;
	}
	else
	{
		pObject->ubNumberOfObjects = (UINT8) std::min(GCM->getItem(pObject->usItem )->getPerPocket(), pObject->ubNumberOfObjects);
		//try to get it into a small pocket first
		for( i = SMALLPOCK1POS; i <= SMALLPOCK20POS; i++ )
		{
			if( !(pp->Inv[ i ].usItem) && !(pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE) )
			{
				pp->Inv[i] = *pObject;
				return TRUE;
			}
		}
		for( i = BIGPOCK1POS; i <= BIGPOCK10POS; i++ )
		{
			//no space free in small pockets, so put it into a large pocket.
			if( !(pp->Inv[ i ].usItem) && !(pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE) )
			{
				pp->Inv[i] = *pObject;
				return TRUE;
			}
		}
	}
	return FALSE;
}


static void MakeOneItemOfClassDroppable(SOLDIERCREATE_STRUCT* const sc, UINT32 const item_class)
{
	// XXX TODO001B: OBJECT_NO_OVERWRITE test should probably continue instead of
	// break, but it was this way in the original code.  This is even more
	// plausible, because the OBJECT_NO_OVERWRITE condition in the second loop
	// never can be true in the current configuration.  A comment below says that
	// no object of that class should be dropped if any has this flag set, but the
	// code did not do this.
	UINT8 n_matches = 0;
	for (INT32 i = 0; i != NUM_INV_SLOTS; ++i)
	{
		OBJECTTYPE const& o = sc->Inv[i];
		if (!(GCM->getItem(o.usItem)->getItemClass() & item_class))
			continue;
		if (o.fFlags & OBJECT_NO_OVERWRITE)
			break;
		++n_matches;
	}
	if (n_matches == 0) return;

	for (INT32 i = 0; i != NUM_INV_SLOTS; ++i)
	{
		OBJECTTYPE& o = sc->Inv[i];
		if (!(GCM->getItem(o.usItem)->getItemClass() & item_class))
			continue;
		if (o.fFlags & OBJECT_NO_OVERWRITE)
			break;
		if (Random(n_matches--) != 0)
			continue;
		o.fFlags &= ~OBJECT_UNDROPPABLE;
		break;
	}
}


static void RandomlyChooseWhichItemsAreDroppable(SOLDIERCREATE_STRUCT* pp, INT8 bSoldierClass)
{
	INT32 i;
	UINT32 uiItemClass;
	UINT8 ubAmmoDropRate;
	UINT8 ubGrenadeDropRate;
	UINT8 ubOtherDropRate;
	BOOLEAN fWeapon = FALSE;
	BOOLEAN fGrenades = FALSE; // this includes all grenades!
	BOOLEAN fAmmo = FALSE;
	BOOLEAN fArmour = FALSE;
	BOOLEAN fKnife = FALSE;
	BOOLEAN fKit = FALSE;
	BOOLEAN fFace = FALSE;
	BOOLEAN fMisc = FALSE;


	/*
	//40% of soldiers will have droppable items.
	usRandomNum = (UINT16)Random( 1000 );
	if( usRandomNum >= 400 )
		return;
	//so now the number is 0-399.  This is kind of like a D&D die roll where
	//various numbers drop different items, or even more than one item.  At this
	//point, we don't care if the enemy has anything in the slot that is made droppable.
	//Any items containing the OBJECT_NO_OVERWRITE slot is rejected for droppable
	//consideration.

	if( usRandomNum < 32 ) //3.2% of dead bodies present the possibility of several items (0-5 items : avg 3).
	{
		//31 is the magic number that allows all 5 item classes to be dropped!
		if( usRandomNum & 16 )
			fWeapon = TRUE;
		if( usRandomNum & 8 )
			fAmmo = TRUE;
		if( usRandomNum & 4 )
			fGrenades = TRUE;
		if( usRandomNum & 2 )
			fArmour = TRUE;
		if( usRandomNum & 1 )
			fMisc = TRUE;
	}
	else if( usRandomNum < 100 ) //6.8% chance of getting 2-3 different items.
	{
		//do a more generalized approach to dropping items.
		switch( usRandomNum / 10 )
		{
			case 3:
				fWeapon = TRUE;
				fAmmo = TRUE;
				break;
			case 4:
				fWeapon = TRUE;
				fGrenades = TRUE;
				break;
			case 5:
				fGrenades = TRUE;
				fMisc = TRUE;
				break;
			case 6:
				fGrenades = TRUE;
				fArmour = TRUE;
				break;
			case 7:
				fAmmo = TRUE;
				fArmour = TRUE;
				break;
			case 8:
				fAmmo = TRUE;
				fArmour = TRUE;
				fMisc = TRUE;
				break;
			case 9:
				fGrenades = TRUE;
				fAmmo = TRUE;
				fMisc = TRUE;
				break;
		}
	}
	else
	{
		switch( usRandomNum / 50 ) //30% chance of getting 1-2 items (no weapons)
		{
			case 2:
				fGrenades = TRUE;
				break;
			case 3:
				fAmmo = TRUE;
				break;
			case 4:
				fArmour = TRUE;
				break;
			case 5:
				fMisc = TRUE;
				break;
			case 6:
				fAmmo = TRUE;
				fMisc = TRUE;
				break;
			case 7:
				fGrenades = TRUE;
				fAmmo = TRUE;
				break;
		}
	}

	fKnife = (Random(3)) ? FALSE : TRUE;*/


	// only enemy soldiers use auto-drop system!
	// don't use the auto-drop system in auto-resolve: player won't see what's being used & enemies will often win & keep'em
	if ( SOLDIER_CLASS_ENEMY( bSoldierClass ) && !IsAutoResolveActive() )
	{
		// SPECIAL handling for weapons: we'll always drop a weapon type that has never been dropped before
		for( i = 0; i < NUM_INV_SLOTS; i++ )
		{
			auto const usItem{ pp->Inv[ i ].usItem };
			auto * const itemModel{ GCM->getItem(usItem) };
			// if it's a weapon (monster parts included - they won't drop due to checks elsewhere!)
			if (usItem > NONE && itemModel->isWeapon())
			{
				// and we're allowed to change its flags, and the game's progress
				// lets it drop at all: a weapon below its enemyDropUnlockAtProgress isn't
				// remembered as dropped, so its first real drop later still
				// counts (docs/enemy-drop-progress-plan.md, D10)
				if(! (pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE ) && !EnemyDropBlockedByProgress(usItem))
				{
					// and it's never been dropped before in this game
					if (!WasWeaponAlreadyDropped(itemModel->asWeapon()))
					{
						// mark it as droppable, and remember we did so.  If the player never kills this particular dude,
						// oh well, tough luck, he missed his chance for an easy reward, he'll have to wait til next
						// time and need some luck...
						pp->Inv[ i ].fFlags &= ~OBJECT_UNDROPPABLE;

						MarkWeaponAsDropped( usItem );
					}
				}
			}
		}
	}


	if ( SOLDIER_CLASS_MILITIA( bSoldierClass ) )
	{
		// militia (they drop much less stuff)
		ubAmmoDropRate = MILITIAAMMODROPRATE;
		ubGrenadeDropRate = MILITIAGRENADEDROPRATE;
		ubOtherDropRate = MILITIAEQUIPDROPRATE;
	}
	else
	{
		// enemy army
		ubAmmoDropRate = ENEMYAMMODROPRATE;
		ubGrenadeDropRate = ENEMYGRENADEDROPRATE;
		ubOtherDropRate = ENEMYEQUIPDROPRATE;
	}



	if( Random(100) < ubAmmoDropRate )
		fAmmo = TRUE;

	if( Random(100) < ubOtherDropRate )
		fWeapon = TRUE;

	if( Random(100) < ubOtherDropRate )
		fArmour = TRUE;

	if( Random(100) < ubOtherDropRate )
		fKnife = TRUE;

	if( Random(100) < ubGrenadeDropRate )
		fGrenades = TRUE;

	if( Random(100) < ubOtherDropRate )
		fKit = TRUE;

	if( Random(100) < (UINT32)(ubOtherDropRate / 3) )
		fFace = TRUE;

	if( Random(100) < ubOtherDropRate )
		fMisc = TRUE;


	//Now, that the flags are set for each item, we now have to search through the item slots to
	//see if we can find a matching item, however, if we find any items in a particular class that
	//have the OBJECT_NO_OVERWRITE flag set, we will not make any items droppable for that class
	//because the editor would have specified it already.
	if( fAmmo )
	{
		// now drops ALL ammo found, not just the first slot
		for( i = 0; i < NUM_INV_SLOTS; i++ )
		{
			uiItemClass = GCM->getItem(pp->Inv[ i ].usItem)->getItemClass();
			if( uiItemClass == IC_AMMO )
			{
				if( pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE )
					continue;
				else
				{
					pp->Inv[ i ].fFlags &= ~OBJECT_UNDROPPABLE;
				}
			}
		}
	}

	if (fWeapon) MakeOneItemOfClassDroppable(pp, IC_LAUNCHER | IC_GUN);
	if (fArmour) MakeOneItemOfClassDroppable(pp, IC_ARMOUR);

	if( fKnife)
	{
		for( i = 0; i < NUM_INV_SLOTS; i++ )
		{
			// drops FIRST knife found
			uiItemClass = GCM->getItem(pp->Inv[ i ].usItem)->getItemClass();
			if( uiItemClass == IC_BLADE || uiItemClass == IC_THROWING_KNIFE )
			{
				if( pp->Inv[ i ].fFlags & OBJECT_NO_OVERWRITE )
					break;
				else
				{
					pp->Inv[ i ].fFlags &= ~OBJECT_UNDROPPABLE;
					break;
				}
			}
		}
	}

	// note that they'll only drop ONE TYPE of grenade if they have multiple types (very common)
	if (fGrenades) MakeOneItemOfClassDroppable(pp, IC_GRENADE);
	if (fKit)      MakeOneItemOfClassDroppable(pp, IC_KIT | IC_MEDKIT);
	if (fFace)     MakeOneItemOfClassDroppable(pp, IC_FACE);
	if (fMisc)     MakeOneItemOfClassDroppable(pp, IC_MISC);
}


void AssignCreatureInventory( SOLDIERTYPE *pSoldier )
{
	UINT32 uiChanceToDrop = 0;
	BOOLEAN fMaleCreature = FALSE;
	BOOLEAN fBloodcat = FALSE;

	// all creature items in this first section are only offensive/defensive placeholders, and
	// never get dropped, because they're not real items!
	switch(pSoldier->ubBodyType)
	{
		case ADULTFEMALEMONSTER:
			CreateItem(CREATURE_OLD_FEMALE_CLAWS, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(CREATURE_OLD_FEMALE_HIDE, 100, &(pSoldier->inv[HELMETPOS]));
			CreateItem(CREATURE_OLD_FEMALE_HIDE, 100, &(pSoldier->inv[VESTPOS]));
			CreateItem(CREATURE_OLD_FEMALE_HIDE, 100, &(pSoldier->inv[LEGPOS]));
			uiChanceToDrop = 30;
			break;
		case AM_MONSTER:
			CreateItem(CREATURE_OLD_MALE_CLAWS, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(CREATURE_OLD_MALE_SPIT, 100, &(pSoldier->inv[SECONDHANDPOS]));
			CreateItem(CREATURE_OLD_MALE_HIDE, 100, &(pSoldier->inv[HELMETPOS]));
			CreateItem(CREATURE_OLD_MALE_HIDE, 100, &(pSoldier->inv[VESTPOS]));
			CreateItem(CREATURE_OLD_MALE_HIDE, 100, &(pSoldier->inv[LEGPOS]));
			uiChanceToDrop = 30;
			fMaleCreature = TRUE;
			break;
		case YAF_MONSTER:
			CreateItem(CREATURE_YOUNG_FEMALE_CLAWS, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(CREATURE_YOUNG_FEMALE_HIDE, 100, &(pSoldier->inv[HELMETPOS]));
			CreateItem(CREATURE_YOUNG_FEMALE_HIDE, 100, &(pSoldier->inv[VESTPOS]));
			CreateItem(CREATURE_YOUNG_FEMALE_HIDE, 100, &(pSoldier->inv[LEGPOS]));
			uiChanceToDrop = 15;
			break;
		case YAM_MONSTER:
			CreateItem(CREATURE_YOUNG_MALE_CLAWS, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(CREATURE_YOUNG_MALE_SPIT, 100, &(pSoldier->inv[SECONDHANDPOS]));
			CreateItem(CREATURE_YOUNG_MALE_HIDE, 100, &(pSoldier->inv[HELMETPOS]));
			CreateItem(CREATURE_YOUNG_MALE_HIDE, 100, &(pSoldier->inv[VESTPOS]));
			CreateItem(CREATURE_YOUNG_MALE_HIDE, 100, &(pSoldier->inv[LEGPOS]));
			uiChanceToDrop = 15;
			fMaleCreature = TRUE;
			break;
		case INFANT_MONSTER:
			CreateItem(CREATURE_INFANT_SPIT, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(CREATURE_INFANT_HIDE, 100, &(pSoldier->inv[HELMETPOS]));
			CreateItem(CREATURE_INFANT_HIDE, 100, &(pSoldier->inv[VESTPOS]));
			CreateItem(CREATURE_INFANT_HIDE, 100, &(pSoldier->inv[LEGPOS]));
			uiChanceToDrop = 5;
			break;
		case LARVAE_MONSTER:
			uiChanceToDrop = 0;
			break;
		case QUEENMONSTER:
			CreateItem(CREATURE_QUEEN_SPIT, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(CREATURE_QUEEN_TENTACLES, 100, &(pSoldier->inv[SECONDHANDPOS]));
			CreateItem(CREATURE_QUEEN_HIDE, 100, &(pSoldier->inv[HELMETPOS]));
			CreateItem(CREATURE_QUEEN_HIDE, 100, &(pSoldier->inv[VESTPOS]));
			CreateItem(CREATURE_QUEEN_HIDE, 100, &(pSoldier->inv[LEGPOS]));
			// she can't drop anything, because the items are unreachable anyways (she's too big!)
			uiChanceToDrop = 0;
			break;
		case BLOODCAT:
			CreateItem(BLOODCAT_CLAW_ATTACK, 100, &(pSoldier->inv[HANDPOS]));
			CreateItem(BLOODCAT_BITE, 100, &(pSoldier->inv[SECONDHANDPOS]));
			fBloodcat = TRUE;
			uiChanceToDrop = 30;
			break;

		default:
			AssertMsg(FALSE, ST::format("Invalid creature bodytype {}", pSoldier->ubBodyType));
			return;
	}

	// decide if the creature will drop any REAL bodyparts
	if (Random(100) < uiChanceToDrop)
	{
		CreateItem( (UINT16)(fBloodcat ? BLOODCAT_CLAWS : CREATURE_PART_CLAWS), (INT8) (80 + Random(21)), &(pSoldier->inv[BIGPOCK1POS]) );
	}

	if (Random(100) < uiChanceToDrop)
	{
		CreateItem( (UINT16)(fBloodcat ? BLOODCAT_TEETH : CREATURE_PART_FLESH), (INT8) (80 + Random(21)), &(pSoldier->inv[BIGPOCK2POS]) );
	}

	// as requested by ATE, males are more likely to drop their "organs" (he actually suggested this, I'm serious!)
	if (fMaleCreature)
	{
		// increase chance by 50%
		uiChanceToDrop += (uiChanceToDrop / 2);
	}

	if (Random(100) < uiChanceToDrop)
	{
		CreateItem( (UINT16)(fBloodcat ? BLOODCAT_PELT : CREATURE_PART_ORGAN), (INT8) (80 + Random(21)), &(pSoldier->inv[BIGPOCK3POS]) );
	}
}

static UINT16 SelectStandardArmyGun(UINT8 uiGunLevel)
{
	UINT32 uiChoice;
	UINT16 usGunIndex;

	// every gun takes part in the game (docs/gun-nut-only-plan.md)
	const std::vector<std::vector<const WeaponModel*> > * const gunChoice = &GCM->getExtendedGunChoice();

	// choose one the of the possible gun choices
	uiChoice = Random(static_cast<UINT32>(gunChoice->at(uiGunLevel).size()));
	usGunIndex = (gunChoice->at(uiGunLevel)[uiChoice])->getItemIndex();

	Assert(usGunIndex);

	return(usGunIndex);
}


static void EquipTank(SOLDIERCREATE_STRUCT* pp)
{
	OBJECTTYPE Object;

	// tanks get special equipment, and they drop nothing (MGs are hard-mounted & non-removable)

	// main cannon: the enemy's own, its shells by its calibre (docs/explosives-plan.md E6)
	UINT16 const usCannon = GCM->getItemByName("TANK_CANNON_ENEMY")->getItemIndex();
	CreateItem( usCannon, ( INT8 )( 80 + Random( 21 ) ), &( pp->Inv[ HANDPOS ]) );
	pp->Inv[ HANDPOS ].fFlags |= OBJECT_UNDROPPABLE;

	// machine gun
	CreateItems( MINIMI, ( INT8 )( 80 + Random( 21 ) ), 1, &Object );
	Object.fFlags |= OBJECT_UNDROPPABLE;
	PlaceObjectInSoldierCreateStruct( pp, &Object );

	// tanks don't deplete shells or ammo...
	CreateItems( CannonShell( usCannon ), 100, 1, &Object );
	Object.fFlags |= OBJECT_UNDROPPABLE;
	PlaceObjectInSoldierCreateStruct( pp, &Object );

	// armour equal to spectra all over (for vs explosives)
	CreateItem( SPECTRA_VEST, 100, &(pp->Inv[ VESTPOS ]) );
	pp->Inv[ VESTPOS ].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem( SPECTRA_HELMET, 100, &(pp->Inv[ HELMETPOS ]) );
	pp->Inv[ HELMETPOS ].fFlags |= OBJECT_UNDROPPABLE;
	CreateItem( SPECTRA_LEGGINGS, 100, &(pp->Inv[ LEGPOS ]) );
	pp->Inv[ LEGPOS ].fFlags |= OBJECT_UNDROPPABLE;

}



void ResetMortarsOnTeamCount( void )
{
	guiMortarsRolledByTeam = 0;
}


// --- Enemy equipment by game progress (docs/enemy-equipment-progress-plan.md) ---

GamePolicy::OffsetRange EnemyEquipmentOffsetRange(INT8 const bSoldierClass, INT8 const bEquipmentLevel)
{
	if (0 <= bEquipmentLevel && bEquipmentLevel <= 4)
	{
		return gamepolicy(enemy_equipment_level_offsets)[bEquipmentLevel];
	}
	int type;
	switch (bSoldierClass)
	{
		case SOLDIER_CLASS_ELITE:
		case SOLDIER_CLASS_ELITE_MILITIA: type = 2; break;
		case SOLDIER_CLASS_ARMY:
		case SOLDIER_CLASS_REG_MILITIA:   type = 1; break;
		default:                          type = 0; break; // admin, green militia
	}
	return gamepolicy(enemy_equipment_type_offsets)[type];
}


INT8 EnemyEquipmentDifficultyOffset(INT8 const bSoldierClass, UINT8 const ubDifficultyLevel)
{
	if (!SOLDIER_CLASS_ENEMY(bSoldierClass)) return 0; // militia: none (E10)
	switch (ubDifficultyLevel)
	{
		case DIF_LEVEL_EASY: return gamepolicy(enemy_equipment_difficulty_offsets)[0];
		case DIF_LEVEL_HARD: return gamepolicy(enemy_equipment_difficulty_offsets)[2];
		default:             return gamepolicy(enemy_equipment_difficulty_offsets)[1];
	}
}


UINT8 EnemyEquipmentProgress(UINT8 const ubGameProgress, INT8 const iOffset, INT8 const iDifficultyOffset)
{
	return static_cast<UINT8>(std::clamp(ubGameProgress + iOffset + iDifficultyOffset, 0, 100));
}


INT8 EnemyEquipmentClass(UINT8 const ubProgress)
{
	return static_cast<INT8>(std::min<int>(ubProgress, 100) / 10 + 1);
}


int ChooseEnemyEquipmentTier(std::vector<UINT8> const& tiers, int const progress, bool const lowestWhenBelow)
{
	int best = -1;
	int lowest = -1;
	for (UINT8 const t : tiers)
	{
		if (lowest < 0 || t < lowest) lowest = t;
		if (t <= progress && t > best) best = t;
	}
	if (best >= 0) return best;
	// below the lowest tier (docs/enemy-equipment-below-lowest-tier-plan.md, variant A):
	// guns and launcher ammunition take the lowest tier, everything else is none
	return lowestWhenBelow ? lowest : -1;
}


// One roll per soldier (E6): his P for every category
static UINT8 RollEnemyEquipmentProgress(INT8 const bSoldierClass, INT8 const bEquipmentLevel)
{
	GamePolicy::OffsetRange const range = EnemyEquipmentOffsetRange(bSoldierClass, bEquipmentLevel);
	INT8 const offset = static_cast<INT8>(range.min + static_cast<int>(Random(range.max - range.min + 1)));
	INT8 const difficulty = EnemyEquipmentDifficultyOffset(bSoldierClass, gGameOptions.ubDifficultyLevel);
	UINT8 const progress = GameProgressPercentage();
	UINT8 const p = EnemyEquipmentProgress(progress, offset, difficulty);
	SLOGD("Enemy equipment: class {}, level {}, progress {}, offset {}, difficulty {} -> P {} (class {})",
		bSoldierClass, bEquipmentLevel, progress, offset, difficulty, p, EnemyEquipmentClass(p));
	return p;
}


// A gun that weighs more, with the lightest magazine it takes, than the strongest man
// carries is mounted on a vehicle (the AH-64D's M230: 164 kg): no soldier's weapon,
// whatever its enemyUseUnlockAtProgress says
static bool IsTooHeavyForASoldier(ItemModel const* const gun)
{
	int lightest = -1;
	for (MagazineModel const* const mag : GCM->getMagazines())
	{
		if (!gun->asWeapon()->matches(mag)) continue;
		if (lightest < 0 || mag->getWeight() < lightest) lightest = mag->getWeight();
	}
	return 100 * (gun->getWeight() + std::max(lightest, 0)) > static_cast<int>(MaxLoadOfStrength(100));
}


// the main gun pool: guns with enemyUseUnlockAtProgress, but never a heavy weapon that
// has its own roll (rocket launchers), a tank cannon or a flame gun (docs/explosives-plan.md
// E8, stage 8), nor one that no man can carry
static bool InEnemyGunPool(ItemModel const* const item)
{
	if (item->getItemClass() != IC_GUN || !item->hasEnemyUseUnlock()) return false;
	UINT16 const idx = item->getItemIndex();
	return !IsRocketLauncher(idx) && !IsTankCannon(idx) && !IsFlameGun(idx) && !IsTooHeavyForASoldier(item);
}


UINT16 SelectEnemyGunByProgress(int const progress)
{
	std::vector<UINT8> tiers;
	for (const ItemModel* const item : GCM->getItems())
	{
		if (InEnemyGunPool(item)) tiers.push_back(item->getEnemyUseUnlockAtProgress());
	}
	// B1: every soldier keeps a gun
	int const tier = ChooseEnemyEquipmentTier(tiers, progress, true);
	if (tier < 0) return NOTHING;

	std::vector<UINT16> guns;
	for (const ItemModel* const item : GCM->getItems())
	{
		if (InEnemyGunPool(item) && item->getEnemyUseUnlockAtProgress() == tier)
		{
			guns.push_back(item->getItemIndex());
		}
	}
	return guns[Random(static_cast<UINT32>(guns.size()))];
}


std::vector<UINT16> LowestEnemyGunTier()
{
	int lowest = -1;
	for (const ItemModel* const item : GCM->getItems())
	{
		if (!InEnemyGunPool(item)) continue;
		if (lowest < 0 || item->getEnemyUseUnlockAtProgress() < lowest) lowest = item->getEnemyUseUnlockAtProgress();
	}
	std::vector<UINT16> guns;
	for (const ItemModel* const item : GCM->getItems())
	{
		if (InEnemyGunPool(item) && item->getEnemyUseUnlockAtProgress() == lowest)
		{
			guns.push_back(item->getItemIndex());
		}
	}
	return guns;
}


// A category's own class moved by the old trade-offs (better gun / worse vest ...):
// one class is 10 points of P
static int CategoryProgress(int const iProgress, INT8 const bCategoryClass, INT8 const bProgressClass)
{
	return std::clamp(iProgress + (bCategoryClass - bProgressClass) * 10, 0, 100);
}


UINT16 PickEnemyItemByProgress(std::vector<UINT16> const& candidates, int const progress, bool const lowestWhenBelow)
{
	std::vector<UINT8> tiers;
	for (UINT16 const c : candidates)
	{
		ItemModel const* const item = GCM->getItem(c);
		if (item->hasEnemyUseUnlock()) tiers.push_back(item->getEnemyUseUnlockAtProgress());
	}
	int const tier = ChooseEnemyEquipmentTier(tiers, progress, lowestWhenBelow);
	if (tier < 0) return NOTHING;

	std::vector<UINT16> pool;
	for (UINT16 const c : candidates)
	{
		ItemModel const* const item = GCM->getItem(c);
		if (item->hasEnemyUseUnlock() && item->getEnemyUseUnlockAtProgress() == tier) pool.push_back(c);
	}
	return pool[Random(static_cast<UINT32>(pool.size()))];
}


std::vector<UINT16> EnemyHeavyWeaponCandidates(HeavyWeaponKind const kind)
{
	std::vector<UINT16> candidates;
	for (const ItemModel* const item : GCM->getItems())
	{
		if (!item->hasEnemyUseUnlock()) continue;
		UINT16 const idx = item->getItemIndex();
		bool const fits =
			kind == HeavyWeaponKind::GRENADE_LAUNCHER ? IsGrenadeLauncher(idx) :
			kind == HeavyWeaponKind::ROCKET_LAUNCHER  ? IsRocketLauncher(idx) :
			IsMortar(idx);
		if (fits) candidates.push_back(idx);
	}
	return candidates;
}


UINT16 PickEnemyHeavyWeapon(HeavyWeaponKind const kind, int const progress, bool const lowestWhenBelow)
{
	return PickEnemyItemByProgress(EnemyHeavyWeaponCandidates(kind), progress, lowestWhenBelow);
}


UINT16 HeavyWeaponAmmo(UINT16 const usWeapon, int const progress)
{
	if (usWeapon == NOTHING) return NOTHING;
	if (IsRocketLauncher(usWeapon) && !IsReloadableRocketLauncher(usWeapon)) return usWeapon;
	return PickEnemyItemByProgress(EnemyGrenadeCandidates(usWeapon), progress, true);
}


std::vector<UINT16> EnemyGrenadeCandidates(UINT16 const usLauncher)
{
	std::vector<UINT16> candidates;
	for (auto pItem : GCM->getItems())
	{
		UINT16 const idx = pItem->getItemIndex();
		if (usLauncher != NOTHING)
		{
			if (ValidLaunchable(idx, usLauncher)) candidates.push_back(idx);
		}
		else if (pItem->getItemClass() == IC_GRENADE && GetLauncherFromLaunchable(idx) == NOTHING)
		{
			candidates.push_back(idx);
		}
	}
	return candidates;
}
