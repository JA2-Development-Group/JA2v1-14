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
