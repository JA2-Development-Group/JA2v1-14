#ifndef GROUP_ORDERS_H
#define GROUP_ORDERS_H

#include "JA2Types.h"

// Orders to several of the player's mercs or vehicles at once, out of combat
// (docs/vehicle-groups-plan.md). They live only while they are carried out: they are
// not saved, and a fight, another sector and a stop end them.

// May the rubber band take him: one's own merc on foot, or a vehicle with a crew
bool MayJoinGroup(SOLDIERTYPE const&);

// All mercs of the group walk up to the vehicle and get in one after another while it has
// seats; false: there are not at least two of them, the click is the selected one's
bool OrderGroupToBoard(SOLDIERTYPE& vehicle);

// All vehicles of the group drive (or fly) there, each to a place of its own
void OrderVehicleGroupToMove(GridNo dest);

// His part in such an order is over (he was stopped)
void CancelGroupOrder(SOLDIERTYPE const&);
void CancelGroupOrders();

// Goes on with the orders; called with every overhead tick
void UpdateGroupOrders();

#endif
