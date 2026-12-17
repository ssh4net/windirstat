// WinDirStat - Windows Directory Statistics
// Copyright © WinDirStat Team
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Distributed WITHOUT ANY WARRANTY; see LICENSE.md for details.

#pragma once

#include "pch.h"
#include "GraphView.h"
#include "TreeMap.h"

class CWinDirStatModel;
class CItem;

//
// CTreeMapView. The treemap window.
//
class CTreeMapView final : public CGraphView
{
public:
    CTreeMapView() = default;

    ~CTreeMapView() override;

    const wchar_t* GetWindowClassName() const override
    {
        return L"WinDirStatTreeMapClass";
    }
    void DrawEmptyPlaceholder(CDC* pDC, const CRect& rect) override;
    bool CreateRenderBitmap(CDC* pDC, CSize size) override;
    void RenderVisualization(CDC* pDC, CRect rect, CDC* previewDc) override;

    void DrawZoomFrame(CDC* pdc, CRect& rc) const;
    void DrawHighlightExtension(CDC* pdc) override;
    void DrawSelection(CDC* pdc) override;
    void DrawHover(CDC* pdc) override;

    void HighlightSelectedItem(CDC* pdc, const CItem* item, bool single, bool hover = false) const;
    CItem* FindItemAtPoint(CPoint point) override;
    bool HasValidLayout() const override;
    void ClearVisualizationLayout() override;
    void OnRenderCacheTrimmed() override;
    void OnSuspending() override;
    void OnViewEmptied() override;
    void OnBeforeSizeChanged() override;
    void RequestLiveRender() override;
    void OnDetailDepthChanged() override;
    bool DrawLiveScanView(CDC* pDC) override;
    void OnLiveRenderFinished() override;
    void DrillDown(CItem* item) override;
    CRect GetTransitionRect(const CItem* item) const override;

    static constexpr int ZoomFrameWidth = 4;
    CPoint m_layoutOrigin{ 0, 0 };

    CTreeMap m_treeMap;               // Treemap generator

private:
    void StopLiveRender();

    std::jthread m_liveThread;
    std::atomic<bool> m_liveCancel{ false };
    std::atomic<bool> m_liveBusy{ false };
    std::mutex m_liveFrameMutex;
    std::vector<COLORREF> m_liveReadyBits;
    std::vector<CTreeMap::LiveLabel> m_liveReadyLabels;
    std::vector<CTreeMap::VisibleItem> m_liveReadyVisibleItems;
    CSize m_liveReadySize{ 0, 0 };
    bool m_liveFrameAvailable = false;
    ULONGLONG m_lastLiveProgressPos = 0;
    ULONGLONG m_lastLiveTriggerTick = 0;
};
