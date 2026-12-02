#ifdef WITH_UNITTESTS

// Gun stacks with a condition per unit, docs/gun-stacking-plan.md stage 1,
// and enemy drops limited by progress, docs/enemy-drop-progress-plan.md.

#include "DefaultContentManager.h"
#include "DefaultContentManagerUT.h"
#include "GameInstance.h"
#include "Item_Types.h"
#include "Items.h"
#include "LoadSaveData.h"
#include "LoadSaveObjectType.h"
#include "GamePolicy.h"
#include "DefaultGamePolicy.h"
#include "Exceptions.h"
#include "json/Json.h"
#include "ItemModel.h"
#include "MagazineModel.h"
#include "WeaponModels.h"
#include "CalibreModel.h"
#include "Soldier_Control.h"
#include "Strategic_Status.h"
#include "Campaign.h"
#include "Campaign_Types.h"
#include "Quests.h"
#include "ArmsDealerInvInit.h"
#include "Weapons.h"
#include "SamSiteModel.h"
#include "strategic/TownModel.h"

#include "gtest/gtest.h"

#include <map>
#include <memory>

namespace {

struct GunStackTest : public ::testing::Test
{
	std::unique_ptr<DefaultContentManager> cm;

	void SetUp() override
	{
		cm.reset(DefaultContentManagerUT::createDefaultCMForTesting());
		ASSERT_TRUE(cm->loadGameData());
		GCM = cm.get();
	}

	void TearDown() override
	{
		GCM = nullptr;
	}

	static OBJECTTYPE Gun(INT8 const status)
	{
		OBJECTTYPE o{};
		CreateItem(GLOCK_17, status, &o);
		return o;
	}

	static void ExpectSameAmmo(OBJECTTYPE const& a, OBJECTTYPE const& b)
	{
		EXPECT_EQ(a.ubGunAmmoType,  b.ubGunAmmoType);
		EXPECT_EQ(a.ubGunShotsLeft, b.ubGunShotsLeft);
		EXPECT_EQ(a.usGunAmmoItem,  b.usGunAmmoItem);
		EXPECT_EQ(a.bGunAmmoStatus, b.bGunAmmoStatus);
	}
};

}


TEST_F(GunStackTest, unitStatusOfGunsAndOtherItems)
{
	OBJECTTYPE gun = Gun(90);
	EXPECT_EQ(UnitStatus(gun, 0), 90);
	SetUnitStatus(gun, 1, 40);
	SetUnitStatus(gun, MAX_GUNS_PER_STACK - 1, 30);
	EXPECT_EQ(gun.bGunUnitStatus[0], 40);
	EXPECT_EQ(UnitStatus(gun, 1), 40);
	EXPECT_EQ(UnitStatus(gun, MAX_GUNS_PER_STACK - 1), 30);
	// the ammo bytes are untouched
	ExpectSameAmmo(gun, Gun(90));
	// beyond the last unit: nothing is written
	SetUnitStatus(gun, MAX_GUNS_PER_STACK, 10);
	EXPECT_EQ(UnitStatus(gun, MAX_GUNS_PER_STACK), 0);

	OBJECTTYPE kit{};
	CreateItem(FIRSTAIDKIT, 70, &kit);
	SetUnitStatus(kit, 3, 55);
	EXPECT_EQ(kit.bStatus[3], 55);
	EXPECT_EQ(UnitStatus(kit, 3), 55);
}


TEST_F(GunStackTest, gunsOfDifferentConditionStackAndSplit)
{
	OBJECTTYPE const reference = Gun(90);
	OBJECTTYPE a = Gun(90);
	OBJECTTYPE b = Gun(40);
	OBJECTTYPE c = Gun(70);
	ASSERT_TRUE(CanGunsStack(a, b));

	StackObjs(&b, &a, 1);
	StackObjs(&c, &a, 1);
	EXPECT_EQ(a.ubNumberOfObjects, 3);
	EXPECT_EQ(b.usItem, NOTHING);
	EXPECT_EQ(UnitStatus(a, 0), 90);
	EXPECT_EQ(UnitStatus(a, 1), 40);
	EXPECT_EQ(UnitStatus(a, 2), 70);
	ExpectSameAmmo(a, reference);

	// take the middle one out
	OBJECTTYPE out{};
	GetObjFrom(&a, 1, &out);
	EXPECT_EQ(out.usItem, GLOCK_17);
	EXPECT_EQ(out.ubNumberOfObjects, 1);
	EXPECT_EQ(out.bGunStatus, 40);
	EXPECT_EQ(UnitStatus(out, 1), 0);
	ExpectSameAmmo(out, reference);
	EXPECT_EQ(a.ubNumberOfObjects, 2);
	EXPECT_EQ(UnitStatus(a, 0), 90);
	EXPECT_EQ(UnitStatus(a, 1), 70);
	ExpectSameAmmo(a, reference);

	// remove the first one: the next one becomes unit 0
	RemoveObjFrom(&a, 0);
	EXPECT_EQ(a.ubNumberOfObjects, 1);
	EXPECT_EQ(a.bGunStatus, 70);
	ExpectSameAmmo(a, reference);
}


TEST_F(GunStackTest, sortAndSwapUseTheUnitCondition)
{
	OBJECTTYPE const reference = Gun(90);
	OBJECTTYPE a = Gun(20);
	OBJECTTYPE b = Gun(90);
	OBJECTTYPE c = Gun(50);
	StackObjs(&b, &a, 1);
	StackObjs(&c, &a, 1);

	SortItemStackByStatus(&a);
	EXPECT_EQ(UnitStatus(a, 0), 90);
	EXPECT_EQ(UnitStatus(a, 1), 50);
	EXPECT_EQ(UnitStatus(a, 2), 20);
	ExpectSameAmmo(a, reference);

	OBJECTTYPE d = Gun(60);
	EXPECT_TRUE(PlaceObjectAtObjectIndex(&d, &a, 2));
	EXPECT_EQ(d.bGunStatus, 20);
	EXPECT_EQ(UnitStatus(a, 2), 60);
	ExpectSameAmmo(a, reference);
	ExpectSameAmmo(d, reference);
}


TEST_F(GunStackTest, differentAmmoOrAttachmentsDontStack)
{
	OBJECTTYPE a = Gun(90);
	OBJECTTYPE b = Gun(90);
	b.ubGunShotsLeft = a.ubGunShotsLeft - 1;
	EXPECT_FALSE(CanGunsStack(a, b));

	OBJECTTYPE c = Gun(90);
	c.usAttachItem[0]  = LASERSCOPE;
	c.bAttachStatus[0] = 100;
	EXPECT_FALSE(CanGunsStack(a, c));

	OBJECTTYPE d = Gun(90);
	d.usAttachItem[0]  = LASERSCOPE;
	d.bAttachStatus[0] = 80;
	EXPECT_FALSE(CanGunsStack(c, d));
	d.bAttachStatus[0] = 100;
	EXPECT_TRUE(CanGunsStack(c, d));
}


TEST_F(GunStackTest, emptyGunsStackWhateverTheyLastHeld)
{
	// an unloaded gun keeps its last magazine in usGunAmmoItem
	OBJECTTYPE a = Gun(90);
	OBJECTTYPE b = Gun(70);
	b.usGunAmmoItem  = a.usGunAmmoItem + 1;
	b.ubGunAmmoType  = a.ubGunAmmoType + 1;
	b.bGunAmmoStatus = a.bGunAmmoStatus - 10;
	EXPECT_FALSE(CanGunsStack(a, b)); // loaded: different ammo

	a.ubGunShotsLeft = 0;
	b.ubGunShotsLeft = 0;
	EXPECT_TRUE(CanGunsStack(a, b));

	b.usAttachItem[0]  = LASERSCOPE; // attachments still count
	b.bAttachStatus[0] = 100;
	EXPECT_FALSE(CanGunsStack(a, b));
}


TEST_F(GunStackTest, createItemsKeepsTheAmmo)
{
	OBJECTTYPE const reference = Gun(80);
	OBJECTTYPE o{};
	CreateItems(GLOCK_17, 80, 3, &o);
	EXPECT_EQ(o.ubNumberOfObjects, 3);
	for (UINT8 i = 0; i != 3; ++i) EXPECT_EQ(UnitStatus(o, i), 80);
	ExpectSameAmmo(o, reference);

	CreateItems(GLOCK_17, 80, MAX_OBJECTS_PER_SLOT, &o);
	EXPECT_EQ(o.ubNumberOfObjects, MAX_GUNS_PER_STACK);
	ExpectSameAmmo(o, reference);
}


TEST_F(GunStackTest, stackSizes)
{
	// game.json gun_stack_size (94) for guns without their own stackSize
	EXPECT_EQ(GunStackSize(GLOCK_17), 94);
	EXPECT_EQ(SectorSlotLimit(GLOCK_17), 94);
	EXPECT_EQ(SectorSlotLimit(G41), 94);
	// a merc's own slots keep one gun (G7)
	EXPECT_LE(ItemSlotLimit(GLOCK_17, BIGPOCK1POS), 1);
	EXPECT_EQ(ItemSlotLimit(G41, BIGPOCK1POS), 0);
	// other items keep their big pocket limit
	EXPECT_EQ(GunStackSize(CLIP9_15), 1);
	EXPECT_EQ(SectorSlotLimit(CLIP9_15), ItemSlotLimit(CLIP9_15, BIGPOCK1POS));
}


TEST_F(GunStackTest, removingAnAttachmentGivesOnePerGun)
{
	OBJECTTYPE a = Gun(90);
	OBJECTTYPE b = Gun(40);
	for (OBJECTTYPE* o : { &a, &b })
	{
		o->usAttachItem[0]  = LASERSCOPE;
		o->bAttachStatus[0] = 80;
	}
	StackObjs(&b, &a, 1);
	ASSERT_EQ(a.ubNumberOfObjects, 2);

	OBJECTTYPE scopes{};
	ASSERT_TRUE(RemoveAttachment(&a, 0, &scopes));
	EXPECT_EQ(scopes.usItem, LASERSCOPE);
	EXPECT_EQ(scopes.ubNumberOfObjects, 2);
	EXPECT_EQ(scopes.bStatus[0], 80);
	EXPECT_EQ(scopes.bStatus[1], 80);
	EXPECT_EQ(a.usAttachItem[0], NOTHING);
	EXPECT_EQ(a.ubNumberOfObjects, 2);
	EXPECT_EQ(UnitStatus(a, 1), 40);
}


TEST_F(GunStackTest, saveKeepsEveryUnitCondition)
{
	OBJECTTYPE a = Gun(90);
	OBJECTTYPE b = Gun(40);
	OBJECTTYPE c = Gun(70);
	StackObjs(&b, &a, 1);
	StackObjs(&c, &a, 1);

	uint8_t data[272]{};
	{
		DataWriter d{data};
		InjectObject(d, &a);
	}
	OBJECTTYPE loaded{};
	{
		DataReader d{data};
		ExtractObject(d, &loaded);
	}
	EXPECT_EQ(loaded.ubNumberOfObjects, 3);
	EXPECT_EQ(UnitStatus(loaded, 0), 90);
	EXPECT_EQ(UnitStatus(loaded, 1), 40);
	EXPECT_EQ(UnitStatus(loaded, 2), 70);
	ExpectSameAmmo(loaded, a);
}


// docs/large-magazines-plan.md: two-byte round counters

namespace {

OBJECTTYPE Belts(std::initializer_list<UINT16> const rounds)
{
	OBJECTTYPE o{};
	CreateItem(GCM->getItemByName("CLIP762N_100_HP")->getItemIndex(), 100, &o);
	UINT8 n = 0;
	for (UINT16 const r : rounds) o.ubShotsLeft[n++] = r;
	o.ubNumberOfObjects = n;
	return o;
}

}


TEST_F(GunStackTest, largeMagazinesKeepTheirRoundsInAStack)
{
	OBJECTTYPE a = Belts({ 300, 2, 9999 });

	// moving units keeps every round
	OBJECTTYPE one{};
	GetObjFrom(&a, 0, &one);
	EXPECT_EQ(one.ubNumberOfObjects, 1);
	EXPECT_EQ(one.ubShotsLeft[0], 300);
	ASSERT_EQ(a.ubNumberOfObjects, 2);
	EXPECT_EQ(a.ubShotsLeft[0], 2);
	EXPECT_EQ(a.ubShotsLeft[1], 9999);

	StackObjs(&one, &a, 1);
	ASSERT_EQ(a.ubNumberOfObjects, 3);
	EXPECT_EQ(a.ubShotsLeft[2], 300);

	SwapStackUnits(a, 0, a, 2);
	EXPECT_EQ(a.ubShotsLeft[0], 300);
	EXPECT_EQ(a.ubShotsLeft[2], 2);

	SortItemStackByStatus(&a); // by the share of the capacity (100), fullest first
	EXPECT_EQ(a.ubShotsLeft[0], 9999);
	EXPECT_EQ(a.ubShotsLeft[2], 2);

	OBJECTTYPE b{};
	CreateItems(a.usItem, 100, 4, &b);
	for (UINT8 i = 0; i != 4; ++i) EXPECT_EQ(b.ubShotsLeft[i], 100) << int{i};

	// the merge points of a magazine are its rounds
	SetStackUnitPoints(a, 1, 7000);
	EXPECT_EQ(StackUnitPoints(a, 1), 7000);
	EXPECT_EQ(UnitStatus(a, 1), 127); // the status of a magazine, at most 127
	EXPECT_EQ(TotalPoints(&a), 9999 + 7000 + 2);
}


TEST_F(GunStackTest, largeMagazinesAndGunsSurviveASave)
{
	OBJECTTYPE const belts = Belts({ 300, 10000, 1 });
	OBJECTTYPE gun = Gun(90);
	gun.ubGunShotsLeft = 5000;

	for (OBJECTTYPE const* const o : { &belts, static_cast<OBJECTTYPE const*>(&gun) })
	{
		uint8_t data[272]{};
		{
			DataWriter d{data};
			InjectObject(d, o);
		}
		OBJECTTYPE loaded{};
		{
			DataReader d{data};
			ExtractObject(d, &loaded);
		}
		EXPECT_EQ(loaded.ubNumberOfObjects, o->ubNumberOfObjects);
		if (o == &belts)
		{
			EXPECT_EQ(loaded.ubShotsLeft[0], 300);
			EXPECT_EQ(loaded.ubShotsLeft[1], 10000);
			EXPECT_EQ(loaded.ubShotsLeft[2], 1);
		}
		else
		{
			EXPECT_EQ(loaded.ubGunShotsLeft, 5000);
			ExpectSameAmmo(loaded, gun);
			EXPECT_EQ(UnitStatus(loaded, 0), 90);
		}
	}
}


// Enemy drops limited by game progress, docs/enemy-drop-progress-plan.md stage 1.

namespace {

struct DropProgressTest : public GunStackTest
{
	// docs/game-progress-plan.md: progress p (even) from first visits of the counted sectors
	static void ClearGameProgress()
	{
		for (auto& si : SectorInfo) si.uiFlags &= ~SF_PROGRESS_VISITED;
		for (auto& q : gubQuest) q = QUESTNOTSTARTED;
		for (auto& b : gStrategicStatus.ubGameProgressQuestsDone) b = 0;
		gStrategicStatus.ubGameProgressAnnounced = 0;
	}

	static void SetGameProgress(UINT8 const p)
	{
		ClearGameProgress();
		for (auto const& town : GCM->getTowns())
		{
			for (UINT8 const id : town.second->sectorIDs)
			{
				if (GameProgressPercentage() >= p) break;
				SectorInfo[id].uiFlags |= SF_PROGRESS_VISITED;
			}
		}
		ASSERT_EQ(GameProgressPercentage(), p);
	}
	static void SetMinDrop(UINT16 const item, UINT8 const progress)
	{
		const_cast<ItemModel*>(GCM->getItem(item))->setEnemyDropUnlockAtProgress(progress);
	}
	static void SetShopStock(UINT16 const item, UINT8 const progress)
	{
		const_cast<ItemModel*>(GCM->getItem(item))->setShopStockUnlockAtProgress(progress);
	}

	static OBJECTTYPE ScopedGun()
	{
		OBJECTTYPE o = Gun(90);
		o.usAttachItem[0]  = LASERSCOPE;
		o.bAttachStatus[0] = 80;
		return o;
	}
};

}


TEST_F(DropProgressTest, itemsWithoutThresholdAlwaysDrop)
{
	SetMinDrop(GLOCK_17, 0);
	SetMinDrop(LASERSCOPE, 0);
	OBJECTTYPE o = ScopedGun();
	EXPECT_TRUE(ApplyDropProgressLimit(o, 0));
	EXPECT_EQ(o.usAttachItem[0], LASERSCOPE);
}


TEST_F(DropProgressTest, itemBelowItsThresholdDoesNotDrop)
{
	SetMinDrop(GLOCK_17, 30);
	SetMinDrop(LASERSCOPE, 0);
	OBJECTTYPE o = ScopedGun();
	EXPECT_FALSE(ApplyDropProgressLimit(o, 29));
	EXPECT_TRUE(ApplyDropProgressLimit(o, 30));
	EXPECT_TRUE(ApplyDropProgressLimit(o, 100));
	OBJECTTYPE nothing{};
	EXPECT_TRUE(ApplyDropProgressLimit(nothing, 0));
}


TEST_F(DropProgressTest, blockedAttachmentIsRemoved)
{
	SetMinDrop(GLOCK_17, 0);
	SetMinDrop(LASERSCOPE, 80);
	OBJECTTYPE o = ScopedGun();
	EXPECT_TRUE(ApplyDropProgressLimit(o, 80));
	EXPECT_EQ(o.usAttachItem[0], LASERSCOPE);
	EXPECT_EQ(o.bAttachStatus[0], 80);

	EXPECT_TRUE(ApplyDropProgressLimit(o, 79));
	EXPECT_EQ(o.usAttachItem[0], NOTHING);
	EXPECT_EQ(o.bAttachStatus[0], 0);
	EXPECT_EQ(o.usItem, GLOCK_17);
	EXPECT_EQ(o.bGunStatus, 90);
}


TEST_F(DropProgressTest, onlyTheEnemyTeamIsLimited)
{
	SetMinDrop(GLOCK_17, 50);
	SetGameProgress(20);

	auto s = SOLDIERTYPE{};
	OBJECTTYPE o = Gun(90);
	s.bTeam = ENEMY_TEAM;
	EXPECT_FALSE(ApplyEnemyDropProgressLimit(s, o));
	for (INT8 const team : { OUR_TEAM, MILITIA_TEAM, CIV_TEAM, CREATURE_TEAM })
	{
		s.bTeam = team;
		EXPECT_TRUE(ApplyEnemyDropProgressLimit(s, o));
	}

	// the record reaches the threshold
	s.bTeam = ENEMY_TEAM;
	SetGameProgress(50);
	EXPECT_TRUE(ApplyEnemyDropProgressLimit(s, o));
	SetGameProgress(0);
}


TEST_F(DropProgressTest, pickedUpObjectsAndSwitchOffAreNotLimited)
{
	SetMinDrop(GLOCK_17, 50);
	SetGameProgress(0);
	auto s = SOLDIERTYPE{};
	s.bTeam = ENEMY_TEAM;

	OBJECTTYPE o = Gun(90);
	o.fFlags |= OBJECT_PICKED_UP;
	EXPECT_TRUE(ApplyEnemyDropProgressLimit(s, o));

	OBJECTTYPE p = Gun(90);
	ASSERT_TRUE(gamepolicy(enemy_drop_unlock_by_progress));
	const_cast<GamePolicy*>(GCM->getGamePolicy())->enemy_drop_unlock_by_progress = false;
	EXPECT_TRUE(ApplyEnemyDropProgressLimit(s, p));
	const_cast<GamePolicy*>(GCM->getGamePolicy())->enemy_drop_unlock_by_progress = true;
	SetGameProgress(0);
}


TEST_F(DropProgressTest, blockedItemForTheWeaponDropRecord)
{
	SetMinDrop(GLOCK_17, 50);
	SetMinDrop(G41, 0);
	SetGameProgress(48);
	EXPECT_TRUE(EnemyDropBlockedByProgress(GLOCK_17));
	EXPECT_FALSE(EnemyDropBlockedByProgress(G41));
	EXPECT_FALSE(EnemyDropBlockedByProgress(NOTHING));
	SetGameProgress(50);
	EXPECT_FALSE(EnemyDropBlockedByProgress(GLOCK_17));

	SetGameProgress(0);
	const_cast<GamePolicy*>(GCM->getGamePolicy())->enemy_drop_unlock_by_progress = false;
	EXPECT_FALSE(EnemyDropBlockedByProgress(GLOCK_17));
	const_cast<GamePolicy*>(GCM->getGamePolicy())->enemy_drop_unlock_by_progress = true;
	SetGameProgress(0);
}


TEST_F(DropProgressTest, blockedItemNeverDropsFromEnemies)
{
	// D13: "enemyDropUnlockAtProgress": "blocked"
	const_cast<ItemModel*>(GCM->getItem(GLOCK_17))->setEnemyDropBlocked(true);
	SetMinDrop(GLOCK_17, 0);
	SetGameProgress(70); // any progress: the word, not a number, blocks it

	auto s = SOLDIERTYPE{};
	OBJECTTYPE o = Gun(90);
	s.bTeam = ENEMY_TEAM;
	EXPECT_FALSE(ApplyEnemyDropProgressLimit(s, o));
	EXPECT_TRUE(EnemyDropBlockedByProgress(GLOCK_17));
	for (INT8 const team : { OUR_TEAM, MILITIA_TEAM, CIV_TEAM, CREATURE_TEAM })
	{
		s.bTeam = team;
		EXPECT_TRUE(ApplyEnemyDropProgressLimit(s, o));
	}

	// also with the progress limits off
	s.bTeam = ENEMY_TEAM;
	const_cast<GamePolicy*>(GCM->getGamePolicy())->enemy_drop_unlock_by_progress = false;
	EXPECT_FALSE(ApplyEnemyDropProgressLimit(s, o));
	EXPECT_TRUE(EnemyDropBlockedByProgress(GLOCK_17));
	const_cast<GamePolicy*>(GCM->getGamePolicy())->enemy_drop_unlock_by_progress = true;

	// picked up by the enemy (maybe the player's own): still drops (D9)
	OBJECTTYPE p = Gun(90);
	p.fFlags |= OBJECT_PICKED_UP;
	EXPECT_TRUE(ApplyEnemyDropProgressLimit(s, p));

	// dealers treat it like 0
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_TONY, GLOCK_17));
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_BOBBYR, GLOCK_17));
	SetGameProgress(0);
}


TEST_F(DropProgressTest, blockedAttachmentIsAlwaysRemoved)
{
	SetMinDrop(GLOCK_17, 0);
	SetMinDrop(LASERSCOPE, 0);
	const_cast<ItemModel*>(GCM->getItem(LASERSCOPE))->setEnemyDropBlocked(true);
	OBJECTTYPE o = ScopedGun();
	EXPECT_TRUE(ApplyDropProgressLimit(o, 100));
	EXPECT_EQ(o.usAttachItem[0], NOTHING);
	EXPECT_EQ(o.usItem, GLOCK_17);
}


TEST_F(DropProgressTest, pickingUpMarksTheObject)
{
	SetMinDrop(GLOCK_17, 50);
	SetGameProgress(0);
	auto enemy = SOLDIERTYPE{};
	enemy.bTeam = ENEMY_TEAM;
	auto merc = SOLDIERTYPE{};
	merc.bTeam = OUR_TEAM;

	// an enemy picks up the player's Glock: it may drop again
	OBJECTTYPE o = Gun(90);
	MarkObjectPickedUpBy(enemy, o);
	EXPECT_TRUE(o.fFlags & OBJECT_PICKED_UP);
	EXPECT_TRUE(ApplyEnemyDropProgressLimit(enemy, o));

	// a merc takes it: the mark goes away
	MarkObjectPickedUpBy(merc, o);
	EXPECT_FALSE(o.fFlags & OBJECT_PICKED_UP);
	EXPECT_FALSE(ApplyEnemyDropProgressLimit(enemy, o));

	// an unknown owner is never limited
	EXPECT_TRUE(ApplyEnemyDropProgressLimit(static_cast<SOLDIERTYPE const*>(nullptr), o));
	EXPECT_FALSE(ApplyEnemyDropProgressLimit(&enemy, o));
	SetGameProgress(0);
}




// docs/game-progress-plan.md
TEST_F(DropProgressTest, gameProgressFromVisitsAndQuests)
{
	ClearGameProgress();
	EXPECT_EQ(GameProgressPercentage(), 0);

	// SF_ALREADY_VISITED alone does not count
	UINT32 const a9Flags = SectorInfo[SGPSector(9, 1).AsByte()].uiFlags;
	SectorInfo[SGPSector(9, 1).AsByte()].uiFlags |= SF_ALREADY_VISITED;
	EXPECT_EQ(GameProgressPercentage(), 0);
	SectorInfo[SGPSector(9, 1).AsByte()].uiFlags = a9Flags;

	// a town sector (A9) and a wilderness sector (A1, not counted)
	SectorInfo[SGPSector(9, 1).AsByte()].uiFlags |= SF_PROGRESS_VISITED;
	SectorInfo[SGPSector(1, 1).AsByte()].uiFlags |= SF_PROGRESS_VISITED;
	EXPECT_EQ(GameProgressVisitedEntries(), 1);
	EXPECT_EQ(GameProgressPercentage(), 2);

	// N4: Meduna town sector and SAM site, counts twice (P1)
	SectorInfo[SGPSector(4, 14).AsByte()].uiFlags |= SF_PROGRESS_VISITED;
	EXPECT_EQ(GameProgressVisitedEntries(), 3);
	EXPECT_EQ(GameProgressPercentage(), 6);

	// quests: done counts, in progress does not, 8 and 9 never (P2)
	gubQuest[QUEST_DELIVER_LETTER] = QUESTDONE;
	gubQuest[QUEST_FOOD_ROUTE]     = QUESTINPROGRESS;
	gubQuest[QUEST_HELD_IN_ALMA]   = QUESTDONE;
	gubQuest[QUEST_INTERROGATION]  = QUESTDONE;
	EXPECT_EQ(GameProgressDoneQuests(), 1);
	EXPECT_EQ(GameProgressPercentage(), 8);

	// a done quest set back to "in progress": its progress stays
	gubQuest[QUEST_DELIVER_LETTER] = QUESTINPROGRESS;
	EXPECT_EQ(GameProgressPercentage(), 8);
	// ... a new visit meanwhile still adds
	SectorInfo[SGPSector(10, 1).AsByte()].uiFlags |= SF_PROGRESS_VISITED;
	EXPECT_EQ(GameProgressPercentage(), 10);
	// ... and completing the same quest again gives nothing more
	gubQuest[QUEST_DELIVER_LETTER] = QUESTDONE;
	EXPECT_EQ(GameProgressDoneQuests(), 1);
	EXPECT_EQ(GameProgressPercentage(), 10);

	// EndQuest path notes the quest even if it is never read as done
	GameProgressNoteQuestDone(QUEST_FOOD_ROUTE);
	GameProgressNoteQuestDone(QUEST_INTERROGATION); // not counted
	EXPECT_EQ(GameProgressDoneQuests(), 2);
	EXPECT_EQ(GameProgressPercentage(), 12);

	// everything: 40 entries + 21 quests = 122%, capped at 100
	int quests = 0;
	for (UINT8 q = 0; q < MAX_QUESTS; ++q)
	{
		if (IsGameProgressQuest(q)) { gubQuest[q] = QUESTDONE; ++quests; }
	}
	EXPECT_EQ(quests, 21);
	EXPECT_EQ(GameProgressDoneQuests(), 21);
	for (auto const& town : GCM->getTowns())
		for (UINT8 const id : town.second->sectorIDs) SectorInfo[id].uiFlags |= SF_PROGRESS_VISITED;
	for (auto const* const sam : GCM->getSamSites()) SectorInfo[sam->sectorId].uiFlags |= SF_PROGRESS_VISITED;
	EXPECT_EQ(GameProgressVisitedEntries(), 40);
	EXPECT_EQ(GameProgressPercentage(), 100);

	ClearGameProgress();
}


// docs/game-progress-plan.md, stage 3: dealer stock follows shopStockUnlockAtProgress
TEST_F(DropProgressTest, dealerStockFollowsShopStockUnlock)
{
	int const savedScope = GCM->getItem(LASERSCOPE)->getShopStockUnlockAtProgress();
	int const savedKit = GCM->getItem(FIRSTAIDKIT)->getShopStockUnlockAtProgress();
	SetShopStock(LASERSCOPE, 30);
	SetShopStock(FIRSTAIDKIT, 10);

	// Bobby Ray: up to the progress; Tony and Devin: up to progress + 10
	SetGameProgress(28);
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_BOBBYR, LASERSCOPE));
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_TONY, LASERSCOPE));
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_DEVIN, LASERSCOPE));
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, LASERSCOPE, DEALER_BUYING, FALSE), 0);
	for (ArmsDealerID const d : { ARMS_DEALER_BOBBYR, ARMS_DEALER_TONY, ARMS_DEALER_DEVIN })
	{
		EXPECT_FALSE(DealerStockBlockedByProgress(d, FIRSTAIDKIT)) << int(d);
	}
	SetShopStock(LASERSCOPE, 40);
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_TONY, LASERSCOPE));  // 40 > 28 + 10
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_DEVIN, LASERSCOPE));
	SetGameProgress(30);
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_TONY, LASERSCOPE)); // 40 <= 30 + 10
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_DEVIN, LASERSCOPE));
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_BOBBYR, LASERSCOPE));
	// every other dealer is limited too, without a lead
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_KEITH, LASERSCOPE));  // 40 > 30
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_FRANZ, LASERSCOPE));
	SetShopStock(FIRSTAIDKIT, 30);
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_KEITH, FIRSTAIDKIT)); // 30 <= 30
	EXPECT_GT(ChanceOfItemTransaction(ARMS_DEALER_KEITH, FIRSTAIDKIT, DEALER_BUYING, FALSE), 0);
	SetShopStock(FIRSTAIDKIT, 32);
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, FIRSTAIDKIT, DEALER_BUYING, FALSE), 0);

	// reached
	SetShopStock(LASERSCOPE, 30);
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_BOBBYR, LASERSCOPE));
	EXPECT_GT(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, LASERSCOPE, DEALER_BUYING, FALSE), 0);

	// staple items are limited too
	SetShopStock(FIRSTAIDKIT, 50);
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_TONY, FIRSTAIDKIT));
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_TONY, FIRSTAIDKIT, DEALER_BUYING, FALSE), 0);

	// switch off: no limit
	const_cast<GamePolicy*>(GCM->getGamePolicy())->shop_stock_unlock_by_progress = false;
	SetGameProgress(0);
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_TONY, FIRSTAIDKIT));
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, LASERSCOPE, DEALER_BUYING, FALSE), 75);
	const_cast<GamePolicy*>(GCM->getGamePolicy())->shop_stock_unlock_by_progress = true;

	// docs/item-unlock-progress-plan.md: the drop and the stock field are independent
	SetGameProgress(30);
	SetShopStock(LASERSCOPE, 30);
	SetMinDrop(LASERSCOPE, 100);
	EXPECT_FALSE(DealerStockBlockedByProgress(ARMS_DEALER_BOBBYR, LASERSCOPE));
	EXPECT_TRUE(EnemyDropBlockedByProgress(LASERSCOPE));
	SetShopStock(LASERSCOPE, 100);
	SetMinDrop(LASERSCOPE, 0);
	EXPECT_TRUE(DealerStockBlockedByProgress(ARMS_DEALER_BOBBYR, LASERSCOPE));
	EXPECT_FALSE(EnemyDropBlockedByProgress(LASERSCOPE));

	SetShopStock(LASERSCOPE, savedScope);
	SetShopStock(FIRSTAIDKIT, savedKit);
	ClearGameProgress();
}


// docs/item-unlock-progress-plan.md, section 6: items unlocked later sell faster
TEST_F(DropProgressTest, itemsUnlockedLaterSellFaster)
{
	int const saved = GCM->getItem(LASERSCOPE)->getShopStockUnlockAtProgress();
	// the stock itself not limited, so that every value can be tried
	const_cast<GamePolicy*>(GCM->getGamePolicy())->shop_stock_unlock_by_progress = false;
	auto const sell = [](int const unlock, BOOLEAN const used)
	{
		SetShopStock(LASERSCOPE, unlock);
		return ChanceOfItemTransaction(ARMS_DEALER_KEITH, LASERSCOPE, DEALER_SELLING, used);
	};
	EXPECT_EQ(sell(0, FALSE), 25);   // 50 / 2
	EXPECT_EQ(sell(40, FALSE), 35);  // (50 + 20) / 2
	EXPECT_EQ(sell(45, FALSE), 36);  // (50 + 22) / 2
	EXPECT_EQ(sell(100, FALSE), 50); // (50 + 50) / 2
	EXPECT_EQ(sell(100, TRUE), 25);  // used: half

	// the chance that the dealer gets the item doesn't depend on it
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, LASERSCOPE, DEALER_BUYING, FALSE), 50);

	SetShopStock(LASERSCOPE, saved);
	const_cast<GamePolicy*>(GCM->getGamePolicy())->shop_stock_unlock_by_progress = true;
}


// docs/item-unlock-progress-plan.md, section 7: "blocked" keeps an item out of the shops
TEST_F(DropProgressTest, shopStockBlocked)
{
	SetGameProgress(0);
	ItemModel* const scope = const_cast<ItemModel*>(GCM->getItem(LASERSCOPE));
	int const saved = scope->getShopStockUnlockAtProgress();
	auto const buy = [](ArmsDealerID const d, UINT16 const item)
	{
		return ChanceOfItemTransaction(d, item, DEALER_BUYING, FALSE);
	};
	ArmsDealerID const dealers[] = { ARMS_DEALER_BOBBYR, ARMS_DEALER_TONY, ARMS_DEALER_DEVIN, ARMS_DEALER_KEITH };
	bool& limits = const_cast<GamePolicy*>(GCM->getGamePolicy())->shop_stock_unlock_by_progress;

	SetShopStock(LASERSCOPE, 0);
	for (ArmsDealerID const d : dealers) EXPECT_GT(buy(d, LASERSCOPE), 0) << int(d);
	scope->setShopStockBlocked(true);
	for (bool const on : { true, false })
	{
		limits = on;
		for (ArmsDealerID const d : dealers)
		{
			EXPECT_EQ(buy(d, LASERSCOPE), 0) << int(d);
			// one sold to him by the player goes as soon as possible
			EXPECT_EQ(ChanceOfItemTransaction(d, LASERSCOPE, DEALER_SELLING, FALSE), 100) << int(d);
		}
	}
	limits = true;
	scope->setShopStockBlocked(false);
	SetShopStock(LASERSCOPE, saved);

	ClearGameProgress();
}


// docs/item-unlock-progress-plan.md, sections 8 and 9: every item allowed is as likely as any other
TEST_F(DropProgressTest, shopStockEquallyLikely)
{
	UINT8 const savedHighest = gStrategicStatus.ubHighestProgress;
	int const savedScope = GCM->getItem(LASERSCOPE)->getShopStockUnlockAtProgress();
	int const savedGlock = GCM->getItem(GLOCK_17)->getShopStockUnlockAtProgress();
	SetGameProgress(30);
	SetShopStock(LASERSCOPE, 10);
	SetShopStock(GLOCK_17, 10);
	for (UINT8 const highest : { 0, 50, 100 }) // the progress of the original game
	{
		gStrategicStatus.ubHighestProgress = highest;
		for (UINT16 const item : { LASERSCOPE, GLOCK_17 })
		{
			EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, item, DEALER_BUYING, FALSE), 75);
			EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_TONY, item, DEALER_BUYING, FALSE), 50);
			EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_DEVIN, item, DEALER_BUYING, FALSE), 50);
			EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, item, DEALER_SELLING, FALSE), 40); // (75 + 5) / 2
		}
	}

	// the limits off: the same chance, whatever the progress
	bool& limits = const_cast<GamePolicy*>(GCM->getGamePolicy())->shop_stock_unlock_by_progress;
	limits = false;
	gStrategicStatus.ubHighestProgress = 90;
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, GLOCK_17, DEALER_BUYING, FALSE), 75);
	limits = true;

	SetShopStock(LASERSCOPE, savedScope);
	SetShopStock(GLOCK_17, savedGlock);
	ClearGameProgress();
	gStrategicStatus.ubHighestProgress = savedHighest;
}


// docs/shop-chances-plan.md: game.json shop_chances
TEST_F(DropProgressTest, shopChances)
{
	GamePolicy& policy = *const_cast<GamePolicy*>(GCM->getGamePolicy());
	auto const savedDelivery = policy.shop_delivery_chance;
	auto const savedSale = policy.shop_sale_base_chance;
	int const savedScope = GCM->getItem(LASERSCOPE)->getShopStockUnlockAtProgress();
	int const savedKit = GCM->getItem(FIRSTAIDKIT)->getShopStockUnlockAtProgress();
	policy.shop_stock_unlock_by_progress = false;
	SetShopStock(LASERSCOPE, 40);
	SetShopStock(FIRSTAIDKIT, 0);

	policy.shop_delivery_chance.bobby_ray = 100;
	policy.shop_delivery_chance.dealers[ARMS_DEALER_TONY] = 80;
	policy.shop_delivery_chance.staple = 90;
	policy.shop_sale_base_chance.bobby_ray = 0;
	policy.shop_sale_base_chance.dealers[ARMS_DEALER_TONY] = 100;
	policy.shop_sale_base_chance.staple = 60;
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, LASERSCOPE, DEALER_BUYING, FALSE), 100);
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_TONY, LASERSCOPE, DEALER_BUYING, FALSE), 80);
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, LASERSCOPE, DEALER_BUYING, FALSE), 50);
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, FIRSTAIDKIT, DEALER_BUYING, FALSE), 90);
	// the formula holds for 0 and 100 too
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_BOBBYR, LASERSCOPE, DEALER_SELLING, FALSE), 10); // (0 + 20) / 2
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_TONY, LASERSCOPE, DEALER_SELLING, FALSE), 60);   // (100 + 20) / 2
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, LASERSCOPE, DEALER_SELLING, FALSE), 35);  // (50 + 20) / 2
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, FIRSTAIDKIT, DEALER_SELLING, FALSE), 30); // 60 / 2

	policy.shop_delivery_chance = savedDelivery;
	policy.shop_sale_base_chance = savedSale;
	policy.shop_stock_unlock_by_progress = true;
	SetShopStock(LASERSCOPE, savedScope);
	SetShopStock(FIRSTAIDKIT, savedKit);
}


TEST(ShopChances, readFromGameJson)
{
	auto const read = [](std::string const& chances)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" + chances + "}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str()));
	};
	auto const p = read(", \"shop_chances\": { \"delivery_chance\": { \"bobby_ray\": 60, \"default\": 30, \"franz\": 10 } }");
	EXPECT_EQ(p.shop_delivery_chance.of(ARMS_DEALER_BOBBYR), 60);
	EXPECT_EQ(p.shop_delivery_chance.of(ARMS_DEALER_FRANZ), 10);
	EXPECT_EQ(p.shop_delivery_chance.of(ARMS_DEALER_TONY), 30);
	EXPECT_EQ(p.shop_delivery_chance.of(ARMS_DEALER_MANNY), 30);
	EXPECT_EQ(p.shop_delivery_chance.staple, 100);
	// left out: the original values
	auto const q = read("");
	EXPECT_EQ(q.shop_sale_base_chance.of(ARMS_DEALER_BOBBYR), 75);
	EXPECT_EQ(q.shop_sale_base_chance.of(ARMS_DEALER_DEVIN), 50);
	EXPECT_EQ(q.shop_sale_base_chance.staple, 75);
	EXPECT_ANY_THROW(read(", \"shop_chances\": { \"delivery_chance\": { \"tonny\": 60 } }"));
	EXPECT_ANY_THROW(read(", \"shop_chances\": { \"sale_base_chance\": { \"tony\": 101 } }"));
}


// docs/shop-chances-plan.md: game.json shop_orders
TEST_F(DropProgressTest, shopOrders)
{
	GamePolicy& policy = *const_cast<GamePolicy*>(GCM->getGamePolicy());
	auto const savedAmounts = policy.shop_order_amount_percent;

	// the defaults are the rules of the original game
	for (UINT32 wanted = 1; wanted <= 60; ++wanted)
	{
		for (UINT32 have = 0; have <= wanted; ++have)
		{
			EXPECT_EQ(ShopOrdersAtStock(wanted, have), have <= wanted / 2) << wanted << " " << have;
		}
		EXPECT_EQ(ShopOrderAmount(wanted, 50), wanted - wanted / 2);
		EXPECT_EQ(ShopOrderAmount(wanted, 100), wanted);
		EXPECT_EQ(ShopOrderAmount(wanted, 150), wanted + wanted / 2);
	}

	policy.shop_order_at_stock_percent = 80;
	EXPECT_TRUE(ShopOrdersAtStock(10, 8));
	EXPECT_FALSE(ShopOrdersAtStock(10, 9));
	policy.shop_order_at_stock_percent = 50;

	policy.shop_order_amount_percent = { 100 };
	EXPECT_EQ(HowManyItemsToReorder(10, 3), 7);
	policy.shop_order_amount_percent = { 300 };
	EXPECT_EQ(HowManyItemsToReorder(200, 50), 205); // 50 + 205 = 255

	policy.shop_order_amount_percent = savedAmounts;

	policy.shop_delivery_hours_min = policy.shop_delivery_hours_max = 5;
	EXPECT_EQ(ShopDeliveryMinutes(), 300u);
	policy.shop_delivery_hours_min = 24;
	policy.shop_delivery_hours_max = 48;
}


TEST(ShopOrders, readFromGameJson)
{
	auto const read = [](std::string const& orders)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}, \"shop_orders\": {" + orders + "}}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str()));
	};
	auto const p = read("\"order_at_stock_percent\": 80, \"delivery_hours\": [12, 30], \"amount_percent\": [100, 100, 120]");
	EXPECT_EQ(p.shop_order_at_stock_percent, 80);
	EXPECT_EQ(p.shop_delivery_hours_min, 12);
	EXPECT_EQ(p.shop_delivery_hours_max, 30);
	EXPECT_EQ(p.shop_order_amount_percent, (std::vector<uint16_t>{ 100, 100, 120 }));
	auto const q = read("");
	EXPECT_EQ(q.shop_order_at_stock_percent, 50);
	EXPECT_EQ(q.shop_delivery_hours_min, 24);
	EXPECT_EQ(q.shop_delivery_hours_max, 48);
	EXPECT_EQ(q.shop_order_amount_percent, (std::vector<uint16_t>{ 50, 100, 150 }));
	EXPECT_ANY_THROW(read("\"order_at_stock_percent\": 101"));
	EXPECT_ANY_THROW(read("\"delivery_hours\": [48, 24]"));
	EXPECT_ANY_THROW(read("\"delivery_hours\": [24]"));
	EXPECT_ANY_THROW(read("\"amount_percent\": []"));
	EXPECT_ANY_THROW(read("\"amount_percent\": [0]"));
	EXPECT_ANY_THROW(read("\"amounts\": [100]"));
}


// docs/game-progress-plan.md: each full 10% step is announced once
TEST_F(DropProgressTest, gameProgressMilestonesOnce)
{
	using Steps = std::vector<UINT8>;
	SetGameProgress(8);
	EXPECT_EQ(GameProgressNewMilestones(), Steps{});

	SetGameProgress(10); // clears the announced step too
	EXPECT_EQ(GameProgressNewMilestones(), Steps{ 10 });
	EXPECT_EQ(GameProgressNewMilestones(), Steps{});

	// a jump over several steps: all of them, in order
	SetGameProgress(32);
	EXPECT_EQ(GameProgressNewMilestones(), (Steps{ 10, 20, 30 }));

	// more progress below the next step: nothing; the next step: once
	gubQuest[QUEST_DELIVER_LETTER] = QUESTDONE; // 34
	EXPECT_EQ(GameProgressNewMilestones(), Steps{});
	gubQuest[QUEST_FOOD_ROUTE]       = QUESTDONE;
	gubQuest[QUEST_KILL_TERRORISTS]  = QUESTDONE;
	gubQuest[QUEST_KINGPIN_IDOL]     = QUESTDONE; // 40
	EXPECT_EQ(GameProgressPercentage(), 40);
	EXPECT_EQ(GameProgressNewMilestones(), Steps{ 40 });
	EXPECT_EQ(gStrategicStatus.ubGameProgressAnnounced, 40);

	// everything: up to 100, never above
	for (UINT8 q = 0; q < MAX_QUESTS; ++q)
	{
		if (IsGameProgressQuest(q)) gubQuest[q] = QUESTDONE;
	}
	for (auto const& town : GCM->getTowns())
		for (UINT8 const id : town.second->sectorIDs) SectorInfo[id].uiFlags |= SF_PROGRESS_VISITED;
	EXPECT_EQ(GameProgressNewMilestones(), (Steps{ 50, 60, 70, 80, 90, 100 }));
	EXPECT_EQ(GameProgressNewMilestones(), Steps{});

	ClearGameProgress();
}


// docs/game-progress-plan.md: no guaranteed deliveries; Jake's gas cans are normal
// stock, only after the Shank quest
TEST_F(DropProgressTest, jakeGasCansAfterTheShankQuest)
{
	UINT8 const savedFact = gubFact[FACT_ESTONI_REFUELLING_POSSIBLE];
	EXPECT_FALSE(GCM->getGamePolicy()->dealer_guaranteed_deliveries);
	SetGameProgress(0);

	gubFact[FACT_ESTONI_REFUELLING_POSSIBLE] = FALSE;
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_JAKE, GAS_CAN, DEALER_BUYING, FALSE), 0);
	gubFact[FACT_ESTONI_REFUELLING_POSSIBLE] = TRUE;
	EXPECT_GT(ChanceOfItemTransaction(ARMS_DEALER_JAKE, GAS_CAN, DEALER_BUYING, FALSE), 0);
	// only the fuel dealer
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_KEITH, GAS_CAN, DEALER_BUYING, FALSE), 0);
	// with its own enemyDropUnlockAtProgress
	SetShopStock(GAS_CAN, 10);
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_JAKE, GAS_CAN, DEALER_BUYING, FALSE), 0);
	SetShopStock(GAS_CAN, 0);

	// guaranteed deliveries back on: the original rule (no normal stock)
	const_cast<GamePolicy*>(GCM->getGamePolicy())->dealer_guaranteed_deliveries = true;
	EXPECT_EQ(ChanceOfItemTransaction(ARMS_DEALER_JAKE, GAS_CAN, DEALER_BUYING, FALSE), 0);
	const_cast<GamePolicy*>(GCM->getGamePolicy())->dealer_guaranteed_deliveries = false;

	gubFact[FACT_ESTONI_REFUELLING_POSSIBLE] = savedFact;
	ClearGameProgress();
}


// Sort categories: assault rifles, rifles and sniper rifles apart (by the gun
// type), rocket rifles, LAW and the tank cannon with the launchers
TEST_F(GunStackTest, rifleSortCategories)
{
	UINT16 const sks = 17, m24 = 19, aug = 20;
	auto before = [](UINT16 a, UINT16 b) { return CompareItemsForSorting(a, b, 100, 100) < 0; };

	UINT16 const mp5k = 9, m870 = 31;

	// the whole order: melee, knives, guns by type, launchers, attachments,
	// ammo, armour, face, grenades, bombs, medkits, kits, misc, keys, money,
	// thrown
	UINT16 const order[] = { BRASS_KNUCKLES, COMBAT_KNIFE, THROWING_KNIFE,
		GLOCK_17, GLOCK_18, mp5k, m870, aug, sks, m24, MINIMI, GLAUNCHER,
		SILENCER, CLIP9_15, KEVLAR_VEST, GASMASK, STUN_GRENADE, TNT,
		FIRSTAIDKIT, TOOLKIT, REMOTETRIGGER, KEY_1, MONEY, ROCK };
	for (size_t i = 0; i + 1 < std::size(order); ++i)
	{
		EXPECT_TRUE(before(order[i], order[i + 1])) << order[i] << " before " << order[i + 1];
	}

	// detonators and the bomb trigger: with the bombs (after grenades, before
	// medkits); the statue remote control stays a misc item
	for (UINT16 const d : { DETONATOR, REMDETONATOR, REMOTEBOMBTRIGGER })
	{
		EXPECT_TRUE(before(STUN_GRENADE, d)) << d;
		EXPECT_TRUE(before(d, FIRSTAIDKIT)) << d;
	}
	EXPECT_TRUE(before(TOOLKIT, REMOTETRIGGER));
	EXPECT_TRUE(before(REMOTETRIGGER, KEY_1));

	EXPECT_TRUE(before(GLOCK_17, aug));
	EXPECT_TRUE(before(aug, sks));          // assault rifles first
	EXPECT_TRUE(before(sks, m24));          // then rifles, then sniper rifles
	EXPECT_TRUE(before(m24, MINIMI));       // then machine guns
	EXPECT_TRUE(before(MINIMI, ROCKET_RIFLE));
	EXPECT_TRUE(before(MINIMI, AUTO_ROCKET_RIFLE));
	EXPECT_TRUE(before(MINIMI, TANK_CANNON));
	EXPECT_TRUE(before(ROCKET_RIFLE, CLIP9_15));    // launchers before ammo
	EXPECT_TRUE(before(GLAUNCHER, CLIP9_15));

	// heavy weapons: "Heavy Weapon" in the description box
	EXPECT_TRUE(IsHeavyWeapon(GLAUNCHER));
	EXPECT_TRUE(IsHeavyWeapon(ROCKET_RIFLE));
	EXPECT_TRUE(IsHeavyWeapon(AUTO_ROCKET_RIFLE));
	EXPECT_TRUE(IsHeavyWeapon(TANK_CANNON));
	EXPECT_FALSE(IsHeavyWeapon(aug));
	EXPECT_FALSE(IsHeavyWeapon(MINIMI));
	EXPECT_FALSE(IsHeavyWeapon(CLIP9_15));

	// guns of one category: ordered by the in-category keys, weakest first
	// (checked in DropProgressTest.sortInsideCategory)

	// rocket rifles are still sold used, like the other rifles
	EXPECT_EQ(CanDealerItemBeSoldUsed(ROCKET_RIFLE), CanDealerItemBeSoldUsed(aug));
}

// Inside a category, weakest first: enemyDropUnlockAtProgress, price, deadliness
// (weapons), item index; ammo grouped by calibre and magazine size first;
// the same item in better condition first
TEST_F(DropProgressTest, sortInsideCategory)
{
	auto cmp = [](UINT16 a, UINT16 b) { return CompareItemsForSorting(a, b, 100, 100); };
	UINT16 const beretta = 3;
	UINT8 const savedGlock  = GCM->getItem(GLOCK_17)->getShopStockUnlockAtProgress();
	UINT8 const savedEagle  = GCM->getItem(DESERTEAGLE)->getShopStockUnlockAtProgress();
	UINT8 const savedBer    = GCM->getItem(beretta)->getShopStockUnlockAtProgress();

	// 1. enemyDropUnlockAtProgress
	SetShopStock(GLOCK_17, 50);
	SetShopStock(DESERTEAGLE, 10);
	EXPECT_GT(cmp(GLOCK_17, DESERTEAGLE), 0);
	EXPECT_LT(cmp(DESERTEAGLE, GLOCK_17), 0);

	// 2. the same enemyDropUnlockAtProgress: price
	SetShopStock(GLOCK_17, 10);
	UINT16 const pGlock = GCM->getItem(GLOCK_17)->getPrice();
	UINT16 const pEagle = GCM->getItem(DESERTEAGLE)->getPrice();
	ASSERT_NE(pGlock, pEagle);
	EXPECT_EQ(cmp(GLOCK_17, DESERTEAGLE) < 0, pGlock < pEagle);

	// 3./4. deadliness, then index: never equal for two different items
	SetShopStock(beretta, 10);
	EXPECT_NE(cmp(GLOCK_17, beretta), 0);
	EXPECT_EQ(cmp(GLOCK_17, beretta), -cmp(beretta, GLOCK_17));

	// the same item: better condition first
	EXPECT_LT(CompareItemsForSorting(GLOCK_17, GLOCK_17, 95, 60), 0);

	// ammo: lower calibre index first, whatever the progress
	auto const* const c9  = GCM->getItem(CLIP9_15)->asAmmo();
	auto const* const c45 = GCM->getItem(CLIP45_7)->asAmmo();
	UINT8 const savedClip = c9->getShopStockUnlockAtProgress();
	SetShopStock(CLIP9_15, 90);
	EXPECT_EQ(cmp(CLIP9_15, CLIP45_7) < 0, c9->calibre->index < c45->calibre->index);
	SetShopStock(CLIP9_15, savedClip);

	SetShopStock(GLOCK_17, savedGlock);
	SetShopStock(DESERTEAGLE, savedEagle);
	SetShopStock(beretta, savedBer);
}

// docs/enemy-ammo-chances-plan.md, stage 1: the chance table and the magazine choice
namespace {

std::map<UINT16, int> RollEnemyMagazines(UINT16 const gun, UINT8 const progress, int const n)
{
	std::map<UINT16, int> count;
	for (int i = 0; i < n; ++i) ++count[EnemyMagazineForGun(gun, progress)];
	return count;
}

}

TEST_F(GunStackTest, enemyAmmoTableDefaults)
{
	uint8_t const row3[4] = { 10, 40, 50, 0 };
	for (int c = 0; c < 4; ++c) EXPECT_EQ(gamepolicy(enemy_ammo_type_chances)[3][c], row3[c]);
	for (int r = 0; r < 10; ++r)
	{
		int sum = 0;
		for (int c = 0; c < 4; ++c) sum += gamepolicy(enemy_ammo_type_chances)[r][c];
		EXPECT_EQ(sum, 100) << r;
	}
	EXPECT_EQ(gamepolicy(enemy_ammo_buckshot_chance), 50);
	EXPECT_EQ(gamepolicy(enemy_ammo_he_chance), 70);
}

TEST_F(GunStackTest, enemyAmmoTableChecks)
{
	// the sections the policy needs, plus the enemy_ammo section under test
	auto load = [](std::string const& enemyAmmo)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" +
			(enemyAmmo.empty() ? std::string() : ", \"enemy_ammo\": " + enemyAmmo) + "}";
		DefaultGamePolicy p(JsonValue::deserialize(json.c_str()));
	};
	EXPECT_NO_THROW(load(""));
	EXPECT_THROW(load("{\"type_chances\": [[100,0,0,0]]}"), DataError);
	EXPECT_THROW(load("{\"type_chances\": [[90,0,0,0],[100,0,0,0],[100,0,0,0],[100,0,0,0],[100,0,0,0],"
		"[100,0,0,0],[100,0,0,0],[100,0,0,0],[100,0,0,0],[100,0,0,0]]}"), DataError);
	EXPECT_THROW(load("{\"he_chance\": 101}"), DataError);
}

TEST_F(GunStackTest, weaponReloadTable)
{
	// docs/weapon-reload-ap-plan.md: defaults, a table of game.json replaces them, 0-255
	auto load = [](std::string const& reload)
	{
		std::string const json = "{\"ai\": {}, \"imp\": {}, \"progress\": {}, \"campaign\": {}" +
			(reload.empty() ? std::string() : ", \"weapon_reload_ap\": " + reload) + "}";
		return DefaultGamePolicy(JsonValue::deserialize(json.c_str())).weapon_reload_ap;
	};
	auto const defaults = load("");
	EXPECT_EQ(defaults.size(), 9u);
	EXPECT_EQ(defaults.at("PISTOL"), 2);
	EXPECT_EQ(defaults.at("SN_RIFLE"), 12);
	EXPECT_EQ(defaults.at("HEAVY_WEAPON"), 15);
	auto const own = load("{\"PISTOL\": 4}");
	EXPECT_EQ(own.size(), 1u);
	EXPECT_EQ(own.at("PISTOL"), 4);
	EXPECT_THROW(load("{\"PISTOL\": 300}"), DataError);
}

TEST_F(GunStackTest, enemyAmmoByProgress)
{
	int const n = 2000;
	UINT16 const CLIP9_15_AP = 73, CLIP9_15_HP = 75;
	UINT16 const CLIPROCKET_AP = 111, CLIPROCKET_HE = 112, CLIPROCKET_HEAT = 113;

	UINT16 const CLIP9_15_SUPER_AP = GCM->getItemByName("CLIP9_15_SUPER_AP")->getItemIndex();

	// 9 mm: REGULAR / HP early, AP and SUPER_AP late
	auto early = RollEnemyMagazines(GLOCK_17, 0, n);
	EXPECT_EQ(early.count(CLIP9_15_AP), 0u);
	EXPECT_NEAR(early[CLIP9_15] / double(n), 0.8, 0.05);
	EXPECT_NEAR(early[CLIP9_15_HP] / double(n), 0.2, 0.05);
	auto late = RollEnemyMagazines(GLOCK_17, 95, n);
	EXPECT_NEAR(late[CLIP9_15_AP] / double(n), 0.3, 0.05);
	EXPECT_NEAR(late[CLIP9_15_SUPER_AP] / double(n), 0.7, 0.05);
	auto last = RollEnemyMagazines(GLOCK_17, 100, n); // 100 is the last row
	EXPECT_EQ(last[CLIP9_15_AP] + last[CLIP9_15_SUPER_AP], n);

	// .38 has its own SUPER_AP speed loader (row 8: 0 / 0 / 50 / 50)
	UINT16 const CLIP38_6_SUPER_AP = GCM->getItemByName("CLIP38_6_SUPER_AP")->getItemIndex();
	auto revolver = RollEnemyMagazines(SW38, 85, n);
	EXPECT_NEAR(revolver[CLIP38_6_SUPER_AP] / double(n), 0.5, 0.05);

	// row 3 (30-39): 10 / 40 / 50
	auto mid = RollEnemyMagazines(GLOCK_17, 35, n);
	EXPECT_NEAR(mid[CLIP9_15] / double(n), 0.1, 0.04);
	EXPECT_NEAR(mid[CLIP9_15_HP] / double(n), 0.4, 0.05);
	EXPECT_NEAR(mid[CLIP9_15_AP] / double(n), 0.5, 0.05);

	// 12 gauge: flechette / buckshot 50/50 at any progress (both count as buckshot)
	UINT16 const m870 = 31;
	auto shot = RollEnemyMagazines(m870, 90, n);
	EXPECT_NEAR(shot[CLIP12G_7_FLECHETTE] / double(n), 0.5, 0.05);
	EXPECT_NEAR(shot[CLIP12G_7_BUCKSHOT] / double(n), 0.5, 0.05);

	// rockets: HE 70, HEAT 30, never the AP rockets
	auto rockets = RollEnemyMagazines(ROCKET_RIFLE, 50, n);
	EXPECT_EQ(rockets.count(CLIPROCKET_AP), 0u);
	EXPECT_NEAR(rockets[CLIPROCKET_HE] / double(n), 0.7, 0.05);
	EXPECT_NEAR(rockets[CLIPROCKET_HEAT] / double(n), 0.3, 0.05);

	// a gun with one fitting magazine always gets it; no gun, no magazine
	EXPECT_EQ(EnemyMagazineForGun(CLIP9_15, 50), NOTHING);
	for (auto const* item : GCM->getItems())
	{
		if (!item->isGun()) continue;
		WeaponModel const* const w = item->asWeapon();
		std::vector<UINT16> fit;
		for (auto const* m : GCM->getMagazines()) if (w->matches(m)) fit.push_back(m->getItemIndex());
		if (fit.size() != 1) continue;
		EXPECT_EQ(EnemyMagazineForGun(w->getItemIndex(), 70), fit[0]) << w->getInternalName().c_str();
	}
}

#endif
