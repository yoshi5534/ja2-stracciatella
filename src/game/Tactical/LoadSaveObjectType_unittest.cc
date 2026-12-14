#include "gtest/gtest.h"

#include "DefaultContentManager.h"
#include "DefaultContentManagerUT.h"
#include "GameInstance.h"
#include "Item_Types.h"
#include "ItemModel.h"
#include "AmmoTypeModel.h"
#include "MagazineModel.h"
#include "Items.h"
#include "LoadSaveObjectType.h"
#include "Weapons.h"

#include <memory>
#include <utility>


namespace
{

class LoadSaveObjectTypeTest : public testing::Test
{
protected:
	void SetUp() override
	{
		cm_.reset(DefaultContentManagerUT::createDefaultCMForTesting());
		ASSERT_TRUE(cm_->loadGameData());
		old_ = std::exchange(GCM, cm_.get());
	}

	void TearDown() override
	{
		GCM = old_;
	}

	/** A loaded gun written to the save format, with its ammo replaced by the given item */
	static OBJECTTYPE LoadGunWithAmmo(UINT16 const ammo, UINT16 const item = GLOCK_17)
	{
		OBJECTTYPE gun{};
		gun.usItem            = item;
		gun.ubNumberOfObjects = 1;
		gun.bGunStatus        = 100;
		gun.usGunAmmoItem     = CLIP9_15;
		gun.ubGunShotsLeft    = 15;
		gun.ubGunAmmoType     = AMMO_MONSTER;
		gun.bGunAmmoStatus    = 37;
		uint8_t data[36]{};
		{
			DataWriter d{data};
			InjectObject(d, &gun);
		}
		// As on a map that was made for other items
		data[8] = ammo & 0xFF;
		data[9] = ammo >> 8;

		OBJECTTYPE loaded{};
		DataReader d{data};
		ExtractObject(d, &loaded);
		return loaded;
	}

private:
	std::unique_ptr<DefaultContentManager> cm_;
	ContentManager* old_ = nullptr;
};

}


/** The first item number that is not defined */
static UINT16 Undefined()
{
	UINT16 undefined = 1;
	while (GCM->getItem(undefined, ItemSystem::nothrow)) ++undefined;
	return undefined;
}


TEST_F(LoadSaveObjectTypeTest, undefinedAmmoInAGunIsIgnored)
{
	OBJECTTYPE const loaded = LoadGunWithAmmo(Undefined());
	EXPECT_EQ(loaded.usItem, GLOCK_17);
	// Empty, but with a magazine to reload, like any empty gun
	EXPECT_EQ(loaded.ubGunShotsLeft, 0);
	EXPECT_EQ(loaded.usGunAmmoItem, DefaultMagazine(GLOCK_17));
	// The foreign ammo type and status are gone, as for a new empty gun
	EXPECT_EQ(loaded.ubGunAmmoType, GCM->getItem(DefaultMagazine(GLOCK_17))->asAmmo()->ammoType->index);
	EXPECT_EQ(loaded.bGunAmmoStatus, 100);
	ASSERT_NE(GCM->getItem(loaded.usGunAmmoItem, ItemSystem::nothrow), nullptr);
	EXPECT_TRUE(GCM->getItem(loaded.usGunAmmoItem)->isAmmo());
}


TEST_F(LoadSaveObjectTypeTest, definedAmmoInAGunStays)
{
	OBJECTTYPE const loaded = LoadGunWithAmmo(CLIP9_30);
	EXPECT_EQ(loaded.usItem, GLOCK_17);
	EXPECT_EQ(loaded.usGunAmmoItem, CLIP9_30);
	EXPECT_EQ(loaded.ubGunShotsLeft, 15);
}


TEST_F(LoadSaveObjectTypeTest, gunWithoutMagazineAndUndefinedAmmoIsIgnored)
{
	OBJECTTYPE const loaded = LoadGunWithAmmo(Undefined(), CREATURE_QUEEN_SPIT);
	EXPECT_EQ(loaded.usItem, NONE);
	EXPECT_EQ(loaded.usGunAmmoItem, NONE);
	EXPECT_EQ(loaded.ubNumberOfObjects, 0);
}
