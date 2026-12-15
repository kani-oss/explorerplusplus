// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "TabView.h"
#include "Config.h"
#include "ControlTestHelper.h"
#include "CustomFont.h"
#include "DarkModeManagerFake.h"
#include "ImageTestHelper.h"
#include "TabViewTestApi.h"
#include "TestParentView.h"
#include "ThemeManager.h"
#include "Win32ResourceLoader.h"
#include "../Helper/D2DHelper.h"
#include "../Helper/DpiCompatibility.h"
#include "../Helper/ImageHelper.h"
#include <gtest/gtest.h>
#include <wil/resource.h>
#include <CommCtrl.h>
#include <array>
#include <memory>
#include <string>
#include <vector>

using namespace testing;

namespace
{

class TestTabViewItem : public TabViewItem
{
public:
	TestTabViewItem(const std::wstring &title, const std::optional<int> &iconIndex = std::nullopt) :
		m_title(title),
		m_iconIndex(iconIndex)
	{
	}

	std::wstring GetText() const override
	{
		return m_title;
	}

	std::wstring GetTooltipText() const override
	{
		return L"";
	}

	std::optional<int> GetIconIndex() const override
	{
		return m_iconIndex;
	}

private:
	const std::wstring m_title;
	const std::optional<int> m_iconIndex;
};

}

class TabViewTest : public Test
{
protected:
	TabViewTest() :
		m_themeManager(&m_darkModeManager),
		m_resourceLoader(GetModuleHandle(nullptr), IconSet::Color, nullptr, nullptr),
		m_view(&m_parentView, WS_CHILD | TCS_FOCUSNEVER | TCS_SINGLELINE, &m_themeManager,
			&m_config, &m_resourceLoader),
		m_testApi(&m_view)
	{
	}

	std::vector<std::wstring> GetTabTitles() const
	{
		return { L"Tab 1", L"Tab 2", L"Tab 3" };
	}

	std::vector<TestTabViewItem *> AddTabs(const std::vector<std::wstring> &tabTitles)
	{
		std::vector<TestTabViewItem *> rawTabItems;

		for (size_t i = 0; i < tabTitles.size(); i++)
		{
			auto tabItem = std::make_unique<TestTabViewItem>(tabTitles[i]);
			rawTabItems.push_back(tabItem.get());
			m_view.AddTab(std::move(tabItem), static_cast<int>(i));
		}

		return rawTabItems;
	}

	void VerifyTabs(std::vector<TestTabViewItem *> rawTabItems)
	{
		ASSERT_EQ(static_cast<size_t>(m_view.GetNumTabs()), rawTabItems.size());

		for (size_t i = 0; i < rawTabItems.size(); i++)
		{
			EXPECT_EQ(m_view.GetTabAtIndex(static_cast<int>(i)), rawTabItems[i]);
		}
	}

	void ResizeWindowToFitTabs()
	{
		RECT displayRect = { 0, 0, 0, 0 };
		TabCtrl_AdjustRect(m_view.GetHWND(), true, &displayRect);
		int height = std::abs(displayRect.top);

		int numTabs = m_view.GetNumTabs();
		ASSERT_NE(numTabs, 0);

		auto lastTabRect = m_testApi.GetTabRect(numTabs - 1);

		auto res = MoveWindow(m_parentView.GetHWND(), 0, 0, lastTabRect.right, height, false);
		ASSERT_TRUE(res);

		res = MoveWindow(m_view.GetHWND(), 0, 0, lastTabRect.right, height, false);
		ASSERT_TRUE(res);
	}

	Config m_config;
	DarkModeManagerFake m_darkModeManager;
	ThemeManager m_themeManager;
	Win32ResourceLoader m_resourceLoader;

	TestParentView m_parentView;
	TabView m_view;
	TabViewTestApi m_testApi;
};

TEST_F(TabViewTest, AddTab)
{
	std::vector<std::wstring> tabTitles = GetTabTitles();
	auto rawTabItems = AddTabs(tabTitles);
	VerifyTabs(rawTabItems);
}

TEST_F(TabViewTest, TabPaddingChangesUpdateVariableTabRectsInBothDirections)
{
	wil::unique_himagelist imageList(ImageList_Create(16, 16, ILC_COLOR32, 1, 0));
	ASSERT_TRUE(imageList);
	ASSERT_NE(ImageList_AddIcon(imageList.get(), LoadIcon(nullptr, IDI_APPLICATION)), -1);
	m_view.SetImageList(imageList.get());
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Short", 0), 0);
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"A longer tab title", 0), 1);
	m_view.SelectTabAtIndex(0);
	ResizeWindowToFitTabs();
	auto layoutConnection = m_view.sizeUpdatedSignal.AddObserver(
		[this]()
		{
			RECT displayRect = {};
			TabCtrl_AdjustRect(m_view.GetHWND(), true, &displayRect);
			RECT clientRect;
			GetClientRect(m_view.GetHWND(), &clientRect);
			SetWindowPos(m_view.GetHWND(), nullptr, 0, 0, clientRect.right,
				std::abs(displayRect.top), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
		});

	auto getFirstTabRect = [this]()
	{
		auto rect = m_testApi.GetTabRect(0);
		return rect;
	};
	auto getWidth = [](const RECT &rect)
	{
		return rect.right - rect.left;
	};
	auto getHeight = [](const RECT &rect)
	{
		return rect.bottom - rect.top;
	};
	auto getTextWidth = [this, &getWidth]()
	{
		return getWidth(m_testApi.GetTabContentLayout(0).text);
	};
	auto getTabBarHeight = [this]()
	{
		RECT displayRect = {};
		TabCtrl_AdjustRect(m_view.GetHWND(), true, &displayRect);
		return std::abs(displayRect.top);
	};
	auto getGeometry = [this](int index)
	{
		auto layout = m_testApi.GetTabContentLayout(index);
		return std::array<RECT, 5>{ m_testApi.GetTabRect(index),
			m_testApi.GetTabRectForPainting(index), layout.icon, layout.text, layout.closeButton };
	};
	auto captureBitmap = [this]()
	{
		RECT clientRect;
		BOOL res = GetClientRect(m_view.GetHWND(), &clientRect);
		CHECK(res);

		wil::com_ptr_nothrow<IWICBitmapSource> bitmap;
		HRESULT hr = D2DHelper::DrawToBitmap(
			clientRect.right, clientRect.bottom, D2DHelper::GdiUsage::WillUse,
			[this, &clientRect](ID2D1RenderTarget *renderTarget)
			{
				return D2DHelper::DrawWithGdiInterop(renderTarget, D2D1_DC_INITIALIZE_MODE_CLEAR,
					[this, &clientRect](HDC hdc)
					{
						m_testApi.Paint(hdc, clientRect);
						return S_OK;
					});
			},
			bitmap);
		CHECK(SUCCEEDED(hr));
		return bitmap;
	};
	auto expectGeometryEqual =
		[](const std::array<RECT, 5> &actual, const std::array<RECT, 5> &expected)
	{
		for (size_t i = 0; i < actual.size(); i++)
		{
			EXPECT_EQ(actual[i].left, expected[i].left) << "rectangle " << i;
			EXPECT_EQ(actual[i].top, expected[i].top) << "rectangle " << i;
			EXPECT_EQ(actual[i].right, expected[i].right) << "rectangle " << i;
			EXPECT_EQ(actual[i].bottom, expected[i].bottom) << "rectangle " << i;
		}
	};

	const RECT initialRect = getFirstTabRect();
	const auto initialGeometry = getGeometry(0);
	const auto initialSecondGeometry = getGeometry(1);
	auto initialBitmap = captureBitmap();
	const int initialExtraPadding = m_testApi.GetExtraHorizontalPadding();
	const int initialTabBarHeight = getTabBarHeight();
	const int initialTextWidth = getTextWidth();
	const int secondTabWidth = getWidth(m_testApi.GetTabRect(1));
	m_config.tabHeightAdditionDip = 8;
	const RECT height8Rect = getFirstTabRect();
	const int height8TabBarHeight = getTabBarHeight();
	m_config.tabHeightAdditionDip = 0;
	const RECT restoredHeightRect = getFirstTabRect();
	const int restoredTabBarHeight = getTabBarHeight();

	const int initialWidth = getWidth(initialRect);
	m_config.tabSidePaddingAdditionDip = 8;
	const RECT padding8Rect = getFirstTabRect();
	m_config.tabSidePaddingAdditionDip = 0;
	const RECT restoredPaddingRect = getFirstTabRect();
	const auto restoredPaddingGeometry = getGeometry(0);
	const int restoredPaddingExtra = m_testApi.GetExtraHorizontalPadding();

	m_config.tabSidePaddingAdditionDip = 8;
	const RECT padding8AgainRect = getFirstTabRect();
	const auto padding8Geometry = getGeometry(0);
	m_config.tabSidePaddingAdditionDip = 16;
	const RECT padding16Rect = getFirstTabRect();
	m_config.tabSidePaddingAdditionDip = 8;
	const RECT restoredPadding8Rect = getFirstTabRect();
	const auto restoredPadding8Geometry = getGeometry(0);
	m_config.tabSidePaddingAdditionDip = 0;
	const auto restoredFrom8Geometry = getGeometry(0);

	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabHeightAdditionDip = 16;
	const RECT combined16Rect = getFirstTabRect();
	const int combined16TabBarHeight = getTabBarHeight();
	const int combined16TextWidth = getTextWidth();
	const int combined16SecondTabWidth = getWidth(m_testApi.GetTabRect(1));
	m_config.tabSidePaddingAdditionDip = 0;
	m_config.tabHeightAdditionDip = 0;
	const RECT restoredCombinedRect = getFirstTabRect();
	const auto restoredCombinedGeometry = getGeometry(0);
	const int restoredCombinedTabBarHeight = getTabBarHeight();

	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 8;
	m_config.tabSidePaddingAdditionDip = 0;
	const auto restoredFromDescendingGeometry = getGeometry(0);

	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 0;
	const auto restoredFrom32Geometry = getGeometry(0);
	const auto restoredFrom32SecondGeometry = getGeometry(1);
	auto restoredFrom32Bitmap = captureBitmap();
	m_view.SelectTabAtIndex(1);
	const auto selectedSecondInitialGeometry = getGeometry(1);
	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 0;
	const auto selectedSecondRestoredGeometry = getGeometry(1);
	m_view.SelectTabAtIndex(0);

	m_config.tabHeightAdditionDip = 0;
	m_config.tabSidePaddingAdditionDip = 0;
	const RECT repeatedApplyRect = getFirstTabRect();
	const auto repeatedApplyGeometry = getGeometry(0);

	m_config.mainFont = CustomFont(L"Segoe UI", 11);
	const auto customFontInitialGeometry = getGeometry(0);
	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 0;
	const auto customFontRestoredGeometry = getGeometry(0);
	m_config.mainFont = std::nullopt;
	const auto defaultFontRestoredGeometry = getGeometry(0);

	EXPECT_GT(getHeight(height8Rect), getHeight(initialRect));
	EXPECT_GT(height8TabBarHeight, initialTabBarHeight);
	EXPECT_EQ(getHeight(restoredHeightRect), getHeight(initialRect));
	EXPECT_EQ(restoredTabBarHeight, initialTabBarHeight);
	EXPECT_GT(getWidth(padding8Rect), initialWidth);
	EXPECT_EQ(getWidth(restoredPaddingRect), initialWidth);
	expectGeometryEqual(restoredPaddingGeometry, initialGeometry);
	EXPECT_EQ(restoredPaddingExtra, initialExtraPadding);
	EXPECT_GT(getWidth(padding16Rect), getWidth(padding8AgainRect));
	EXPECT_EQ(getWidth(restoredPadding8Rect), getWidth(padding8AgainRect));
	expectGeometryEqual(restoredPadding8Geometry, padding8Geometry);
	expectGeometryEqual(restoredFrom8Geometry, initialGeometry);
	EXPECT_GT(getWidth(combined16Rect), initialWidth);
	EXPECT_GT(getHeight(combined16Rect), getHeight(initialRect));
	EXPECT_GE(combined16TextWidth, initialTextWidth - 2);
	EXPECT_GT(combined16SecondTabWidth, getWidth(combined16Rect));
	EXPECT_GT(secondTabWidth, initialWidth);
	EXPECT_GT(combined16TabBarHeight, initialTabBarHeight);
	EXPECT_EQ(getWidth(restoredCombinedRect), initialWidth);
	EXPECT_EQ(getHeight(restoredCombinedRect), getHeight(initialRect));
	EXPECT_EQ(restoredCombinedTabBarHeight, initialTabBarHeight);
	EXPECT_TRUE(AreBitmapsEquivalent(restoredFrom32Bitmap.get(), initialBitmap.get()));
	expectGeometryEqual(restoredCombinedGeometry, initialGeometry);
	expectGeometryEqual(restoredFromDescendingGeometry, initialGeometry);
	expectGeometryEqual(restoredFrom32Geometry, initialGeometry);
	expectGeometryEqual(restoredFrom32SecondGeometry, initialSecondGeometry);
	expectGeometryEqual(selectedSecondRestoredGeometry, selectedSecondInitialGeometry);
	EXPECT_EQ(getWidth(repeatedApplyRect), initialWidth);
	EXPECT_EQ(getHeight(repeatedApplyRect), getHeight(initialRect));
	expectGeometryEqual(repeatedApplyGeometry, initialGeometry);
	expectGeometryEqual(customFontRestoredGeometry, customFontInitialGeometry);
	expectGeometryEqual(defaultFontRestoredGeometry, initialGeometry);
	layoutConnection.disconnect();
}

TEST_F(TabViewTest, TabSizeUpdatePreservesAdjustedImageIndexes)
{
	wil::unique_himagelist imageList(ImageList_Create(16, 16, ILC_COLOR32, 3, 0));
	ASSERT_TRUE(imageList);
	ASSERT_NE(ImageList_AddIcon(imageList.get(), LoadIcon(nullptr, IDI_APPLICATION)), -1);
	ASSERT_NE(ImageList_AddIcon(imageList.get(), LoadIcon(nullptr, IDI_QUESTION)), -1);
	ASSERT_NE(ImageList_AddIcon(imageList.get(), LoadIcon(nullptr, IDI_WARNING)), -1);
	m_view.SetImageList(imageList.get());

	constexpr int numTabs = 8;
	for (int i = 0; i < numTabs; i++)
	{
		auto title = L"Long directory name for tab " + std::to_wstring(i);
		m_view.AddTab(std::make_unique<TestTabViewItem>(title, i % 3), i);
	}

	MoveWindow(m_view.GetHWND(), 0, 0, 140, 60, TRUE);
	TabCtrl_SetCurSel(m_view.GetHWND(), numTabs - 1);

	// Removing an image through the tab control adjusts the image indexes it stores. The test items
	// intentionally retain their original indexes, matching TabBarItem's cached icon index.
	TabCtrl_RemoveImage(m_view.GetHWND(), 0);
	ASSERT_EQ(ImageList_GetImageCount(imageList.get()), 2);

	RECT firstTabRect = m_testApi.GetTabRect(0);
	ASSERT_LT(firstTabRect.left, 0);

	for (int i = 0; i < numTabs; i++)
	{
		TCITEM item = {};
		item.mask = TCIF_IMAGE;
		ASSERT_TRUE(TabCtrl_GetItem(m_view.GetHWND(), i, &item));
		EXPECT_EQ(item.iImage, (i % 3) - 1);
	}

	auto hdc = wil::GetDC(m_view.GetHWND());
	ASSERT_TRUE(hdc);
	auto verifyImageIndexesAndDraw = [&]()
	{
		for (int i = 0; i < numTabs; i++)
		{
			TCITEM item = {};
			item.mask = TCIF_IMAGE;
			ASSERT_TRUE(TabCtrl_GetItem(m_view.GetHWND(), i, &item));
			if (item.iImage == -1)
			{
				continue;
			}

			ASSERT_GE(item.iImage, 0);
			ASSERT_LT(item.iImage, ImageList_GetImageCount(imageList.get()));

			auto layout = m_testApi.GetTabContentLayout(i);
			EXPECT_TRUE(ImageList_Draw(imageList.get(), item.iImage, hdc.get(), layout.icon.left,
				layout.icon.top, ILD_NORMAL));
		}
	};

	verifyImageIndexesAndDraw();
	m_config.tabHeightAdditionDip = 8;
	verifyImageIndexesAndDraw();
	m_config.tabSidePaddingAdditionDip = 8;
	verifyImageIndexesAndDraw();
	m_config.tabHeightAdditionDip = 16;
	verifyImageIndexesAndDraw();
	m_config.tabHeightAdditionDip = 8;
	verifyImageIndexesAndDraw();
	m_config.tabSidePaddingAdditionDip = 0;
	verifyImageIndexesAndDraw();
	m_config.tabHeightAdditionDip = 0;
	verifyImageIndexesAndDraw();
}

TEST_F(TabViewTest, HorizontalPaddingResetAfterOverflowRestoresTabWidths)
{
	wil::unique_himagelist imageList(ImageList_Create(16, 16, ILC_COLOR32, 1, 0));
	ASSERT_TRUE(imageList);
	ASSERT_NE(ImageList_AddIcon(imageList.get(), LoadIcon(nullptr, IDI_APPLICATION)), -1);
	m_view.SetImageList(imageList.get());
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Short", 0), 0);
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"A longer tab title", 0), 1);
	m_view.SelectTabAtIndex(0);
	ResizeWindowToFitTabs();
	auto layoutConnection = m_view.sizeUpdatedSignal.AddObserver(
		[this]()
		{
			RECT displayRect = {};
			TabCtrl_AdjustRect(m_view.GetHWND(), true, &displayRect);
			RECT clientRect;
			GetClientRect(m_view.GetHWND(), &clientRect);
			SetWindowPos(m_view.GetHWND(), nullptr, 0, 0, clientRect.right,
				std::abs(displayRect.top), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
		});

	auto firstTabRect = [this]()
	{
		return m_testApi.GetTabRect(0);
	};
	RECT initialRect = firstTabRect();
	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 0;
	RECT restoredRect = firstTabRect();

	EXPECT_EQ(restoredRect.left, initialRect.left);
	EXPECT_EQ(restoredRect.right, initialRect.right);
	EXPECT_EQ(m_testApi.GetTabRect(1).left, initialRect.right);
	layoutConnection.disconnect();
}

TEST_F(TabViewTest, CombinedTabSizeResetAfterOverflowRestoresTabWidths)
{
	wil::unique_himagelist imageList(ImageList_Create(16, 16, ILC_COLOR32, 1, 0));
	ASSERT_TRUE(imageList);
	ASSERT_NE(ImageList_AddIcon(imageList.get(), LoadIcon(nullptr, IDI_APPLICATION)), -1);
	m_view.SetImageList(imageList.get());
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Short", 0), 0);
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"A longer tab title", 0), 1);
	m_view.SelectTabAtIndex(0);
	ResizeWindowToFitTabs();
	int layoutUpdateCount = 0;
	auto layoutConnection = m_view.sizeUpdatedSignal.AddObserver(
		[this, &layoutUpdateCount]()
		{
			layoutUpdateCount++;
			RECT displayRect = {};
			TabCtrl_AdjustRect(m_view.GetHWND(), true, &displayRect);
			RECT clientRect;
			GetClientRect(m_view.GetHWND(), &clientRect);
			SetWindowPos(m_view.GetHWND(), nullptr, 0, 0, clientRect.right,
				std::abs(displayRect.top), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
		});

	auto firstTabRect = [this]()
	{
		return m_testApi.GetTabRect(0);
	};
	RECT initialRect = firstTabRect();
	m_config.tabHeightAdditionDip = 16;
	RECT height16Rect = firstTabRect();
	m_config.tabHeightAdditionDip = 0;
	RECT heightRestoredRect = firstTabRect();
	m_config.tabSidePaddingAdditionDip = 16;
	RECT padding16Rect = firstTabRect();
	m_config.tabSidePaddingAdditionDip = 0;
	RECT paddingRestoredRect = firstTabRect();
	m_config.tabSidePaddingAdditionDip = 16;
	m_config.tabHeightAdditionDip = 16;
	m_config.tabSidePaddingAdditionDip = 0;
	m_config.tabHeightAdditionDip = 0;
	RECT restoredRect = firstTabRect();

	EXPECT_EQ(restoredRect.left, initialRect.left);
	EXPECT_EQ(restoredRect.right, initialRect.right);
	EXPECT_EQ(heightRestoredRect.right, initialRect.right);
	EXPECT_EQ(paddingRestoredRect.right, initialRect.right);
	EXPECT_GT(height16Rect.bottom - height16Rect.top, initialRect.bottom - initialRect.top);
	EXPECT_EQ(height16Rect.bottom - height16Rect.top - (initialRect.bottom - initialRect.top),
		DpiCompatibility::GetInstance().ScaleValue(m_view.GetHWND(), 16));
	EXPECT_GT(padding16Rect.right, initialRect.right);
	EXPECT_EQ(m_testApi.GetTabRect(1).left, initialRect.right);
	EXPECT_EQ(layoutUpdateCount, 8);
	layoutConnection.disconnect();
}

TEST_F(TabViewTest, RemoveTab)
{
	std::vector<std::wstring> tabTitles = GetTabTitles();
	auto rawTabItems = AddTabs(tabTitles);

	m_view.RemoveTab(1);
	rawTabItems.erase(rawTabItems.begin() + 1);
	VerifyTabs(rawTabItems);

	m_view.RemoveTab(0);
	rawTabItems.erase(rawTabItems.begin());
	VerifyTabs(rawTabItems);
}

TEST_F(TabViewTest, SelectedIndex)
{
	EXPECT_EQ(m_view.MaybeGetSelectedIndex(), std::nullopt);

	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab"), 0);
	EXPECT_EQ(m_view.MaybeGetSelectedIndex(), 0);
	EXPECT_EQ(m_view.GetSelectedIndex(), 0);
}

TEST_F(TabViewTest, GetNumTabs)
{
	EXPECT_EQ(m_view.GetNumTabs(), 0);

	std::vector<std::wstring> tabTitles = GetTabTitles();
	AddTabs(tabTitles);
	EXPECT_EQ(m_view.GetNumTabs(), 3);

	m_view.RemoveTab(2);
	EXPECT_EQ(m_view.GetNumTabs(), 2);

	m_view.RemoveTab(0);
	EXPECT_EQ(m_view.GetNumTabs(), 1);

	m_view.RemoveTab(0);
	EXPECT_EQ(m_view.GetNumTabs(), 0);
}

TEST_F(TabViewTest, SelectOnClick)
{
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 1"), 0);
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 2"), 1);
	m_view.SelectTabAtIndex(0);

	// For the tab control to select a tab on click, the tab needs to be in the visible portion of
	// the control, which is why the window is resized here. Without this, the test would fail,
	// since the control will ignore clicks that occur outside of the client area.
	ResizeWindowToFitTabs();

	// If a tab is clicked outside of the close button, the tab should be selected.
	auto layout = m_testApi.GetTabContentLayout(1);
	SimulateClick(m_view.GetHWND(), { layout.text.left, layout.text.top });
	EXPECT_EQ(m_view.GetSelectedIndex(), 1);

	// If the close button is clicked, the tab shouldn't be selected.
	layout = m_testApi.GetTabContentLayout(0);
	SimulateClick(m_view.GetHWND(), { layout.closeButton.left, layout.closeButton.top });
	EXPECT_EQ(m_view.GetSelectedIndex(), 1);
}

TEST_F(TabViewTest, CloseButtonClick)
{
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 1"), 0);

	auto tab2 = std::make_unique<TestTabViewItem>(L"Tab 2");

	MockFunction<void()> closedCallback;
	tab2->SetClosedCallback(closedCallback.AsStdFunction());

	m_view.AddTab(std::move(tab2), 1);

	ResizeWindowToFitTabs();

	auto layout = m_testApi.GetTabContentLayout(1);

	EXPECT_CALL(closedCallback, Call());
	SimulateClick(m_view.GetHWND(), { layout.closeButton.left, layout.closeButton.top });
}

TEST_F(TabViewTest, IgnoredCloseButtonClick)
{
	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 1"), 0);

	auto tab2 = std::make_unique<TestTabViewItem>(L"Tab 2");

	MockFunction<void()> closedCallback;
	tab2->SetClosedCallback(closedCallback.AsStdFunction());

	m_view.AddTab(std::move(tab2), 1);

	ResizeWindowToFitTabs();

	auto layout = m_testApi.GetTabContentLayout(1);

	EXPECT_CALL(closedCallback, Call()).Times(0);

	// The mouse button goes down on the close button, but up elsewhere on the tab, so the close
	// callback shouldn't be invoked.
	SimulateClick(m_view.GetHWND(), { layout.closeButton.left, layout.closeButton.top },
		{ layout.text.left, layout.text.top });

	// Here, the mouse button goes up on the close button, but down somewhere else, so the close
	// callback shouldn't be invoked in this case either.
	SimulateClick(m_view.GetHWND(), { layout.text.left, layout.text.top },
		{ layout.closeButton.left, layout.closeButton.top });
}

class TabViewPaintTest : public TabViewTest
{
protected:
	enum class ChangeType
	{
		ChangeExpected,
		ChangeNotExpected
	};

	void SetUp() override
	{
		TabViewTest::SetUp();

		int imageSize = 16;
		m_imageList.reset(ImageList_Create(imageSize, imageSize, ILC_COLOR32 | ILC_MASK, 0, 1));
		ASSERT_NE(m_imageList, nullptr);

		auto bitmap = BuildTestBitmap(imageSize, imageSize);
		m_imageIndex = ImageHelper::AddBitmapToImageList(m_imageList.get(), bitmap.get());

		m_view.SetImageList(m_imageList.get());

		m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 1", m_imageIndex), 0);
		m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 2", m_imageIndex), 1);
		m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 3", m_imageIndex), 2);

		m_view.SelectTabAtIndex(0);

		ResizeWindowToFitTabs();
	}

	void PerformPaintTest(ChangeType changeType)
	{
		RECT clientRect;
		auto res = GetClientRect(m_view.GetHWND(), &clientRect);
		ASSERT_TRUE(res);

		if (!m_previousBitmap)
		{
			m_previousBitmap = BuildTestBitmap(clientRect.right, clientRect.bottom);
		}

		wil::com_ptr_nothrow<IWICBitmapSource> bitmap;
		ASSERT_HRESULT_SUCCEEDED(D2DHelper::DrawToBitmap(
			clientRect.right, clientRect.bottom, D2DHelper::GdiUsage::WillUse,
			[this, &clientRect](ID2D1RenderTarget *renderTarget)
			{ return PaintTabView(renderTarget, clientRect); }, bitmap));

		EXPECT_EQ(AreBitmapsEquivalent(bitmap.get(), m_previousBitmap.get()),
			changeType == ChangeType::ChangeNotExpected);

		m_previousBitmap = bitmap;
	}

	HRESULT PaintTabView(ID2D1RenderTarget *renderTarget, const RECT &rect)
	{
		return D2DHelper::DrawWithGdiInterop(renderTarget, D2D1_DC_INITIALIZE_MODE_CLEAR,
			[this, &rect](HDC hdc)
			{
				m_testApi.Paint(hdc, rect);
				return S_OK;
			});
	}

	wil::unique_himagelist m_imageList;
	int m_imageIndex;
	wil::com_ptr_nothrow<IWICBitmapSource> m_previousBitmap;
};

// Ultimately, checking that the tab control is being rendered "correctly" is difficult. Performing
// a pixel-level comparison on the generated content and reference content isn't going to work for a
// few reasons:
//
// - The underlying tab control is still responsible for calculating the size of every tab and
//   laying them out. Minor differences in tab size or layout would cause an exact comparison to
//   fail.
// - Different systems can use different DPI levels, causing the control to be rendered at different
//   sizes.
// - Text rendering may differ slightly on different versions of Windows or different systems.
//
// Potentially, a visual comparison could be performed with some allowable percentage difference.
// But that's more complicated and would still potentially have false positives and false negatives.
//
// Therefore, the approach taken here is simply to draw the control into a DC and check that at
// least something has been drawn. This is at least somewhat useful, since the rendering code has
// various DCHECKs/CHECKs, so invoking the code in an automated way helps to verify that the
// functions that are being called are executing correctly.
//
// There is also some verification that what's drawn changes as the state of the control changes.
TEST_F(TabViewPaintTest, Paint)
{
	PerformPaintTest(ChangeType::ChangeExpected);
	PerformPaintTest(ChangeType::ChangeNotExpected);

	// Previously, there was no hot item, whereas item 1 is now marked as hot. The contents of the
	// control should now be different.
	m_testApi.SetHotItemDetails(1, TabViewTestApi::TabPart::Body);
	PerformPaintTest(ChangeType::ChangeExpected);

	// The selection has changed, so the contents of the control should have changed again.
	m_view.SelectTabAtIndex(1);
	m_testApi.ClearHotItemDetails();
	PerformPaintTest(ChangeType::ChangeExpected);

	// Item 1 is selected. Its appearance shouldn't change if it becomes hot. So, the contents of
	// the control shouldn't change here.
	m_testApi.SetHotItemDetails(1, TabViewTestApi::TabPart::Body);
	PerformPaintTest(ChangeType::ChangeNotExpected);

	// The close button on item 1 is now hot, so it should be drawn differently.
	m_testApi.SetHotItemDetails(1, TabViewTestApi::TabPart::CloseButton);
	PerformPaintTest(ChangeType::ChangeExpected);

	m_view.AddTab(std::make_unique<TestTabViewItem>(L"Tab 4", m_imageIndex), 3);
	ResizeWindowToFitTabs();
	PerformPaintTest(ChangeType::ChangeExpected);

	m_view.RemoveTab(3);
	PerformPaintTest(ChangeType::ChangeExpected);
}
