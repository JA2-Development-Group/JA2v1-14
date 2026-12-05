# Chances of the shops in game.json (2026-12-02)

`shop_chances` in `game.json` sets the chances that were fixed in the code before. The default
values are the old ones, so the shops work as before until they are changed.

| List | What it sets | When it is rolled |
|---|---|---|
| `delivery_chance` | the shop gets the item | new game: once per piece on the list; later: once per item, every day at 9:00, when half of the stock or less is left and nothing is on order |
| `sale_base_chance` | other customers buy a piece | once per piece in stock, every day at 9:00, before the orders |

Sale: `(sale_base_chance + shopStockUnlockAtProgress / 2) / 2`; used items half of that.

Keys: `bobby_ray`, the dealers by name (in the order of `ArmsDealerID`), `default` for the dealers
that are not listed, `staple` for the staple items in every shop. Values 0-100. A wrong name or
value stops the game at the start with a message.

- One number did both jobs before; now a dealer can get more without selling out faster.
- `bNotBuyable`, `"blocked"` and items not unlocked yet are still never delivered, and go at once
  when a dealer has one.
- The formula holds for a base chance of 0 and 100 too.
- Code: `ReadShopChances()` (DefaultGamePolicy.cc), `ChanceOfItemTransaction()`
  (ArmsDealerInvInit.cc); unit tests `shopChances`, `readFromGameJson`.

## Delivery time (2026-12-02)

Every shop: 24-48 full hours from the order (`ShopDeliveryMinutes()`). Orders are placed at 9:00,
so they arrive at a full hour between 9:00 the next day and 9:00 the day after. Before: Bobby Ray
24-36 hours, the local dealers always the next day (the day was compared with `>=`, so the
2-3 days of Tony and Devin never worked).

- `uiOrderArrivalTime` of the local dealers is in world minutes now; `DeliverArmsDealersOrders()`
  runs every hour (`HandleHourlyUpdate()`). Orders in an older save arrive at the next full hour.
- Tony's limits (2 big guns, 3 handguns, 8 ammo) are applied after a delivery too.
- Unchanged: the first delivery after an item becomes available comes at once.
- Unit tests `shopDeliveryTime`, `dealerOrderArrivesOnTime`.

## Orders in game.json (2026-12-02)

`shop_orders`, the same for Bobby Ray and all local dealers; the defaults keep the rules.

| Entry | Default | Meaning |
|---|---|---|
| `order_at_stock_percent` | 50 | a shop orders when this part of the list amount or less is left (after the sales) |
| `delivery_hours` | [24, 48] | hours from the order to the delivery, a random full hour |
| `amount_percent` | [50, 100, 150] | pieces ordered in percent of the missing ones; one value is picked, each with the same chance |

Fractions are rounded up below 100 and down above 100, as before. An order never takes the stock
above 255 (it is counted in a UINT8). Wrong values stop the game at the start with a message.
Code: `ReadShopOrders()`, `ShopOrdersAtStock()`, `ShopOrderAmount()`; unit tests `shopOrders`,
`ShopOrders.readFromGameJson`.
