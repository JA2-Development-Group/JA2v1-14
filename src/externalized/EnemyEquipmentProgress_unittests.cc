#ifdef WITH_UNITTESTS

// docs/enemy-equipment-progress-plan.md, stage 1: the enemyUseUnlockAtProgress field

#include "DefaultContentManagerUT.h"
#include "ItemModel.h"
#include "Item_Types.h"

#include "gtest/gtest.h"

#include <memory>
#include <vector>

namespace {

using EnemyEquipmentProgress = DefaultContentManagerUT::BaseTest;

std::unique_ptr<ItemModel> MakeItem(uint32_t const itemClass, int const enemyUseUnlockAtProgress)
{
	auto item = std::make_unique<ItemModel>(
		7001, ST::string("TEST_ITEM"), ST::string(), ST::string(), ST::string(),
		itemClass, 0, INVALIDCURS,
		InventoryGraphicsModel(GraphicModel("interface/mdguns.sti", 0), GraphicModel("bigitems/gun00.sti", 0)),
		TilesetTileIndexModel(TileTypeDefines::GUNS, 1),
		0, 0, 0, 0, 0, 0);
	if (enemyUseUnlockAtProgress >= 0) item->setEnemyUseUnlockAtProgress(static_cast<uint8_t>(enemyUseUnlockAtProgress));
	return item;
}

ST::string Apply(ItemModel& item, char const* json)
{
	return ApplyEnemyUseUnlock(item, JsonValue::deserialize(json).toObject());
}

}


TEST(EnemyEquipmentProgressField, leftOutMeansNeverForEnemies)
{
	auto item = MakeItem(IC_GUN, 30);
	EXPECT_TRUE(Apply(*item, "{}").empty());
	EXPECT_FALSE(item->hasEnemyUseUnlock());
}


TEST(EnemyEquipmentProgressField, acceptsStepsOfFive)
{
	auto item = MakeItem(IC_GUN, -1);
	for (int const v : { 0, 5, 55, 100 })
	{
		EXPECT_TRUE(Apply(*item, ST::format("{{\"enemyUseUnlockAtProgress\": {}}}", v).c_str()).empty()) << v;
		EXPECT_TRUE(item->hasEnemyUseUnlock());
		EXPECT_EQ(item->getEnemyUseUnlockAtProgress(), v);
	}
}


TEST(EnemyEquipmentProgressField, rejectsOtherValues)
{
	auto item = MakeItem(IC_GUN, -1);
	for (int const v : { -5, 7, 99, 105 })
	{
		EXPECT_FALSE(Apply(*item, ST::format("{{\"enemyUseUnlockAtProgress\": {}}}", v).c_str()).empty()) << v;
	}
}


TEST(EnemyEquipmentProgressField, warnsAboutMissingLowTiers)
{
	auto gun   = MakeItem(IC_GUN, 20);
	auto vest  = MakeItem(IC_ARMOUR, 25);
	auto knife = MakeItem(IC_BLADE, 0);
	auto nade  = MakeItem(IC_GRENADE, 10);
	auto bomb  = MakeItem(IC_BOMB, 10);
	auto kit   = MakeItem(IC_MEDKIT, -1);   // no tier: kits get a warning too
	std::vector<const ItemModel*> const items{ gun.get(), nullptr, vest.get(), knife.get(), nade.get(), bomb.get(), kit.get() };

	auto const warnings = MissingLowEnemyTiers(items);
	ASSERT_EQ(warnings.size(), 2u);
	EXPECT_NE(warnings[0].find("armour"), -1);
	EXPECT_NE(warnings[0].find("soldiers below it get none"), -1); // B5: not a gun
	EXPECT_NE(warnings[1].find("no kits"), -1);

	// guns above the limit: weaker soldiers still get the lowest tier
	auto const highGun = MakeItem(IC_GUN, 30);
	std::vector<const ItemModel*> const guns{ highGun.get(), vest.get(), knife.get(), nade.get(), bomb.get() };
	auto const gunWarnings = MissingLowEnemyTiers(guns);
	ASSERT_GE(gunWarnings.size(), 2u);
	EXPECT_NE(gunWarnings[0].find("guns"), -1);
	EXPECT_NE(gunWarnings[0].find("weaker soldiers get that tier"), -1);
}


TEST_F(EnemyEquipmentProgress, baseDataForTodaysEnemyItems)
{
	// copied from enemyDropUnlockAtProgress (rounded to 5); ROCKET_RIFLE has no drop limit, so its table row
	struct { char const* name; int progress; } const expected[] =
	{
		{ "GLOCK_17", 5 }, { "SW38", 0 }, { "FNFAL", 75 }, { "ROCKET_RIFLE", 80 },
		{ "COMBAT_KNIFE", 5 }, { "BRASS_KNUCKLES", 0 },
		{ "FLAK_JACKET", 20 }, { "SPECTRA_HELMET", 70 },
		{ "HAND_GRENADE", 60 }, { "BREAK_LIGHT", 30 }, { "MORTAR_SHELL", 90 }, { "TNT", 40 },
		{ "FIRSTAIDKIT", 10 }, { "LASERSCOPE", 80 }, { "CANTEEN", 10 },
	};
	for (auto const& e : expected)
	{
		ItemModel const* const item = cm->getItemByName(e.name);
		ASSERT_NE(item, nullptr) << e.name;
		ASSERT_TRUE(item->hasEnemyUseUnlock()) << e.name;
		EXPECT_EQ(item->getEnemyUseUnlockAtProgress(), e.progress) << e.name;
	}
	// never given to enemies: treated armour, toolkits, detonators, quest guns (the LAW has
	// a tier since docs/explosives-plan.md stage 8: the rocket launchers come by tiers)
	for (char const* const name : { "FLAK_JACKET_18", "TOOLKIT", "DETONATOR", "TANK_CANNON" })
	{
		ItemModel const* const item = cm->getItemByName(name);
		ASSERT_NE(item, nullptr) << name;
		EXPECT_FALSE(item->hasEnemyUseUnlock()) << name;
	}
}


// docs/enemy-drop-progress-plan.md (D13): "enemyDropUnlockAtProgress": "blocked"

namespace {

ST::string ApplyDrop(ItemModel& item, char const* json)
{
	return ApplyEnemyDropUnlock(item, JsonValue::deserialize(json).toObject());
}

}


TEST(EnemyDropUnlockField, numbersAndBlocked)
{
	auto item = MakeItem(IC_GUN, -1);
	EXPECT_TRUE(ApplyDrop(*item, "{}").empty());
	EXPECT_EQ(item->getEnemyDropUnlockAtProgress(), 0);
	EXPECT_FALSE(item->isEnemyDropBlocked());

	EXPECT_TRUE(ApplyDrop(*item, "{\"enemyDropUnlockAtProgress\": 1}").empty());
	EXPECT_EQ(item->getEnemyDropUnlockAtProgress(), 1);
	EXPECT_FALSE(item->isEnemyDropBlocked());

	EXPECT_TRUE(ApplyDrop(*item, "{\"enemyDropUnlockAtProgress\": \"blocked\"}").empty());
	EXPECT_EQ(item->getEnemyDropUnlockAtProgress(), 0);
	EXPECT_TRUE(item->isEnemyDropBlocked());

	EXPECT_TRUE(ApplyDrop(*item, "{\"enemyDropUnlockAtProgress\": 100}").empty());
	EXPECT_EQ(item->getEnemyDropUnlockAtProgress(), 100);
	EXPECT_FALSE(item->isEnemyDropBlocked());
}


TEST(EnemyDropUnlockField, rejectsOtherValues)
{
	auto item = MakeItem(IC_GUN, -1);
	for (char const* const json : { "{\"enemyDropUnlockAtProgress\": 101}", "{\"enemyDropUnlockAtProgress\": -1}",
		"{\"enemyDropUnlockAtProgress\": \"never\"}", "{\"enemyDropUnlockAtProgress\": false}" })
	{
		EXPECT_FALSE(ApplyDrop(*item, json).empty()) << json;
	}
}

// docs/item-unlock-progress-plan.md: the stock field, the old names refused (U1)
TEST(ShopStockUnlockField, numbersOrBlocked)
{
	auto item = MakeItem(IC_GUN, -1);
	auto const apply = [&](char const* const json)
	{
		return ApplyShopStockUnlock(*item, JsonValue::deserialize(json).toObject());
	};
	EXPECT_TRUE(apply("{}").empty());
	EXPECT_EQ(item->getShopStockUnlockAtProgress(), 0);
	EXPECT_TRUE(apply("{\"shopStockUnlockAtProgress\": 45}").empty());
	EXPECT_EQ(item->getShopStockUnlockAtProgress(), 45);
	// the drop field doesn't touch it
	EXPECT_TRUE(ApplyDrop(*item, "{\"enemyDropUnlockAtProgress\": 10}").empty());
	EXPECT_EQ(item->getShopStockUnlockAtProgress(), 45);
	for (char const* const json : { "{\"shopStockUnlockAtProgress\": 101}", "{\"shopStockUnlockAtProgress\": -1}",
		"{\"shopStockUnlockAtProgress\": \"never\"}", "{\"shopStockUnlockAtProgress\": \"Blocked\"}" })
	{
		EXPECT_FALSE(apply(json).empty()) << json;
	}

	// "blocked" (section 7), apart from the drop field's
	EXPECT_FALSE(item->isShopStockBlocked());
	EXPECT_TRUE(apply("{\"shopStockUnlockAtProgress\": \"blocked\"}").empty());
	EXPECT_TRUE(item->isShopStockBlocked());
	EXPECT_FALSE(item->isEnemyDropBlocked());
	EXPECT_EQ(item->getShopStockUnlockAtProgress(), 0);
	EXPECT_TRUE(apply("{\"shopStockUnlockAtProgress\": 45}").empty());
	EXPECT_FALSE(item->isShopStockBlocked());
}


TEST(UnlockFields, oldNamesAreRefused)
{
	auto item = MakeItem(IC_GUN, -1);
	auto const refuse = [&](char const* const json)
	{
		return RefuseOldUnlockFields(*item, JsonValue::deserialize(json).toObject());
	};
	EXPECT_TRUE(refuse("{\"enemyUseUnlockAtProgress\": 5, \"enemyDropUnlockAtProgress\": 5}").empty());
	ST::string const use = refuse("{\"minEnemyProgress\": 5}");
	EXPECT_NE(use.find("enemyUseUnlockAtProgress"), -1);
	ST::string const drop = refuse("{\"minDropProgress\": 5}");
	EXPECT_NE(drop.find("enemyDropUnlockAtProgress"), -1);
	EXPECT_NE(drop.find("shopStockUnlockAtProgress"), -1);
}

#endif
