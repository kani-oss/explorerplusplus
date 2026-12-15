// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ConfigRegistryStorage.h"
#include "Config.h"
#include "ConfigStorageTestHelper.h"
#include "RegistryStorageTestHelper.h"
#include "../Explorer++/Storage.h"
#include "../Helper/RegistrySettings.h"
#include <gtest/gtest.h>

class ConfigRegistryStorageTest : public RegistryStorageTest
{
};

TEST_F(ConfigRegistryStorageTest, SaveLoad)
{
	auto referenceConfig = ConfigStorageTestHelper::BuildReference();
	ConfigRegistryStorage::Save(m_applicationTestKey.get(), referenceConfig);

	Config loadedConfig;
	ConfigRegistryStorage::Load(m_applicationTestKey.get(), loadedConfig);

	EXPECT_EQ(loadedConfig, referenceConfig);
}

TEST_F(ConfigRegistryStorageTest, OpenZipFilesSettingMigration)
{
	ImportRegistryResource(L"config-migration.reg");

	Config loadedConfig;
	ConfigRegistryStorage::Load(m_applicationTestKey.get(), loadedConfig);

	EXPECT_TRUE(loadedConfig.openContainerFiles);
	EXPECT_EQ(loadedConfig.tabHeightAdditionDip.get(), TabAppearanceDefaults::SIZE_ADDITION_DIP);
	EXPECT_EQ(loadedConfig.tabSidePaddingAdditionDip.get(),
		TabAppearanceDefaults::SIZE_ADDITION_DIP);
	EXPECT_FALSE(loadedConfig.useCustomTabColors.get());
}

TEST_F(ConfigRegistryStorageTest, InvalidTabAppearanceSettingsAreHandledSafely)
{
	wil::unique_hkey settingsKey;
	HRESULT hr = wil::reg::create_unique_key_nothrow(m_applicationTestKey.get(),
		Storage::REGISTRY_SETTINGS_KEY_NAME, settingsKey, wil::reg::key_access::readwrite);
	ASSERT_HRESULT_SUCCEEDED(hr);
	ASSERT_TRUE(settingsKey);

	RegistrySettings::SaveDword(settingsKey.get(), L"TabHeightAdditionDip", 0xFFFFFFFF);
	RegistrySettings::SaveDword(settingsKey.get(), L"TabSidePaddingAdditionDip", 100);
	RegistrySettings::SaveDword(settingsKey.get(), L"UseCustomTabColors", 2);
	RegistrySettings::SaveDword(settingsKey.get(), L"ActiveTabBackgroundColor", 0x1000000);

	Config loadedConfig;
	ConfigRegistryStorage::Load(m_applicationTestKey.get(), loadedConfig);

	EXPECT_EQ(loadedConfig.tabHeightAdditionDip.get(),
		TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP);
	EXPECT_EQ(loadedConfig.tabSidePaddingAdditionDip.get(),
		TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP);
	EXPECT_FALSE(loadedConfig.useCustomTabColors.get());
	EXPECT_EQ(loadedConfig.activeTabBackgroundColor.get(),
		TabAppearanceDefaults::ACTIVE_TAB_BACKGROUND_COLOR);
}
