#ifndef _ARMS_DEALER_INV_INIT__H_
#define	_ARMS_DEALER_INV_INIT__H_

#include "Arms_Dealer.h"
#include "Types.h"


#define LAST_DEALER_ITEM		-1
#define NO_DEALER_ITEM			0

// item suitability categories for dealer inventory initialization, virtual customer sales, and re-ordering
#define ITEM_SUITABILITY_NONE		0
#define ITEM_SUITABILITY_HIGH		1
#define ITEM_SUITABILITY_ALWAYS	2

// Tony, Devin, Bobby Ray: the item's shopStockUnlockAtProgress is above the game progress
// (docs/game-progress-plan.md, stage 3)
bool DealerStockBlockedByProgress(ArmsDealerID bArmsDealer, UINT16 usItemIndex);

#define DEALER_BUYING			0
#define DEALER_SELLING			1


INT8 GetDealersMaxItemAmount(ArmsDealerID, UINT16 usItemIndex);

UINT8   ChanceOfItemTransaction(ArmsDealerID, UINT16 usItemIndex, BOOLEAN fDealerSelling, BOOLEAN fUsed);
BOOLEAN ItemTransactionOccurs(ArmsDealerID, UINT16 usItemIndex, BOOLEAN fDealerSelling, BOOLEAN fUsed);
UINT8 DetermineInitialInvItems(ArmsDealerID, UINT16 usItemIndex, UINT8 ubChances, BOOLEAN fUsed);
UINT8 HowManyItemsAreSold(ArmsDealerID, UINT16 usItemIndex, UINT8 ubNumInStock, BOOLEAN fUsed);
// game.json shop_orders (docs/shop-chances-plan.md), the same for every shop:
// is the stock low enough for an order, pieces to order for one amount_percent value,
// minutes from the order to the delivery (full hours)
bool ShopOrdersAtStock(UINT32 wanted, UINT32 stillHave);
UINT8 ShopOrderAmount(UINT32 missing, UINT32 percent);
UINT32 ShopDeliveryMinutes();
UINT8 HowManyItemsToReorder(UINT8 ubWanted, UINT8 ubStillHave);

int BobbyRayItemQsortCompare(const void *pArg1, const void *pArg2);
int ArmsDealerItemQsortCompare(const void *pArg1, const void *pArg2);
int CompareItemsForSorting( UINT16 usItem1Index, UINT16 usItem2Index, UINT8 ubItem1Quality, UINT8 ubItem2Quality );
// Detonator, remote detonator, remote bomb trigger: sorted with the bombs and
// shown under the sector inventory's explosives filter
bool IsDetonatorItem(UINT16 usItemIndex);
BOOLEAN CanDealerItemBeSoldUsed( UINT16 usItemIndex );

#endif
