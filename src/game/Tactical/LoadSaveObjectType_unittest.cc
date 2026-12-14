#include "gtest/gtest.h"

#include "DefaultContentManager.h"
#include "DefaultContentManagerUT.h"
#include "GameInstance.h"
#include "Item_Types.h"
#include "LoadSaveObjectType.h"
#include "ItemModel.h"

#include <memory>


TEST(LoadSaveObjectTypeTest, undefinedAmmoInAGunIsIgnored)
{
	std::unique_ptr<DefaultContentManager> cm{ DefaultContentManagerUT::createDefaultCMForTesting() };
	ASSERT_TRUE(cm->loadGameData());
	GCM = cm.get();

	UINT16 undefined = 1;
	while (GCM->getItem(undefined, ItemSystem::nothrow)) ++undefined;

	OBJECTTYPE gun{};
	gun.usItem            = GLOCK_17;
	gun.ubNumberOfObjects = 1;
	gun.bGunStatus        = 100;
	gun.usGunAmmoItem     = CLIP9_15;
	gun.ubGunShotsLeft    = 15;
	uint8_t data[36]{};
	{
		DataWriter d{data};
		InjectObject(d, &gun);
	}
	// As on a map that was made for other items
	data[8] = undefined & 0xFF;
	data[9] = undefined >> 8;

	OBJECTTYPE loaded{};
	DataReader d{data};
	ExtractObject(d, &loaded);
	EXPECT_EQ(loaded.usItem, GLOCK_17);
	EXPECT_EQ(loaded.usGunAmmoItem, NONE);
	EXPECT_EQ(loaded.ubGunShotsLeft, 0);

	GCM = nullptr;
}
