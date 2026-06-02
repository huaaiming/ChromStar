// OutputWnd.h : 输出窗口类的接口
//

#pragma once

#include "../App/stdafx.h"

class COutputWnd : public CDockablePane
{
public:
    COutputWnd() noexcept;
    virtual ~COutputWnd();

    void UpdateFonts();
    
    // 输出方法
    void AddMessage(LPCTSTR lpszMessage, COLORREF clr = RGB(0, 0, 0));
    void AddBuildMessage(LPCTSTR lpszMessage);
    void AddDebugMessage(LPCTSTR lpszMessage);
    void AddResultMessage(LPCTSTR lpszMessage);
    void Clear();

protected:
    CMFCTabCtrl m_wndTabs;
    CListBox m_wndOutputBuild;
    CListBox m_wndOutputDebug;
    CListBox m_wndOutputResult;

protected:
    void FillBuildWindow();
    void FillDebugWindow();
    void FillResultWindow();

    void AdjustHorzScroll(CListBox& wndListBox);

    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);

    DECLARE_MESSAGE_MAP()
};

// 字符串资源ID
#define IDS_BUILD_TAB       320
#define IDS_DEBUG_TAB       321
#define IDS_RESULTS_TAB     322
#define IDS_OUTPUT_WND      323
#define IDS_PROPERTIES_WND  324
