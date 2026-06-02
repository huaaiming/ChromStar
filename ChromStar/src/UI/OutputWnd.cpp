// OutputWnd.cpp : 输出窗口类的实现
//

#include "../App/stdafx.h"
#include "OutputWnd.h"
#include "../App/Resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// COutputWnd

COutputWnd::COutputWnd() noexcept
{
}

COutputWnd::~COutputWnd()
{
}

BEGIN_MESSAGE_MAP(COutputWnd, CDockablePane)
    ON_WM_CREATE()
    ON_WM_SIZE()
END_MESSAGE_MAP()

int COutputWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDockablePane::OnCreate(lpCreateStruct) == -1)
        return -1;

    CRect rectDummy;
    rectDummy.SetRectEmpty();

    // 创建选项卡窗口:
    if (!m_wndTabs.Create(CMFCTabCtrl::STYLE_FLAT, rectDummy, this, 1))
    {
        TRACE0("未能创建输出选项卡窗口\n");
        return -1;
    }

    // 创建输出窗格:
    const DWORD dwStyle = LBS_NOINTEGRALHEIGHT | WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL;

    if (!m_wndOutputBuild.Create(dwStyle, rectDummy, &m_wndTabs, 2) ||
        !m_wndOutputDebug.Create(dwStyle, rectDummy, &m_wndTabs, 3) ||
        !m_wndOutputResult.Create(dwStyle, rectDummy, &m_wndTabs, 4))
    {
        TRACE0("未能创建输出窗口\n");
        return -1;
    }

    UpdateFonts();

    CString strTabName;
    BOOL bNameValid;

    // 将列表窗口附加到选项卡:
    bNameValid = strTabName.LoadString(IDS_BUILD_TAB);
    if (!bNameValid)
        strTabName = _T("采集日志");
    m_wndTabs.AddTab(&m_wndOutputBuild, strTabName, (UINT)0);
    
    bNameValid = strTabName.LoadString(IDS_DEBUG_TAB);
    if (!bNameValid)
        strTabName = _T("调试信息");
    m_wndTabs.AddTab(&m_wndOutputDebug, strTabName, (UINT)1);
    
    bNameValid = strTabName.LoadString(IDS_RESULTS_TAB);
    if (!bNameValid)
        strTabName = _T("分析结果");
    m_wndTabs.AddTab(&m_wndOutputResult, strTabName, (UINT)2);

    // 用一些虚拟文本填充输出选项卡(无需复杂数据)
    FillBuildWindow();
    FillDebugWindow();
    FillResultWindow();

    return 0;
}

void COutputWnd::OnSize(UINT nType, int cx, int cy)
{
    CDockablePane::OnSize(nType, cx, cy);

    // Tab 控件应覆盖整个工作区:
    m_wndTabs.SetWindowPos(nullptr, -1, -1, cx, cy, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
}

void COutputWnd::AdjustHorzScroll(CListBox& wndListBox)
{
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(&afxGlobalData.fontRegular);

    int cxExtentMax = 0;

    for (int i = 0; i < wndListBox.GetCount(); i ++)
    {
        CString strItem;
        wndListBox.GetText(i, strItem);

        cxExtentMax = max(cxExtentMax, (int)dc.GetTextExtent(strItem).cx);
    }

    wndListBox.SetHorizontalExtent(cxExtentMax);
    dc.SelectObject(pOldFont);
}

void COutputWnd::FillBuildWindow()
{
    m_wndOutputBuild.AddString(_T("ChromStar 色谱工作站 v1.0"));
    m_wndOutputBuild.AddString(_T("准备就绪"));
}

void COutputWnd::FillDebugWindow()
{
    m_wndOutputDebug.AddString(_T("调试输出"));
}

void COutputWnd::FillResultWindow()
{
    m_wndOutputResult.AddString(_T("分析结果将显示在此处"));
}

void COutputWnd::UpdateFonts()
{
    m_wndOutputBuild.SetFont(&afxGlobalData.fontRegular);
    m_wndOutputDebug.SetFont(&afxGlobalData.fontRegular);
    m_wndOutputResult.SetFont(&afxGlobalData.fontRegular);
}

void COutputWnd::AddMessage(LPCTSTR lpszMessage, COLORREF clr)
{
    m_wndOutputBuild.AddString(lpszMessage);
    m_wndOutputBuild.SetTopIndex(m_wndOutputBuild.GetCount() - 1);
    AdjustHorzScroll(m_wndOutputBuild);
}

void COutputWnd::AddBuildMessage(LPCTSTR lpszMessage)
{
    m_wndOutputBuild.AddString(lpszMessage);
    m_wndOutputBuild.SetTopIndex(m_wndOutputBuild.GetCount() - 1);
    AdjustHorzScroll(m_wndOutputBuild);
}

void COutputWnd::AddDebugMessage(LPCTSTR lpszMessage)
{
    m_wndOutputDebug.AddString(lpszMessage);
    m_wndOutputDebug.SetTopIndex(m_wndOutputDebug.GetCount() - 1);
    AdjustHorzScroll(m_wndOutputDebug);
}

void COutputWnd::AddResultMessage(LPCTSTR lpszMessage)
{
    m_wndOutputResult.AddString(lpszMessage);
    m_wndOutputResult.SetTopIndex(m_wndOutputResult.GetCount() - 1);
    AdjustHorzScroll(m_wndOutputResult);
}

void COutputWnd::Clear()
{
    m_wndOutputBuild.ResetContent();
    m_wndOutputDebug.ResetContent();
    m_wndOutputResult.ResetContent();
}
