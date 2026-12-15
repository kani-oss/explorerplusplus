// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "OptionsPage.h"

namespace TabsOptionsPageHelpers
{
bool HasCompleteSizeControls(HWND dialog);
bool HasCompleteColorControls(HWND dialog);
void SaveAppearanceSettings(HWND dialog, Config &config, COLORREF activeTabBackgroundColor,
	COLORREF activeTabTextColor, COLORREF inactiveTabBackgroundColor,
	COLORREF inactiveTabTextColor);
}

class TabsOptionsPage : public OptionsPage
{
public:
	TabsOptionsPage(HWND parent, const ResourceLoader *resourceLoader, Config *config,
		SettingChangedCallback settingChangedCallback, HWND tooltipWindow);

	void SaveSettings() override;

private:
	std::unique_ptr<ResizableDialogHelper> InitializeResizeDialogHelper() override;
	void InitializeControls() override;

	void OnCommand(WPARAM wParam, LPARAM lParam) override;
	void UpdateColorControls();
	void UpdateColorButtonLabels();
	void ChooseColor(COLORREF &color);
	void RestoreAppearanceDefaults();
	bool HasCompleteSizeControls() const;
	bool HasCompleteColorControls() const;

	int m_tabHeightAdditionDip = 0;
	int m_tabSidePaddingAdditionDip = 0;
	bool m_useCustomTabColors = false;
	COLORREF m_activeTabBackgroundColor = 0;
	COLORREF m_activeTabTextColor = 0;
	COLORREF m_inactiveTabBackgroundColor = 0;
	COLORREF m_inactiveTabTextColor = 0;
	bool m_initializingControls = true;
};
