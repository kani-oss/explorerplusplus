// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ChangeNotifyMode.h"
#include "CustomFont.h"
#include "DisplayWindowDefaults.h"
#include "FontHelper.h"
#include "IconSet.h"
#include "LanguageHelper.h"
#include "ShellBrowser/FolderSettings.h"
#include "Theme.h"
#include "ValueWrapper.h"
#include "../Helper/SetDefaultFileManager.h"
#include "../Helper/ShellHelper.h"
#include <optional>

// These values are used when loading and saving data and shouldn't be changed.
enum class InfoTipType
{
	System = 0,
	Custom = 1
};

// These values are used when loading and saving data and shouldn't be changed.
enum class StartupMode
{
	PreviousTabs = 1,
	DefaultFolder = 2,
	CustomFolders = 3
};

namespace TabAppearanceDefaults
{

inline constexpr int SIZE_ADDITION_DIP = 0;
inline constexpr int MINIMUM_SIZE_ADDITION_DIP = 0;
inline constexpr int MAXIMUM_SIZE_ADDITION_DIP = 16;
inline constexpr bool USE_CUSTOM_COLORS = false;
inline constexpr COLORREF ACTIVE_TAB_BACKGROUND_COLOR = RGB(0, 120, 212);
inline constexpr COLORREF ACTIVE_TAB_TEXT_COLOR = RGB(255, 255, 255);
inline constexpr COLORREF INACTIVE_TAB_BACKGROUND_COLOR = RGB(229, 229, 229);
inline constexpr COLORREF INACTIVE_TAB_TEXT_COLOR = RGB(34, 34, 34);

}

// Holds application-wide configuration options. Options that are specific to a window or tab should
// instead be stored in their associated class.
struct Config
{
	LANGID language = LanguageHelper::DEFAULT_LANGUAGE;
	IconSet iconSet = IconSet::Color;
	ValueWrapper<Theme> theme = Theme::Light;
	std::wstring defaultTabDirectory = GetComputerFolderPath();
	const std::wstring defaultTabDirectoryStatic = GetComputerFolderPath();
	ChangeNotifyMode changeNotifyMode = ChangeNotifyMode::Shell;
	bool dualPane = false;
	ValueWrapper<bool> showStatusBar = true;
	ValueWrapper<bool> showDisplayWindow = true;
	bool alwaysOpenNewTab = false;
	bool openNewTabNextToCurrent = false;
	bool treeViewDelayEnabled = false;
	bool treeViewAutoExpandSelected = false;
	ValueWrapper<bool> showTaskbarThumbnails = false;
	ValueWrapper<bool> useFullRowSelect = false;
	bool showFilePreviews = true;
	bool allowMultipleInstances = true;
	bool doubleClickTabClose = true;
	ValueWrapper<bool> useLargeToolbarIcons = false;
	bool overwriteExistingFilesConfirmation = true;
	ValueWrapper<bool> checkBoxSelection = false;
	bool confirmCloseTabs = false;
	ValueWrapper<bool> synchronizeTreeview = true;
	ValueWrapper<bool> displayWindowVertical = false;
	bool goUpOnDoubleClick = true;

	// Indicates whether container files (e.g. .7z, .cab, .rar, .zip) will be opened in Explorer++,
	// or externally.
	bool openContainerFiles = false;

	DefaultFileManager::ReplaceExplorerMode replaceExplorerMode =
		DefaultFileManager::ReplaceExplorerMode::None;

	bool showInfoTips = true;
	InfoTipType infoTipType = InfoTipType::System;

	ValueWrapper<std::optional<CustomFont>> mainFont;

	// Startup
	StartupMode startupMode = StartupMode::PreviousTabs;
	std::vector<std::wstring> startupFolders; // Only relevant for StartupMode::CustomFolders.

	// Main window
	ValueWrapper<bool> showFullTitlePath = false;
	ValueWrapper<bool> showUserNameInTitleBar = false;
	ValueWrapper<bool> showPrivilegeLevelInTitleBar = false;

	// Toolbar display settings
	ValueWrapper<bool> showFolders = true;
	ValueWrapper<bool> showAddressBar = true;
	ValueWrapper<bool> showMainToolbar = true;
	ValueWrapper<bool> showBookmarksToolbar = false;
	ValueWrapper<bool> showDrivesToolbar = true;
	ValueWrapper<bool> showApplicationToolbar = false;
	ValueWrapper<bool> lockToolbars = true;

	// Tabs
	ValueWrapper<bool> alwaysShowTabBar = true;
	ValueWrapper<bool> showTabBarAtBottom = false;
	ValueWrapper<bool> extendTabControl = false;
	bool openTabsInForeground = false;
	ValueWrapper<int> tabHeightAdditionDip = TabAppearanceDefaults::SIZE_ADDITION_DIP;
	ValueWrapper<int> tabSidePaddingAdditionDip = TabAppearanceDefaults::SIZE_ADDITION_DIP;
	ValueWrapper<bool> useCustomTabColors = TabAppearanceDefaults::USE_CUSTOM_COLORS;
	ValueWrapper<COLORREF> activeTabBackgroundColor =
		TabAppearanceDefaults::ACTIVE_TAB_BACKGROUND_COLOR;
	ValueWrapper<COLORREF> activeTabTextColor = TabAppearanceDefaults::ACTIVE_TAB_TEXT_COLOR;
	ValueWrapper<COLORREF> inactiveTabBackgroundColor =
		TabAppearanceDefaults::INACTIVE_TAB_BACKGROUND_COLOR;
	ValueWrapper<COLORREF> inactiveTabTextColor = TabAppearanceDefaults::INACTIVE_TAB_TEXT_COLOR;

	// Treeview
	bool checkPinnedToNamespaceTreeProperty = false;
	ValueWrapper<bool> showQuickAccessInTreeView = true;

	// Display window
	ValueWrapper<COLORREF> displayWindowCentreColor = DisplayWindowDefaults::CENTRE_COLOR;
	ValueWrapper<COLORREF> displayWindowSurroundColor = DisplayWindowDefaults::SURROUND_COLOR;
	ValueWrapper<COLORREF> displayWindowTextColor = DisplayWindowDefaults::TEXT_COLOR;
	ValueWrapper<LOGFONT> displayWindowFont = DisplayWindowDefaults::FONT;

	// These are settings that are shared between all tabs. It's not
	// possible to adjust them on a per-tab basis.
	GlobalFolderSettings globalFolderSettings;

	FolderSettings defaultFolderSettings;

	// This is only used in tests.
	bool operator==(const Config &) const = default;

private:
	static std::wstring GetComputerFolderPath()
	{
		// It's assumed here that this won't fail.
		std::wstring computerPath;
		GetCsidlDisplayName(CSIDL_DRIVES, SHGDN_FORPARSING, computerPath);
		return computerPath;
	}
};
