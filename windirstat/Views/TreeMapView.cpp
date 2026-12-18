// WinDirStat - Windows Directory Statistics
// Copyright © WinDirStat Team
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Distributed WITHOUT ANY WARRANTY; see LICENSE.md for details.

#include "pch.h"
#include "TreeMapView.h"

void CTreeMapView::DrawEmptyPlaceholder(CDC* pDC, const CRect& rect)
{
    CTreeMap::Options options = COptions::TreeMapOptions;
    options.showExtensions = false;
    options.showFolderFrames = false;
    const bool dark = DarkMode::IsDarkModeActive();
    if (!dark)
    {
        options.brightness = CColorSpace::GraphPaletteBrightness;
        options.ambientLight = 1.0;
    }

    struct Tile { int x, y, w, h, shade; };
    static constexpr std::array tiles = {
        Tile{  0,  0, 25, 58, 58 }, Tile{ 25,  0, 13, 34, 72 }, Tile{ 25, 34, 13, 24, 48 },
        Tile{  0, 58, 18, 42, 76 }, Tile{ 18, 58, 20, 25, 54 }, Tile{ 18, 83, 20, 17, 88 },
        Tile{ 38,  0, 28, 44, 66 }, Tile{ 38, 44, 14, 31, 82 }, Tile{ 52, 44, 14, 31, 52 },
        Tile{ 38, 75, 28, 25, 92 }, Tile{ 66,  0, 19, 62, 60 }, Tile{ 85,  0, 15, 38, 78 },
        Tile{ 66, 62, 16, 38, 50 }, Tile{ 82, 38, 18, 36, 86 }, Tile{ 82, 74, 18, 26, 68 },
    };

    const int width = rect.Width();
    const int height = rect.Height();
    for (const auto& [x, y, w, h, shade] : tiles)
    {
        const CRect tile(rect.left + width * x / 100, rect.top + height * y / 100,
            rect.left + width * (x + w) / 100, rect.top + height * (y + h) / 100);

        if (tile.IsEmpty()) continue;
        const int tileShade = dark ? shade : 255 - shade / 2;
        m_treeMap.DrawColorPreview(pDC->Handle(), tile, RGB(tileShade, tileShade, tileShade), &options);
    }
}

bool CTreeMapView::CreateRenderBitmap(CDC* pDC, const CSize size)
{
    // A top-down DIB lets the treemap renderer write directly into the cached frame.
    const BITMAPINFO bitmapInfo{ .bmiHeader = { .biSize = sizeof(BITMAPINFOHEADER),
        .biWidth = size.cx, .biHeight = -size.cy, .biPlanes = 1,
        .biBitCount = 32, .biCompression = BI_RGB } };
    void* bits = nullptr;
    if (CBitmap bitmap{ CreateDIBSection(pDC->Handle(), &bitmapInfo, DIB_RGB_COLORS, &bits, nullptr, 0) }; bitmap)
    {
        m_bitmap = std::move(bitmap);
        return true;
    }
    return CGraphView::CreateRenderBitmap(pDC, size);
}

void CTreeMapView::RenderVisualization(CDC* pDC, CRect rect, CDC* previewDc)
{
    const auto* model = CWinDirStatModel::Get();
    if (model->IsZoomed()) DrawZoomFrame(pDC, rect);
    m_layoutOrigin = rect.TopLeft();
    m_treeMap.DrawTreeMap(pDC->Handle(), rect, model->GetZoomItem(),
        &COptions::TreeMapOptions, previewDc != nullptr ? previewDc->Handle() : nullptr);
}

void CTreeMapView::DrawZoomFrame(CDC* pdc, CRect& rc) const
{
    const COLORREF color = CWinDirStatModel::Get()->GetZoomColor();
    pdc->FillSolidRect(CRect(rc.left, rc.top, rc.right, rc.top + ZoomFrameWidth), color);
    pdc->FillSolidRect(CRect(rc.left, rc.bottom - ZoomFrameWidth, rc.right, rc.bottom), color);
    pdc->FillSolidRect(CRect(rc.left, rc.top, rc.left + ZoomFrameWidth, rc.bottom), color);
    pdc->FillSolidRect(CRect(rc.right - ZoomFrameWidth, rc.top, rc.right, rc.bottom), color);

    rc.Deflate(ZoomFrameWidth, ZoomFrameWidth);
}

void CTreeMapView::DrawHighlightExtension(CDC* pdc)
{
    CWaitCursor wc;

    const CPoint offset = CWinDirStatModel::Get()->IsZoomed() ? CPoint(ZoomFrameWidth, ZoomFrameWidth) : CPoint();
    const bool folderBlock = COptions::FolderBlockStyle;
    TEXTMETRIC tm{};
    GdiObjectSelection selectFont(pdc->Handle(),
        folderBlock ? CTreeMap::GetBlockLabelFont(COptions::BlockLabelFontPercent) : GetAppFont());
    if (folderBlock)
    {
        GetTextMetricsW(pdc->Handle(), &tm);
        SetBkMode(pdc->Handle(), TRANSPARENT);
    }

    for (const CTreeMap::VisibleItem& visible : m_treeMap.GetVisibleItems())
    {
        if (!IsExtensionHighlighted(visible.item)) continue;

        const CRect rect = visible.rectangle + offset;
        if (folderBlock && rect.Width() > 1 && rect.Height() > 1)
        {
            const COLORREF extColor = visible.item->TmiGetGraphColor() & 0x00FFFFFFu;
            const CRect fillRect(rect.left, rect.top, rect.right - 1, rect.bottom - 1);
            pdc->FillSolidRect(fillRect, extColor);

            if (rect.Width() >= 32 && rect.Height() >= tm.tmHeight * 2 + 2)
            {
                const int lum = (GetRValue(extColor) * 299 + GetGValue(extColor) * 587 + GetBValue(extColor) * 114) / 1000;
                SetTextColor(pdc->Handle(), lum >= 140 ? RGB(20, 20, 20) : RGB(242, 242, 242));
                CRect textRect(rect.left + 2, rect.top + 1, rect.right - 3, rect.bottom - 2);
                const std::wstring text = std::wstring(visible.item->GetNameView(true))
                    + L"\n" + FormatBytes(visible.item->TmiGetSize());
                CRect measure = textRect;
                const int h = DrawTextW(pdc->Handle(), text.data(), static_cast<int>(text.size()), &measure,
                    DT_CENTER | DT_CALCRECT | DT_NOPREFIX);
                if (h < textRect.Height()) textRect.top += (textRect.Height() - h) / 2;
                DrawTextW(pdc->Handle(), text.data(), static_cast<int>(text.size()), &textRect,
                    DT_CENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }
        RenderHighlightRectangle(pdc, rect);
    }
}

void CTreeMapView::DrawHover(CDC* pdc)
{
    HighlightSelectedItem(pdc, GetDisplayItem(m_hoverItem), false, true);
}

void CTreeMapView::DrawSelection(CDC* pdc)
{
    auto* model = CWinDirStatModel::Get();
    const CItem* zoom = model->GetZoomItem();
    const auto selectedItems = model->GetSelectedItemsView();
    for (const CItem* item : selectedItems)
    {
        // Only highlight descendants of the current zoom root.
        if (zoom->IsAncestorOf(item)) HighlightSelectedItem(pdc, GetDisplayItem(item), selectedItems.size() == 1);
    }
}

// Expand a single selection around its tile. Multiple selections stay inside their tiles.
void CTreeMapView::HighlightSelectedItem(CDC* pdc, const CItem* item, const bool single,
    const bool hover) const
{
    CRect rc;
    if (!m_treeMap.TryGetItemRectangle(item, rc)) return;

    // Offset the display rectangle if zoomed
    if (CWinDirStatModel::Get()->IsZoomed())
    {
        rc.Offset(ZoomFrameWidth, ZoomFrameWidth);
    }

    if (single)
    {
        const CRect rcClient = GetClientRect();
        if (m_treeMap.GetOptions().grid)
        {
            rc.right++;
            rc.bottom++;
        }

        if (rcClient.left < rc.left) rc.left--;
        if (rcClient.top < rc.top) rc.top--;
        if (rc.right < rcClient.right) rc.right++;
        if (rc.bottom < rcClient.bottom) rc.bottom++;
    }

    RenderHighlightRectangle(pdc, rc, hover);
}

CItem* CTreeMapView::FindItemAtPoint(CPoint point)
{
    // Offset the click point if zoomed
    const auto* model = CWinDirStatModel::Get();
    if (!model->IsRootDone())
    {
        std::scoped_lock lock(m_liveFrameMutex);
        if (!m_liveFrameAvailable || m_liveReadyVisibleItems.empty()) return nullptr;
        CItem* bestItem = nullptr;
        int bestDepth = -1;
        for (const auto& entry : m_liveReadyVisibleItems)
        {
            if (entry.depth > bestDepth && entry.rectangle.Contains(point))
            {
                bestItem = entry.item;
                bestDepth = entry.depth;
            }
        }
        return bestItem;
    }
    if (model->IsZoomed()) point.Offset(-ZoomFrameWidth, -ZoomFrameWidth);
    return m_treeMap.FindItemByPoint(model->GetZoomItem(), point);
}

bool CTreeMapView::HasValidLayout() const
{
    const auto* model = CWinDirStatModel::Get();
    if (!model->IsRootDone())
    {
        return m_liveFrameAvailable;
    }
    return m_treeMap.HasValidLayout(model->GetZoomItem());
}

void CTreeMapView::ClearVisualizationLayout()
{
    m_treeMap.ClearLayout();
}

void CTreeMapView::OnRenderCacheTrimmed()
{
    StopLiveRender();
    m_treeMap.TrimMemory();
}

CTreeMapView::~CTreeMapView()
{
    StopLiveRender();
}

void CTreeMapView::OnSuspending()
{
    StopLiveRender();
}

void CTreeMapView::OnViewEmptied()
{
    StopLiveRender();
}

void CTreeMapView::OnBeforeSizeChanged()
{
    StopLiveRender();
}

void CTreeMapView::OnLiveRenderFinished()
{
    StopLiveRender();
}

void CTreeMapView::OnDetailDepthChanged()
{
    m_lastLiveProgressPos = 0;
    m_lastLiveTriggerTick = 0;
    CGraphView::OnDetailDepthChanged();
}

void CTreeMapView::StopLiveRender()
{
    ClearHover();
    m_liveCancel.store(true, std::memory_order_relaxed);
    if (m_liveThread.joinable()) m_liveThread.join();
    m_liveBusy.store(false, std::memory_order_relaxed);

    std::scoped_lock lock(m_liveFrameMutex);
    m_liveReadyBits.clear();
    m_liveReadyBits.shrink_to_fit();
    m_liveReadyLabels.clear();
    m_liveReadyLabels.shrink_to_fit();
    m_liveReadyVisibleItems.clear();
    m_liveReadyVisibleItems.shrink_to_fit();
    m_liveReadySize = { 0, 0 };
    m_liveFrameAvailable = false;
    m_lastLiveProgressPos = 0;
}

void CTreeMapView::RequestLiveRender()
{
    if (!COptions::LiveVisualizationWhileScanning) return;
    if (m_drawingSuspended || !IsWindowVisible()) return;

    const auto* model = CWinDirStatModel::Get();
    if (model == nullptr || !model->HasRootItem() || model->IsRootDone()) return;

    CItem* const root = model->GetZoomItem();
    if (root == nullptr) return;

    const CRect clientRect = GetClientRect();
    const CSize size = clientRect.Size();
    if (size.cx <= 0 || size.cy <= 0) return;

    const ULONGLONG now = GetTickCount64();
    constexpr ULONGLONG liveThrottleMs = 250;
    if (now - m_lastLiveTriggerTick < liveThrottleMs) return;
    if (m_liveBusy.load(std::memory_order_acquire)) return;

    const ULONGLONG progressPos = root->GetProgressPos();
    if (progressPos == 0 || progressPos == m_lastLiveProgressPos) return;

    // Fill 100% of the available canvas dynamically with currently scanned data.
    constexpr ULONGLONG remainingWeight = 0;

    if (m_liveThread.joinable()) m_liveThread.join();

    m_lastLiveTriggerTick = now;
    m_lastLiveProgressPos = progressPos;
    m_liveCancel.store(false, std::memory_order_relaxed);
    m_liveBusy.store(true, std::memory_order_release);

    const CTreeMap::Options options = COptions::TreeMapOptions;
    const COLORREF backgroundColor = GetBackgroundColor();
    const bool folderBlockStyle = COptions::FolderBlockStyle;
    const int detailDepth = COptions::TreeMapDetailDepth;
    const bool darkMode = DarkMode::IsDarkModeActive();
    const CTreeMap::BlockThemeColors themeColors = CTreeMap::GetBlockThemeColors(darkMode);
    const HWND hwnd = Handle();
    int headerHeight = 14;
    if (hwnd != nullptr)
    {
        if (HDC hdc = ::GetDC(hwnd); hdc != nullptr)
        {
            GdiObjectSelection selectFont(hdc, CTreeMap::GetBlockLabelFont(COptions::BlockLabelFontPercent));
            TEXTMETRIC tm{};
            if (GetTextMetricsW(hdc, &tm)) headerHeight = tm.tmHeight + 2;
            ::ReleaseDC(hwnd, hdc);
        }
    }

    m_liveThread = std::jthread([this, root, size, options, remainingWeight, backgroundColor,
        folderBlockStyle, detailDepth, darkMode, themeColors, headerHeight, hwnd]
    {
        std::vector<COLORREF> bits;
        std::vector<CTreeMap::LiveLabel> labels;
        std::vector<CTreeMap::VisibleItem> visibleItems;
        const bool rendered = CTreeMap::RenderLiveScanBuffer(
            bits, labels, visibleItems, size, root, options, remainingWeight, backgroundColor,
            folderBlockStyle, detailDepth, darkMode, themeColors, headerHeight, m_liveCancel);

        if (rendered && !m_liveCancel.load(std::memory_order_relaxed))
        {
            {
                std::scoped_lock lock(m_liveFrameMutex);
                m_liveReadyBits = std::move(bits);
                m_liveReadyLabels = std::move(labels);
                m_liveReadyVisibleItems = std::move(visibleItems);
                m_liveReadySize = size;
                m_liveFrameAvailable = true;
            }
            if (hwnd != nullptr && ::IsWindow(hwnd))
            {
                ::InvalidateRect(hwnd, nullptr, FALSE);
            }
        }
        m_liveBusy.store(false, std::memory_order_release);
    });
}

bool CTreeMapView::DrawLiveScanView(CDC* pDC)
{
    std::scoped_lock lock(m_liveFrameMutex);
    if (!m_liveFrameAvailable || m_liveReadyBits.empty()
        || m_liveReadySize.cx <= 0 || m_liveReadySize.cy <= 0)
    {
        return false;
    }

    const CRect clientRect = GetClientRect();
    if (clientRect.IsEmpty()) return true;

    const BITMAPINFO bitmapInfo{
        .bmiHeader = {
            .biSize = sizeof(BITMAPINFOHEADER),
            .biWidth = m_liveReadySize.cx,
            .biHeight = -m_liveReadySize.cy,
            .biPlanes = 1,
            .biBitCount = 32,
            .biCompression = BI_RGB,
        }
    };

    CBufferedDC frameDc(*pDC, this);
    ::SetStretchBltMode(frameDc.Handle(), COLORONCOLOR);
    ::StretchDIBits(
        frameDc.Handle(),
        clientRect.left, clientRect.top, clientRect.Width(), clientRect.Height(),
        0, 0, m_liveReadySize.cx, m_liveReadySize.cy,
        m_liveReadyBits.data(), &bitmapInfo, DIB_RGB_COLORS, SRCCOPY);

    if (!m_liveReadyLabels.empty() && clientRect.Size() == m_liveReadySize)
    {
        const CTreeMap::BlockThemeColors theme = CTreeMap::GetBlockThemeColors(DarkMode::IsDarkModeActive());
        GdiObjectSelection selectFont(frameDc.Handle(), CTreeMap::GetBlockLabelFont(COptions::BlockLabelFontPercent));
        SetBkMode(frameDc.Handle(), TRANSPARENT);
        SetTextColor(frameDc.Handle(), theme.textColor);
        const CPoint offset = clientRect.TopLeft();
        for (const auto& lbl : m_liveReadyLabels)
        {
            CRect textRect = lbl.rect + offset;
            if (lbl.isHeader)
            {
                DrawTextW(frameDc.Handle(), lbl.text.data(), static_cast<int>(lbl.text.size()), &textRect,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
            else
            {
                CRect measure = textRect;
                const int h = DrawTextW(frameDc.Handle(), lbl.text.data(), static_cast<int>(lbl.text.size()), &measure,
                    DT_CENTER | DT_CALCRECT | DT_NOPREFIX);
                if (h < textRect.Height())
                {
                    textRect.top += (textRect.Height() - h) / 2;
                }
                DrawTextW(frameDc.Handle(), lbl.text.data(), static_cast<int>(lbl.text.size()), &textRect,
                    DT_CENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }
    }

    if (m_hoverItem != nullptr && clientRect.Size() == m_liveReadySize)
    {
        const CPoint offset = clientRect.TopLeft();
        for (const auto& entry : m_liveReadyVisibleItems)
        {
            if (entry.item == m_hoverItem)
            {
                RenderHighlightRectangle(&frameDc, entry.rectangle + offset, true);
                break;
            }
        }
    }
    return true;
}

CRect CTreeMapView::GetTransitionRect(const CItem* item) const
{
    CRect rect;
    return m_treeMap.TryGetItemRectangle(item, rect) ? rect + m_layoutOrigin : rect;
}

void CTreeMapView::DrillDown(CItem* item)
{
    auto* model = CWinDirStatModel::Get();
    if (!model->IsRootDone())
    {
        CGraphView::DrillDown(item);
        OnDetailDepthChanged();
        return;
    }
    if (item != model->GetZoomItem())
    {
        NotifyOtherPanes(MODEL_CHANGE_SELECTION_ACTION, item);
        GetMainWindow()->SendMessage(WM_COMMAND, ID_TREEMAP_ZOOMIN);
    }
}
