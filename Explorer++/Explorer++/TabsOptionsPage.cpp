// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "TabsOptionsPage.h"
#include "Config.h"
#include "MainResource.h"
#include "../Helper/ResizableDialogHelper.h"
#include <commdlg.h>
#include <algorithm>

namespace TabsOptionsPageHelpers
{
bool HasCompleteSizeControls(HWND dialog)
{
	return GetDlgItem(dialog, IDC_TABS_APPEARANCE_HEIGHT)
		&& GetDlgItem(dialog, IDC_TABS_APPEARANCE_HEIGHT_SPIN)
		&& GetDlgItem(dialog, IDC_TABS_APPEARANCE_SIDE_PADDING)
		&& GetDlgItem(dialog, IDC_TABS_APPEARANCE_SIDE_SPIN);
}

bool HasCompleteColorControls(HWND dialog)
{
	return GetDlgItem(dialog, IDC_TABS_USE_CUSTOM_COLORS)
		&& GetDlgItem(dialog, IDC_TABS_ACTIVE_BACKGROUND)
		&& GetDlgItem(dialog, IDC_TABS_ACTIVE_TEXT)
		&& GetDlgItem(dialog, IDC_TABS_INACTIVE_BACKGROUND)
		&& GetDlgItem(dialog, IDC_TABS_INACTIVE_TEXT);
}

void SaveAppearanceSettings(HWND dialog, Config &config, COLORREF activeTabBackgroundColor,
	COLORREF activeTabTextColor, COLORREF inactiveTabBackgroundColor, COLORREF inactiveTabTextColor)
{
	if (HasCompleteSizeControls(dialog))
	{
		BOOL validValue;
		// Apply the horizontal padding first. Changing the height while expanded horizontal padding
		// is active can leave variable-width tabs with stale item rectangles.
		UINT sidePaddingAddition =
			GetDlgItemInt(dialog, IDC_TABS_APPEARANCE_SIDE_PADDING, &validValue, false);
		config.tabSidePaddingAdditionDip = static_cast<int>(std::clamp<UINT>(
			validValue ? sidePaddingAddition : 0, TabAppearanceDefaults::MINIMUM_SIZE_ADDITION_DIP,
			TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP));
		UINT heightAddition = GetDlgItemInt(dialog, IDC_TABS_APPEARANCE_HEIGHT, &validValue, false);
		config.tabHeightAdditionDip = static_cast<int>(std::clamp<UINT>(
			validValue ? heightAddition : 0, TabAppearanceDefaults::MINIMUM_SIZE_ADDITION_DIP,
			TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP));
	}

	if (HasCompleteColorControls(dialog))
	{
		config.useCustomTabColors =
			IsDlgButtonChecked(dialog, IDC_TABS_USE_CUSTOM_COLORS) == BST_CHECKED;
		config.activeTabBackgroundColor = activeTabBackgroundColor;
		config.activeTabTextColor = activeTabTextColor;
		config.inactiveTabBackgroundColor = inactiveTabBackgroundColor;
		config.inactiveTabTextColor = inactiveTabTextColor;
	}
}
}

TabsOptionsPage::TabsOptionsPage(HWND parent, const ResourceLoader *resourceLoader, Config *config,
	SettingChangedCallback settingChangedCallback, HWND tooltipWindow) :
	OptionsPage(IDD_OPTIONS_TABS, IDS_OPTIONS_TABS_TITLE, parent, resourceLoader, config,
		settingChangedCallback, tooltipWindow)
{
}

std::unique_ptr<ResizableDialogHelper> TabsOptionsPage::InitializeResizeDialogHelper()
{
	std::vector<ResizableDialogControl> controls;
	controls.emplace_back(GetDlgItem(GetDialog(), IDC_TABS_TASKBARTHUMBNAILS), MovingType::None,
		SizingType::Horizontal);
	controls.emplace_back(GetDlgItem(GetDialog(), IDC_TABS_CLOSECONFIRMATION), MovingType::None,
		SizingType::Horizontal);
	controls.emplace_back(GetDlgItem(GetDialog(), IDC_TABS_OPENNEXTTOCURRENT), MovingType::None,
		SizingType::Horizontal);
	controls.emplace_back(GetDlgItem(GetDialog(), IDC_SETTINGS_CHECK_ALWAYSNEWTAB),
		MovingType::None, SizingType::Horizontal);
	controls.emplace_back(GetDlgItem(GetDialog(), IDC_TABS_DOUBLECLICKCLOSE), MovingType::None,
		SizingType::Horizontal);
	return std::make_unique<ResizableDialogHelper>(GetDialog(), controls);
}

void TabsOptionsPage::InitializeControls()
{
	m_tabHeightAdditionDip = m_config->tabHeightAdditionDip.get();
	m_tabSidePaddingAdditionDip = m_config->tabSidePaddingAdditionDip.get();
	m_useCustomTabColors = m_config->useCustomTabColors.get();
	m_activeTabBackgroundColor = m_config->activeTabBackgroundColor.get();
	m_activeTabTextColor = m_config->activeTabTextColor.get();
	m_inactiveTabBackgroundColor = m_config->inactiveTabBackgroundColor.get();
	m_inactiveTabTextColor = m_config->inactiveTabTextColor.get();

	if (HasCompleteSizeControls())
	{
		SetDlgItemInt(GetDialog(), IDC_TABS_APPEARANCE_HEIGHT, m_tabHeightAdditionDip, false);
		SetDlgItemInt(GetDialog(), IDC_TABS_APPEARANCE_SIDE_PADDING, m_tabSidePaddingAdditionDip,
			false);
		SendDlgItemMessage(GetDialog(), IDC_TABS_APPEARANCE_HEIGHT_SPIN, UDM_SETRANGE32,
			TabAppearanceDefaults::MINIMUM_SIZE_ADDITION_DIP,
			TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP);
		SendDlgItemMessage(GetDialog(), IDC_TABS_APPEARANCE_SIDE_SPIN, UDM_SETRANGE32,
			TabAppearanceDefaults::MINIMUM_SIZE_ADDITION_DIP,
			TabAppearanceDefaults::MAXIMUM_SIZE_ADDITION_DIP);
	}

	if (HasCompleteColorControls() && m_useCustomTabColors)
	{
		CheckDlgButton(GetDialog(), IDC_TABS_USE_CUSTOM_COLORS, BST_CHECKED);
	}

	if (m_config->showTaskbarThumbnails.get())
	{
		CheckDlgButton(GetDialog(), IDC_TABS_TASKBARTHUMBNAILS, BST_CHECKED);
	}

	if (m_config->confirmCloseTabs)
	{
		CheckDlgButton(GetDialog(), IDC_TABS_CLOSECONFIRMATION, BST_CHECKED);
	}

	if (m_config->openNewTabNextToCurrent)
	{
		CheckDlgButton(GetDialog(), IDC_TABS_OPENNEXTTOCURRENT, BST_CHECKED);
	}

	if (m_config->alwaysOpenNewTab)
	{
		CheckDlgButton(GetDialog(), IDC_SETTINGS_CHECK_ALWAYSNEWTAB, BST_CHECKED);
	}

	if (m_config->doubleClickTabClose)
	{
		CheckDlgButton(GetDialog(), IDC_TABS_DOUBLECLICKCLOSE, BST_CHECKED);
	}

	UpdateColorButtonLabels();
	UpdateColorControls();
	m_initializingControls = false;
}

void TabsOptionsPage::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (HIWORD(wParam) == EN_CHANGE)
	{
		switch (LOWORD(wParam))
		{
		case IDC_TABS_APPEARANCE_HEIGHT:
		case IDC_TABS_APPEARANCE_SIDE_PADDING:
			if (!m_initializingControls && HasCompleteSizeControls())
			{
				m_settingChangedCallback();
			}
			return;
		}
	}

	UNREFERENCED_PARAMETER(lParam);

	switch (LOWORD(wParam))
	{
	case IDC_TABS_TASKBARTHUMBNAILS:
	case IDC_TABS_CLOSECONFIRMATION:
	case IDC_TABS_OPENNEXTTOCURRENT:
	case IDC_SETTINGS_CHECK_ALWAYSNEWTAB:
	case IDC_TABS_DOUBLECLICKCLOSE:
		m_settingChangedCallback();
		break;

	case IDC_TABS_USE_CUSTOM_COLORS:
		if (!HasCompleteColorControls())
		{
			break;
		}

		m_useCustomTabColors =
			IsDlgButtonChecked(GetDialog(), IDC_TABS_USE_CUSTOM_COLORS) == BST_CHECKED;
		UpdateColorControls();
		m_settingChangedCallback();
		break;

	case IDC_TABS_ACTIVE_BACKGROUND:
		if (!HasCompleteColorControls())
		{
			break;
		}
		ChooseColor(m_activeTabBackgroundColor);
		break;

	case IDC_TABS_ACTIVE_TEXT:
		if (!HasCompleteColorControls())
		{
			break;
		}
		ChooseColor(m_activeTabTextColor);
		break;

	case IDC_TABS_INACTIVE_BACKGROUND:
		if (!HasCompleteColorControls())
		{
			break;
		}
		ChooseColor(m_inactiveTabBackgroundColor);
		break;

	case IDC_TABS_INACTIVE_TEXT:
		if (!HasCompleteColorControls())
		{
			break;
		}
		ChooseColor(m_inactiveTabTextColor);
		break;

	case IDC_TABS_APPEARANCE_DEFAULTS:
		RestoreAppearanceDefaults();
		break;
	}
}

void TabsOptionsPage::SaveSettings()
{
	m_config->showTaskbarThumbnails =
		(IsDlgButtonChecked(GetDialog(), IDC_TABS_TASKBARTHUMBNAILS) == BST_CHECKED);

	m_config->confirmCloseTabs =
		(IsDlgButtonChecked(GetDialog(), IDC_TABS_CLOSECONFIRMATION) == BST_CHECKED);

	m_config->openNewTabNextToCurrent =
		(IsDlgButtonChecked(GetDialog(), IDC_TABS_OPENNEXTTOCURRENT) == BST_CHECKED);

	m_config->alwaysOpenNewTab =
		(IsDlgButtonChecked(GetDialog(), IDC_SETTINGS_CHECK_ALWAYSNEWTAB) == BST_CHECKED);

	m_config->doubleClickTabClose =
		(IsDlgButtonChecked(GetDialog(), IDC_TABS_DOUBLECLICKCLOSE) == BST_CHECKED);

	TabsOptionsPageHelpers::SaveAppearanceSettings(GetDialog(), *m_config,
		m_activeTabBackgroundColor, m_activeTabTextColor, m_inactiveTabBackgroundColor,
		m_inactiveTabTextColor);
}

bool TabsOptionsPage::HasCompleteSizeControls() const
{
	return TabsOptionsPageHelpers::HasCompleteSizeControls(GetDialog());
}

bool TabsOptionsPage::HasCompleteColorControls() const
{
	return TabsOptionsPageHelpers::HasCompleteColorControls(GetDialog());
}

void TabsOptionsPage::UpdateColorControls()
{
	bool hasCompleteControls = HasCompleteColorControls();
	auto customColorsControl = GetDlgItem(GetDialog(), IDC_TABS_USE_CUSTOM_COLORS);
	if (customColorsControl)
	{
		EnableWindow(customColorsControl, hasCompleteControls);
	}

	BOOL enableColorControls = hasCompleteControls && m_useCustomTabColors;
	for (int controlId : { IDC_TABS_ACTIVE_BACKGROUND, IDC_TABS_ACTIVE_TEXT,
			 IDC_TABS_INACTIVE_BACKGROUND, IDC_TABS_INACTIVE_TEXT })
	{
		auto control = GetDlgItem(GetDialog(), controlId);
		if (control)
		{
			EnableWindow(control, enableColorControls);
		}
	}
}

void TabsOptionsPage::UpdateColorButtonLabels()
{
	const auto setLabel = [this](int controlId, const wchar_t *label, COLORREF color)
	{
		wchar_t text[64];
		StringCchPrintf(text, std::size(text), L"%s #%02X%02X%02X", label, GetRValue(color),
			GetGValue(color), GetBValue(color));
		SetDlgItemText(GetDialog(), controlId, text);
	};

	if (GetDlgItem(GetDialog(), IDC_TABS_ACTIVE_BACKGROUND))
	{
		setLabel(IDC_TABS_ACTIVE_BACKGROUND, L"Active bg", m_activeTabBackgroundColor);
	}
	if (GetDlgItem(GetDialog(), IDC_TABS_ACTIVE_TEXT))
	{
		setLabel(IDC_TABS_ACTIVE_TEXT, L"Active text", m_activeTabTextColor);
	}
	if (GetDlgItem(GetDialog(), IDC_TABS_INACTIVE_BACKGROUND))
	{
		setLabel(IDC_TABS_INACTIVE_BACKGROUND, L"Inactive bg", m_inactiveTabBackgroundColor);
	}
	if (GetDlgItem(GetDialog(), IDC_TABS_INACTIVE_TEXT))
	{
		setLabel(IDC_TABS_INACTIVE_TEXT, L"Inactive text", m_inactiveTabTextColor);
	}
}

void TabsOptionsPage::ChooseColor(COLORREF &color)
{
	static COLORREF customColors[16] = {};

	CHOOSECOLOR chooseColor = {};
	chooseColor.lStructSize = sizeof(chooseColor);
	chooseColor.hwndOwner = GetDialog();
	chooseColor.rgbResult = color;
	chooseColor.lpCustColors = customColors;
	chooseColor.Flags = CC_FULLOPEN | CC_RGBINIT;

	if (::ChooseColor(&chooseColor))
	{
		color = chooseColor.rgbResult;
		UpdateColorButtonLabels();
		m_settingChangedCallback();
	}
}

void TabsOptionsPage::RestoreAppearanceDefaults()
{
	bool settingsChanged = false;
	if (HasCompleteSizeControls())
	{
		m_tabHeightAdditionDip = TabAppearanceDefaults::SIZE_ADDITION_DIP;
		m_tabSidePaddingAdditionDip = TabAppearanceDefaults::SIZE_ADDITION_DIP;
		SetDlgItemInt(GetDialog(), IDC_TABS_APPEARANCE_HEIGHT, m_tabHeightAdditionDip, false);
		SetDlgItemInt(GetDialog(), IDC_TABS_APPEARANCE_SIDE_PADDING, m_tabSidePaddingAdditionDip,
			false);
		settingsChanged = true;
	}

	if (HasCompleteColorControls())
	{
		m_useCustomTabColors = TabAppearanceDefaults::USE_CUSTOM_COLORS;
		m_activeTabBackgroundColor = TabAppearanceDefaults::ACTIVE_TAB_BACKGROUND_COLOR;
		m_activeTabTextColor = TabAppearanceDefaults::ACTIVE_TAB_TEXT_COLOR;
		m_inactiveTabBackgroundColor = TabAppearanceDefaults::INACTIVE_TAB_BACKGROUND_COLOR;
		m_inactiveTabTextColor = TabAppearanceDefaults::INACTIVE_TAB_TEXT_COLOR;
		CheckDlgButton(GetDialog(), IDC_TABS_USE_CUSTOM_COLORS, BST_UNCHECKED);
		UpdateColorButtonLabels();
		UpdateColorControls();
		settingsChanged = true;
	}

	if (settingsChanged)
	{
		m_settingChangedCallback();
	}
}
