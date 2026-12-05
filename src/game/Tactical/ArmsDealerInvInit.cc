#include <stdexcept>

#include <algorithm>
#include "Types.h"
#include "ArmsDealerInvInit.h"
#include "Item_Types.h"
#include "Arms_Dealer_Init.h"
#include "Debug.h"
#include "Weapons.h"
#include "Campaign.h"
#include "BobbyR.h"
#include "LaptopSave.h"
#include "ShopKeeper_Interface.h"
#include "Random.h"
#include "Items.h"

#include "CalibreModel.h"
#include "ContentManager.h"
#include "DealerInventory.h"
#include "GameInstance.h"
#include "policy/GamePolicy.h"
#include "DealerModel.h"
#include "Quests.h"
#include "MagazineModel.h"
#include "WeaponModels.h"

// Item sort categories, in the order they are listed: the same order at
// Bobby Ray's, at the dealers and in the sector inventory.
// - Guns are split by their exact type (internalType in weapons.json).
// - Heavy weapons (IsHeavyWeapon: launchers, rocket rifles, flamethrower, LAW,
//   tank cannon) are listed together.
// - Weapon attachments: items with an attachment family that are no weapons
//   themselves (scopes, silencer, bipod, duckbill, barrel extender, ...);
//   the under-barrel grenade launcher stays with the launchers.
// - Detonators and the remote bomb trigger are listed with the bombs.
enum ItemSortCategory : UINT8
{
	ISC_PUNCH,
	ISC_BLADE,
	ISC_THROWING_KNIFE,
	ISC_PISTOL,
	ISC_MACHINE_PISTOL,
	ISC_SMG,
	ISC_SHOTGUN,
	ISC_ASSAULT_RIFLE,
	ISC_RIFLE,
	ISC_SNIPER_RIFLE,
	ISC_MG,
	ISC_LAUNCHER,
	ISC_WEAPON_ATTACHMENT,
	ISC_AMMO,
	ISC_ARMOUR,
	ISC_FACE,
	ISC_GRENADE,
	ISC_BOMB,
	ISC_MEDKIT,
	ISC_KIT,
	ISC_MISC,
	ISC_KEY,
	ISC_MONEY,
	ISC_THROWN,
	NUM_ITEM_SORT_CATEGORIES
};

// Which categories of items are sold used (by category, as the original
// table did by item class)
static BOOLEAN const DealerItemSortAllowUsed[NUM_ITEM_SORT_CATEGORIES] =
{
	FALSE, // punch
	FALSE, // blade
	FALSE, // throwing knife
	TRUE,  // pistol
	TRUE,  // machine pistol
	TRUE,  // SMG
	TRUE,  // shotgun
	TRUE,  // assault rifle
	TRUE,  // rifle
	TRUE,  // sniper rifle
	FALSE, // machine gun
	FALSE, // launcher (heavy guns: see CanDealerItemBeSoldUsed)
	TRUE,  // weapon attachment (misc items)
	FALSE, // ammo
	TRUE,  // armour
	TRUE,  // face
	FALSE, // grenade
	FALSE, // bomb
	FALSE, // medkit
	FALSE, // kit
	TRUE,  // misc
	FALSE, // key
	FALSE, // money
	FALSE  // thrown
};


// Detonators and the remote bomb trigger: listed with the bombs, though they
// are misc items (and sold used like them)
bool IsDetonatorItem(UINT16 const usItemIndex)
{
	return usItemIndex == DETONATOR || usItemIndex == REMDETONATOR || usItemIndex == REMOTEBOMBTRIGGER;
}


static UINT8 GetDealerItemCategoryNumber(UINT16 const usItemIndex)
{
	if (IsDetonatorItem(usItemIndex)) return ISC_BOMB;

	ItemModel const* const item = GCM->getItem(usItemIndex);
	UINT32 const item_class = item->getItemClass();

	if (item_class == IC_GUN || item_class == IC_LAUNCHER)
	{
		if (IsHeavyWeapon(usItemIndex)) return ISC_LAUNCHER;
		switch (item->asWeapon()->ubWeaponType)
		{
			case GUN_PISTOL:    return ISC_PISTOL;
			case GUN_M_PISTOL:  return ISC_MACHINE_PISTOL;
			case GUN_SMG:       return ISC_SMG;
			case GUN_SHOTGUN:   return ISC_SHOTGUN;
			case GUN_AS_RIFLE:  return ISC_ASSAULT_RIFLE;
			case GUN_RIFLE:     return ISC_RIFLE;
			case GUN_SN_RIFLE:  return ISC_SNIPER_RIFLE;
			case GUN_LMG:       return ISC_MG;
			default:            return ISC_LAUNCHER;
		}
	}
	if (!item->isWeapon() && item->getAttachmentFamily()) return ISC_WEAPON_ATTACHMENT;

	switch (item_class)
	{
		case IC_PUNCH:          return ISC_PUNCH;
		case IC_BLADE:          return ISC_BLADE;
		case IC_THROWING_KNIFE: return ISC_THROWING_KNIFE;
		case IC_AMMO:           return ISC_AMMO;
		case IC_ARMOUR:         return ISC_ARMOUR;
		case IC_FACE:           return ISC_FACE;
		case IC_GRENADE:        return ISC_GRENADE;
		case IC_BOMB:           return ISC_BOMB;
		case IC_MEDKIT:         return ISC_MEDKIT;
		case IC_KIT:            return ISC_KIT;
		case IC_KEY:            return ISC_KEY;
		case IC_MONEY:          return ISC_MONEY;
		case IC_THROWN:         return ISC_THROWN;
		default:                return ISC_MISC; // IC_MISC and anything else
	}
}


INT8 GetDealersMaxItemAmount(ArmsDealerID const ubDealerID, UINT16 const usItemIndex)
{
	return GCM->getDealerInventory(ubDealerID)->getMaxItemAmount(GCM->getItem(usItemIndex));
}


// docs/game-progress-plan.md, stage 3: every dealer stocks an item only from its
// shopStockUnlockAtProgress on (new game progress); with the switch off every dealer may stock
// everything that is not bNotBuyable or "blocked"
static bool DealerStockLimitedByProgress(ArmsDealerID /*bArmsDealer*/)
{
	return gamepolicy(shop_stock_unlock_by_progress);
}


// Jake's gas cans without the guaranteed deliveries: normal stock, but only after the
// Shank quest
static bool IsFuelForFuelDealer(ArmsDealerID const bArmsDealer, UINT16 const usItemIndex)
{
	return !gamepolicy(dealer_guaranteed_deliveries) &&
		usItemIndex == GAS_CAN && bArmsDealer != ARMS_DEALER_BOBBYR &&
		GCM->getDealer(bArmsDealer)->hasFlag(ArmsDealerFlag::SELLS_FUEL);
}


bool DealerStockBlockedByProgress(ArmsDealerID const bArmsDealer, UINT16 const usItemIndex)
{
	// "blocked": never, also with the progress limits off (docs/item-unlock-progress-plan.md,
	// section 7)
	if (GCM->getItem(usItemIndex)->isShopStockBlocked()) return true;

	if (!DealerStockLimitedByProgress(bArmsDealer)) return false;

	// Tony and Devin are ahead of the progress: 50% + 10 = items up to 60%
	UINT32 limit = GameProgressPercentage();
	if (bArmsDealer == ARMS_DEALER_TONY || bArmsDealer == ARMS_DEALER_DEVIN)
	{
		limit += gamepolicy(shop_stock_unlock_lead);
	}
	return GCM->getItem(usItemIndex)->getShopStockUnlockAtProgress() > limit;
}


static UINT8 GetCurrentSuitabilityForItem(ArmsDealerID const bArmsDealer, UINT16 const usItemIndex)
{
	// items normally not sold at shops are unsuitable
	if ( GCM->getItem(usItemIndex)->getFlags() & ITEM_NOT_BUYABLE )
	{
		return(ITEM_SUITABILITY_NONE);
	}


	if (IsFuelForFuelDealer(bArmsDealer, usItemIndex))
	{
		if (!CheckFact(FACT_ESTONI_REFUELLING_POSSIBLE, 0)) return(ITEM_SUITABILITY_NONE);
		if (DealerStockBlockedByProgress(bArmsDealer, usItemIndex)) return(ITEM_SUITABILITY_NONE);
		return(ITEM_SUITABILITY_HIGH); // like his other items
	}

	// gas cans are normal stock of the fuel dealer only, see above; with the guaranteed
	// deliveries they come only through these
	if (usItemIndex == GAS_CAN)
	{
		return(ITEM_SUITABILITY_NONE);
	}

	// not before the game progress reaches the item's shopStockUnlockAtProgress (staple items too)
	if (DealerStockBlockedByProgress(bArmsDealer, usItemIndex))
	{
		return(ITEM_SUITABILITY_NONE);
	}

	// the following staple items are always deemed highly suitable regardless of player's progress:
	switch (usItemIndex)
	{
		case CLIP38_6:
		case CLIP9_15:
		case CLIP9_30:
		case CLIP357_6:
		case CLIP357_9:
		case CLIP45_7:
		case CLIP45_30:
		case CLIP12G_7_FLECHETTE:
		case CLIP12G_7_BUCKSHOT:
		case CLIP545_30_HP:
		case CLIP556_30_HP:
		case CLIP762W_10_HP:
		case CLIP762W_30_HP:
		case CLIP762N_5_HP:
		case CLIP762N_20_HP:

		case FIRSTAIDKIT:
		case MEDICKIT:
		case TOOLKIT:
		case LOCKSMITHKIT:

		case CANTEEN:
		case CROWBAR:
		case JAR:
		case JAR_ELIXIR:
		case JAR_CREATURE_BLOOD:

			return(ITEM_SUITABILITY_ALWAYS);
	}

	// every other item a dealer may stock is as likely as any other
	// (docs/item-unlock-progress-plan.md, sections 8 and 9)
	return(ITEM_SUITABILITY_HIGH);
}


// docs/shop-chances-plan.md: the chances come from game.json shop_chances
UINT8 ChanceOfItemTransaction(ArmsDealerID const bArmsDealer, UINT16 const usItemIndex, BOOLEAN const fDealerIsSelling, BOOLEAN const fUsed)
{
	// make sure dealers don't carry used items that they shouldn't
	if ( fUsed && !fDealerIsSelling && !CanDealerItemBeSoldUsed( usItemIndex ) )
		return( 0 );

	UINT8 const ubSuitability = GetCurrentSuitabilityForItem( bArmsDealer, usItemIndex );
	if (ubSuitability == ITEM_SUITABILITY_NONE)
	{
		// selling: dealer always gets rid of inappropriate stuff ASAP; buying: can't get these at all
		return fDealerIsSelling ? 100 : 0;
	}

	GamePolicy::ShopChances const& chances = fDealerIsSelling ? gamepolicy(shop_sale_base_chance) : gamepolicy(shop_delivery_chance);
	UINT8 ubChance = ubSuitability == ITEM_SUITABILITY_ALWAYS ? chances.staple : chances.of(bArmsDealer);

	if (fDealerIsSelling)
	{
		// items unlocked later sell faster (docs/item-unlock-progress-plan.md, section 6)
		ubChance += GCM->getItem(usItemIndex)->getShopStockUnlockAtProgress() / 2;

		// ARM: New - keep stuff on the shelves longer
		ubChance /= 2;
	}

	// used items are traded more rarely, except for a certain delivery
	if (fUsed && (fDealerIsSelling || ubChance < 100))
	{
		ubChance /= 2;
	}

	return(ubChance);
}


BOOLEAN ItemTransactionOccurs(ArmsDealerID const bArmsDealer, UINT16 const usItemIndex, BOOLEAN const fDealerIsSelling, BOOLEAN const fUsed)
{
	UINT8 ubChance;
	INT16 sInventorySlot;


	ubChance = ChanceOfItemTransaction( bArmsDealer, usItemIndex, fDealerIsSelling, fUsed );

	// if the dealer is buying, and a chance exists (i.e. the item is "eligible")
	if (!fDealerIsSelling && (ubChance > 0))
	{
		// mark it as such
		if (bArmsDealer == ARMS_DEALER_BOBBYR)
		{
			STORE_INVENTORY* pInventory = fUsed ? LaptopSaveInfo.BobbyRayUsedInventory : LaptopSaveInfo.BobbyRayInventory;
			sInventorySlot = GetInventorySlotForItem(pInventory, usItemIndex, fUsed);
			if (sInventorySlot == -1)
			{
				return(FALSE);
			}
			pInventory[ sInventorySlot ].fPreviouslyEligible = TRUE;
		}
		else
		{
			gArmsDealersInventory[ bArmsDealer ][ usItemIndex ].fPreviouslyEligible = TRUE;
		}
	}

	// roll to see if a transaction occurs
	if (Random(100) < ubChance)
	{
		return(TRUE);
	}
	else
	{
		return(FALSE);
	}
}


UINT8 DetermineInitialInvItems(ArmsDealerID const bArmsDealerID, UINT16 const usItemIndex, UINT8 const ubChances, BOOLEAN const fUsed)
{
	UINT8 ubNumBought;
	UINT8 ubCnt;

	// initial inventory is now rolled for one item at a time, instead of one type at a time, to improve variety
	ubNumBought = 0;
	for (ubCnt = 0; ubCnt < ubChances; ubCnt++)
	{
		if (ItemTransactionOccurs( bArmsDealerID, usItemIndex, DEALER_BUYING, fUsed))
		{
			ubNumBought++;
		}
	}

	return( ubNumBought );
}


UINT8 HowManyItemsAreSold(ArmsDealerID const bArmsDealerID, UINT16 const usItemIndex, UINT8 const ubNumInStock, BOOLEAN const fUsed)
{
	UINT8 ubNumSold;
	UINT8 ubCnt;

	// items are now virtually "sold" one at a time
	ubNumSold = 0;
	for (ubCnt = 0; ubCnt < ubNumInStock; ubCnt++)
	{
		if (ItemTransactionOccurs( bArmsDealerID, usItemIndex, DEALER_SELLING, fUsed))
		{
			ubNumSold++;
		}
	}

	return( ubNumSold );
}



UINT32 ShopDeliveryMinutes()
{
	UINT32 const min = gamepolicy(shop_delivery_hours_min);
	UINT32 const max = gamepolicy(shop_delivery_hours_max);
	return (min + Random(max - min + 1)) * 60;
}


bool ShopOrdersAtStock(UINT32 const wanted, UINT32 const stillHave)
{
	return stillHave * 100 <= wanted * gamepolicy(shop_order_at_stock_percent);
}


UINT8 ShopOrderAmount(UINT32 const missing, UINT32 const percent)
{
	// fractions: up below 100%, so that at least one piece is ordered, down above 100%
	UINT32 const amount = (missing * percent + (percent < 100 ? 99 : 0)) / 100;
	return static_cast<UINT8>(std::min<UINT32>(amount, 255));
}


UINT8 HowManyItemsToReorder(UINT8 ubWanted, UINT8 ubStillHave)
{
	Assert(ubStillHave <= ubWanted);

	auto const& percents = gamepolicy(shop_order_amount_percent);
	UINT32 const percent = percents[Random(static_cast<UINT32>(percents.size()))];
	UINT8 const amount = ShopOrderAmount(ubWanted - ubStillHave, percent);
	// the stock is counted in a UINT8
	return std::min<UINT8>(amount, 255 - ubStillHave);
}



int BobbyRayItemQsortCompare(const void *pArg1, const void *pArg2)
{
	UINT16 usItem1Index;
	UINT16 usItem2Index;
	UINT8  ubItem1Quality;
	UINT8  ubItem2Quality;

	usItem1Index = ( ( STORE_INVENTORY * ) pArg1 ) -> usItemIndex;
	usItem2Index = ( ( STORE_INVENTORY * ) pArg2 ) -> usItemIndex;

	ubItem1Quality = ( ( STORE_INVENTORY * ) pArg1 ) -> ubItemQuality;
	ubItem2Quality = ( ( STORE_INVENTORY * ) pArg2 ) -> ubItemQuality;

	return( CompareItemsForSorting( usItem1Index, usItem2Index, ubItem1Quality, ubItem2Quality ) );
}



int ArmsDealerItemQsortCompare(const void *pArg1, const void *pArg2)
{
	UINT16 usItem1Index;
	UINT16 usItem2Index;
	UINT8  ubItem1Quality;
	UINT8  ubItem2Quality;

	usItem1Index = ( ( INVENTORY_IN_SLOT * ) pArg1 ) -> sItemIndex;
	usItem2Index = ( ( INVENTORY_IN_SLOT * ) pArg2 ) -> sItemIndex;

	ubItem1Quality = ( ( INVENTORY_IN_SLOT * ) pArg1 ) -> ItemObject.bStatus[ 0 ];
	ubItem2Quality = ( ( INVENTORY_IN_SLOT * ) pArg2 ) -> ItemObject.bStatus[ 0 ];

	return( CompareItemsForSorting( usItem1Index, usItem2Index, ubItem1Quality, ubItem2Quality ) );
}


int CompareItemsForSorting(UINT16 const item_index1, UINT16 const item_index2, UINT8 const item_quality1, UINT8 const item_quality2)
{
	// lower category first
	UINT8 const category1 = GetDealerItemCategoryNumber(item_index1);
	UINT8 const category2 = GetDealerItemCategoryNumber(item_index2);
	if (category1 < category2) return -1;
	if (category1 > category2) return  1;

	const ItemModel * item1 = GCM->getItem(item_index1);
	const ItemModel * item2 = GCM->getItem(item_index2);

	// the same category: weakest first
	if (item1->getItemClass() == IC_AMMO && item2->getItemClass() == IC_AMMO)
	{
		// ammo is grouped by calibre first, lower calibre index first
		uint16_t const calibre1 = item1->asAmmo()->calibre->index;
		uint16_t const calibre2 = item2->asAmmo()->calibre->index;
		if (calibre1 < calibre2) return -1;
		if (calibre1 > calibre2) return  1;

		// the same calibre - smaller magazine first
		UINT16 const mag_size1 = item1->asAmmo()->capacity;
		UINT16 const mag_size2 = item2->asAmmo()->capacity;
		if (mag_size1 < mag_size2) return -1;
		if (mag_size1 > mag_size2) return  1;
	}

	// lower shopStockUnlockAtProgress first
	UINT8 const progress1 = item1->getShopStockUnlockAtProgress();
	UINT8 const progress2 = item2->getShopStockUnlockAtProgress();
	if (progress1 < progress2) return -1;
	if (progress1 > progress2) return  1;

	// lower base price first
	UINT16 const price1 = item1->getPrice();
	UINT16 const price2 = item2->getPrice();
	if (price1 < price2) return -1;
	if (price1 > price2) return  1;

	// weapons (guns, launchers, knives, punch weapons...): lower deadliness first
	WeaponModel const* const weapon1 = item1->asWeapon();
	WeaponModel const* const weapon2 = item2->asWeapon();
	if (weapon1 && weapon2)
	{
		UINT8 const deadliness1 = weapon1->ubDeadliness;
		UINT8 const deadliness2 = weapon2->ubDeadliness;
		if (deadliness1 < deadliness2) return -1;
		if (deadliness1 > deadliness2) return  1;
	}

	// lower index first
	if (item_index1 < item_index2) return -1;
	if (item_index1 > item_index2) return  1;

	// same item type = compare item quality, then

	// higher quality first
	if (item_quality1 > item_quality2) return -1;
	if (item_quality1 < item_quality2) return  1;

	// identical items!
	return 0;
}





BOOLEAN CanDealerItemBeSoldUsed( UINT16 usItemIndex )
{
	if ( !( GCM->getItem(usItemIndex)->getFlags() & ITEM_DAMAGEABLE ) )
		return(FALSE);

	// certain items, although they're damagable, shouldn't be sold in a used condition
	// heavy guns (rocket rifles, LAW, tank cannon) were rifles here: sold used
	if (GCM->getItem(usItemIndex)->isGun() && IsHeavyWeapon(usItemIndex)) return TRUE;
	// detonators were misc items here: sold used as before
	if (IsDetonatorItem(usItemIndex)) return DealerItemSortAllowUsed[ISC_MISC];
	return( DealerItemSortAllowUsed[ GetDealerItemCategoryNumber( usItemIndex ) ] );
}
