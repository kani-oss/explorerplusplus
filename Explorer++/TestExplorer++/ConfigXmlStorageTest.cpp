// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ConfigXmlStorage.h"
#include "Config.h"
#include "ConfigStorageTestHelper.h"
#include "ResourceTestHelper.h"
#include "XmlStorageTestHelper.h"
#include "../Helper/XMLSettings.h"
#include <gtest/gtest.h>

class ConfigXmlStorageTest : public XmlStorageTest
{
};

TEST_F(ConfigXmlStorageTest, SaveLoad)
{
	auto referenceConfig = ConfigStorageTestHelper::BuildReference();
	auto xmlDocumentData = CreateXmlDocument();
	ConfigXmlStorage::Save(xmlDocumentData.xmlDocument.get(), xmlDocumentData.rootNode.get(),
		referenceConfig);

	Config loadedConfig;
	ConfigXmlStorage::Load(xmlDocumentData.rootNode.get(), loadedConfig);

	EXPECT_EQ(loadedConfig, referenceConfig);
}

TEST_F(ConfigXmlStorageTest, OpenZipFilesSettingMigration)
{
	std::wstring xmlFilePath = GetResourcePath(L"config-migration.xml");
	auto xmlDocumentData = LoadXmlDocument(xmlFilePath);

	Config loadedConfig;
	ConfigXmlStorage::Load(xmlDocumentData.rootNode.get(), loadedConfig);

	EXPECT_TRUE(loadedConfig.openContainerFiles);
	EXPECT_EQ(loadedConfig.tabHeightAdditionDip.get(), TabAppearanceDefaults::SIZE_ADDITION_DIP);
	EXPECT_EQ(loadedConfig.tabSidePaddingAdditionDip.get(),
		TabAppearanceDefaults::SIZE_ADDITION_DIP);
	EXPECT_FALSE(loadedConfig.useCustomTabColors.get());
}

TEST_F(ConfigXmlStorageTest, InvalidTabAppearanceSettingsAreHandledSafely)
{
	Config config;
	auto xmlDocumentData = CreateXmlDocument();
	ConfigXmlStorage::Save(xmlDocumentData.xmlDocument.get(), xmlDocumentData.rootNode.get(),
		config);

	const auto setSetting = [&xmlDocumentData](const wchar_t *name, const wchar_t *value)
	{
		auto query =
			wil::make_bstr_nothrow(std::format(L"Settings/Setting[@name='{}']", name).c_str());
		wil::com_ptr_nothrow<IXMLDOMNode> settingNode;
		ASSERT_EQ(xmlDocumentData.rootNode->selectSingleNode(query.get(), &settingNode), S_OK);
		auto text = wil::make_bstr_nothrow(value);
		ASSERT_EQ(settingNode->put_text(text.get()), S_OK);
	};

	setSetting(L"TabHeightAdditionDip", L"1000");
	setSetting(L"TabSidePaddingAdditionDip", L"-5");
	setSetting(L"ActiveTabBackgroundColor", L"16777216");
	setSetting(L"InactiveTabTextColor", L"not-a-color");

	Config loadedConfig;
	ConfigXmlStorage::Load(xmlDocumentData.rootNode.get(), loadedConfig);

	EXPECT_EQ(loadedConfig.tabHeightAdditionDip.get(),
		TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP);
	EXPECT_EQ(loadedConfig.tabSidePaddingAdditionDip.get(),
		TabAppearanceDefaults::MINIMUM_SIZE_ADDITION_DIP);
	EXPECT_EQ(loadedConfig.activeTabBackgroundColor.get(),
		TabAppearanceDefaults::ACTIVE_TAB_BACKGROUND_COLOR);
	EXPECT_EQ(loadedConfig.inactiveTabTextColor.get(),
		TabAppearanceDefaults::INACTIVE_TAB_TEXT_COLOR);
}
