// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "TabsOptionsPage.h"
#include "Config.h"
#include "MainResource.h"
#include <gtest/gtest.h>

namespace
{
wil::unique_hwnd CreateTestDialog()
{
	return wil::unique_hwnd(CreateWindowEx(0, L"STATIC", L"", WS_POPUP, 0, 0, 200, 100, nullptr,
		nullptr, GetModuleHandle(nullptr), nullptr));
}

wil::unique_hwnd AddControl(HWND dialog, int controlId)
{
	return wil::unique_hwnd(CreateWindowEx(0, L"STATIC", L"", WS_CHILD, 0, 0, 10, 10, dialog,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(controlId)), GetModuleHandle(nullptr),
		nullptr));
}

wil::unique_hwnd AddCheckBox(HWND dialog, int controlId)
{
	return wil::unique_hwnd(CreateWindowEx(0, L"BUTTON", L"", WS_CHILD | BS_AUTOCHECKBOX, 0, 0, 10,
		10, dialog, reinterpret_cast<HMENU>(static_cast<INT_PTR>(controlId)),
		GetModuleHandle(nullptr), nullptr));
}
}

TEST(TabsOptionsPageTest, SizeControlsMustBeComplete)
{
	auto dialog = CreateTestDialog();
	ASSERT_TRUE(dialog);

	EXPECT_FALSE(TabsOptionsPageHelpers::HasCompleteSizeControls(dialog.get()));
	auto height = AddControl(dialog.get(), IDC_TABS_APPEARANCE_HEIGHT);
	auto heightSpin = AddControl(dialog.get(), IDC_TABS_APPEARANCE_HEIGHT_SPIN);
	auto sidePadding = AddControl(dialog.get(), IDC_TABS_APPEARANCE_SIDE_PADDING);
	auto sidePaddingSpin = AddControl(dialog.get(), IDC_TABS_APPEARANCE_SIDE_SPIN);
	ASSERT_TRUE(height && heightSpin && sidePadding && sidePaddingSpin);
	EXPECT_TRUE(TabsOptionsPageHelpers::HasCompleteSizeControls(dialog.get()));

	heightSpin.reset();
	EXPECT_FALSE(TabsOptionsPageHelpers::HasCompleteSizeControls(dialog.get()));
}

TEST(TabsOptionsPageTest, MissingControlsPreserveSavedAppearanceSettings)
{
	auto dialog = CreateTestDialog();
	ASSERT_TRUE(dialog);

	Config config;
	config.tabHeightAdditionDip = 5;
	config.tabSidePaddingAdditionDip = 7;
	config.useCustomTabColors = true;
	config.activeTabBackgroundColor = RGB(1, 2, 3);
	config.activeTabTextColor = RGB(4, 5, 6);
	config.inactiveTabBackgroundColor = RGB(7, 8, 9);
	config.inactiveTabTextColor = RGB(10, 11, 12);

	TabsOptionsPageHelpers::SaveAppearanceSettings(dialog.get(), config, RGB(21, 22, 23),
		RGB(24, 25, 26), RGB(27, 28, 29), RGB(30, 31, 32));

	EXPECT_EQ(config.tabHeightAdditionDip.get(), 5);
	EXPECT_EQ(config.tabSidePaddingAdditionDip.get(), 7);
	EXPECT_TRUE(config.useCustomTabColors.get());
	EXPECT_EQ(config.activeTabBackgroundColor.get(), RGB(1, 2, 3));
	EXPECT_EQ(config.activeTabTextColor.get(), RGB(4, 5, 6));
	EXPECT_EQ(config.inactiveTabBackgroundColor.get(), RGB(7, 8, 9));
	EXPECT_EQ(config.inactiveTabTextColor.get(), RGB(10, 11, 12));
}

TEST(TabsOptionsPageTest, SizeAndColorSettingsAreSavedIndependently)
{
	auto dialog = CreateTestDialog();
	ASSERT_TRUE(dialog);
	Config config;
	config.tabHeightAdditionDip = 5;
	config.tabSidePaddingAdditionDip = 7;
	config.useCustomTabColors = false;
	config.activeTabBackgroundColor = RGB(1, 2, 3);

	auto height = AddControl(dialog.get(), IDC_TABS_APPEARANCE_HEIGHT);
	auto heightSpin = AddControl(dialog.get(), IDC_TABS_APPEARANCE_HEIGHT_SPIN);
	auto sidePadding = AddControl(dialog.get(), IDC_TABS_APPEARANCE_SIDE_PADDING);
	auto sidePaddingSpin = AddControl(dialog.get(), IDC_TABS_APPEARANCE_SIDE_SPIN);
	ASSERT_TRUE(height && heightSpin && sidePadding && sidePaddingSpin);
	SetDlgItemInt(dialog.get(), IDC_TABS_APPEARANCE_HEIGHT, 12, false);
	SetDlgItemInt(dialog.get(), IDC_TABS_APPEARANCE_SIDE_PADDING, 9, false);

	TabsOptionsPageHelpers::SaveAppearanceSettings(dialog.get(), config, RGB(21, 22, 23),
		RGB(24, 25, 26), RGB(27, 28, 29), RGB(30, 31, 32));

	EXPECT_EQ(config.tabHeightAdditionDip.get(), 12);
	EXPECT_EQ(config.tabSidePaddingAdditionDip.get(), 9);
	EXPECT_FALSE(config.useCustomTabColors.get());
	EXPECT_EQ(config.activeTabBackgroundColor.get(), RGB(1, 2, 3));

	auto customColors = AddCheckBox(dialog.get(), IDC_TABS_USE_CUSTOM_COLORS);
	auto activeBackground = AddControl(dialog.get(), IDC_TABS_ACTIVE_BACKGROUND);
	auto activeText = AddControl(dialog.get(), IDC_TABS_ACTIVE_TEXT);
	auto inactiveBackground = AddControl(dialog.get(), IDC_TABS_INACTIVE_BACKGROUND);
	auto inactiveText = AddControl(dialog.get(), IDC_TABS_INACTIVE_TEXT);
	ASSERT_TRUE(
		customColors && activeBackground && activeText && inactiveBackground && inactiveText);
	CheckDlgButton(dialog.get(), IDC_TABS_USE_CUSTOM_COLORS, BST_CHECKED);

	TabsOptionsPageHelpers::SaveAppearanceSettings(dialog.get(), config, RGB(21, 22, 23),
		RGB(24, 25, 26), RGB(27, 28, 29), RGB(30, 31, 32));

	EXPECT_EQ(config.tabHeightAdditionDip.get(), 12);
	EXPECT_EQ(config.tabSidePaddingAdditionDip.get(), 9);
	EXPECT_TRUE(config.useCustomTabColors.get());
	EXPECT_EQ(config.activeTabBackgroundColor.get(), RGB(21, 22, 23));
	EXPECT_EQ(config.activeTabTextColor.get(), RGB(24, 25, 26));
	EXPECT_EQ(config.inactiveTabBackgroundColor.get(), RGB(27, 28, 29));
	EXPECT_EQ(config.inactiveTabTextColor.get(), RGB(30, 31, 32));
}

TEST(TabsOptionsPageTest, ColorControlsMustBeComplete)
{
	auto dialog = CreateTestDialog();
	ASSERT_TRUE(dialog);

	EXPECT_FALSE(TabsOptionsPageHelpers::HasCompleteColorControls(dialog.get()));
	auto customColors = AddControl(dialog.get(), IDC_TABS_USE_CUSTOM_COLORS);
	auto activeBackground = AddControl(dialog.get(), IDC_TABS_ACTIVE_BACKGROUND);
	auto activeText = AddControl(dialog.get(), IDC_TABS_ACTIVE_TEXT);
	auto inactiveBackground = AddControl(dialog.get(), IDC_TABS_INACTIVE_BACKGROUND);
	auto inactiveText = AddControl(dialog.get(), IDC_TABS_INACTIVE_TEXT);
	ASSERT_TRUE(
		customColors && activeBackground && activeText && inactiveBackground && inactiveText);
	EXPECT_TRUE(TabsOptionsPageHelpers::HasCompleteColorControls(dialog.get()));

	inactiveText.reset();
	EXPECT_FALSE(TabsOptionsPageHelpers::HasCompleteColorControls(dialog.get()));
}
