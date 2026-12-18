// WinDirStat - Windows Directory Statistics
// Copyright © WinDirStat Team
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Distributed WITHOUT ANY WARRANTY; see LICENSE.md for details.

#pragma once

#include "pch.h"
#include "PageShared.h"
#include "ColorButton.h"
#include "XYSlider.h"

//
// CPageTreeMap. "Settings" property page "Graphs".
//
class CPageTreeMap final : public MessageTarget<CPageTreeMap, CSettingsPage>
{
public:
    enum : std::uint8_t { IDD = IDD_PAGE_TREEMAP };

    CPageTreeMap();
    ~CPageTreeMap() override = default;

    bool PreprocessMessage(MSG* pMsg) override;

protected:
    void LoadOptions();
    void ReadOptions();
    void UpdateLabels();
    void UpdatePresetSelection(bool rememberCustom = false);
    void ApplyAppearance(const CTreeMap::Options& appearance);
    void OnSomethingChanged();

    void InitializePage() override;
    std::optional<ValidationError> PrepareSettings() override;

    CTreeMap::Options m_options{}; // Current options
    std::optional<CTreeMap::Options> m_customOptions;

    CTreeMapPreview m_preview;

    CComboBox m_styleCombo;
    CComboBox m_presetCombo;
    CColorButton m_highlightColor;
    CColorButton m_gridColor;
    CColorButton m_blockFolderColor;
    CColorButton m_blockFileColor;
    CColorButton m_blockOutlineColor;
    COLORREF m_blockFolderSetting = CLR_DEFAULT;
    COLORREF m_blockFileSetting = CLR_DEFAULT;
    COLORREF m_blockOutlineSetting = CLR_DEFAULT;

    CSliderCtrl m_brightness;
    CSliderCtrl m_cushionShading;
    CSliderCtrl m_height;
    CSliderCtrl m_scaleFactor;
    CXySlider m_lightSource;

public:
    static std::span<const RouteEntry> Routes();

protected:
    void OnColorChangedTreeMapGrid(NMHDR*, LRESULT*);
    void OnColorChangedBlockFolder(NMHDR*, LRESULT*);
    void OnColorChangedBlockFile(NMHDR*, LRESULT*);
    void OnColorChangedBlockOutline(NMHDR*, LRESULT*);
    void OnPresetChanged();
};

inline std::span<const RouteEntry> CPageTreeMap::Routes()
{
    static constexpr std::array entries
    {
        Route::Window<&OnSomethingChanged>(WM_HSCROLL),
        Route::Notify<&OnColorChangedTreeMapGrid>(COLBN_CHANGED, IDC_TREEMAPGRIDCOLOR),
        Route::Notify<&OnSomethingChanged>(COLBN_CHANGED, IDC_TREEMAPHIGHLIGHTCOLOR),
        Route::Notify<&OnColorChangedBlockFolder>(COLBN_CHANGED, IDC_BLOCK_FOLDER_COLOR),
        Route::Notify<&OnColorChangedBlockFile>(COLBN_CHANGED, IDC_BLOCK_FILE_COLOR),
        Route::Notify<&OnColorChangedBlockOutline>(COLBN_CHANGED, IDC_BLOCK_OUTLINE_COLOR),
        Route::Control<&OnSomethingChanged>(CBN_SELCHANGE, IDC_TREEMAPSTYLE),
        Route::Control<&OnSomethingChanged>(BN_CLICKED, IDC_TREEMAPGRID),
        Route::Control<&OnSomethingChanged>(BN_CLICKED, IDC_BLOCK_STYLE),
        Route::Control<&OnSomethingChanged>(EN_CHANGE, IDC_BLOCK_FONT_SIZE),
        Route::Control<&OnSomethingChanged>(EN_CHANGE, IDC_BLOCK_DETAIL_DEPTH),
        Route::Control<&OnPresetChanged>(CBN_SELCHANGE, IDC_TREEMAPPRESET),
        Route::Notify<&OnSomethingChanged>(CXySlider::XYSLIDER_CHANGED, IDC_LIGHTSOURCE),
    };
    return entries;
}
