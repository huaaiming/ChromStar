// MainFrm.h : CMainFrame 类的接口
//

#pragma once

#include "../App/stdafx.h"

class COutputWnd;
class CPropertiesWnd;

class CMainFrame : public CMDIFrameWndEx
{
    DECLARE_DYNAMIC(CMainFrame)
public:
    CMainFrame() noexcept;

// 特性
public:

// 操作
public:
    // 状态栏更新
    void SetStatusText(LPCTSTR lpszText);
    void SetStatusTime(LPCTSTR lpszText);
    void SetStatusProgress(int nProgress);

    // 获取停靠窗口
    COutputWnd* GetOutputWnd() { return m_pwndOutput; }

// 重写
public:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;
    virtual BOOL LoadFrame(UINT nIDResource, DWORD dwDefaultStyle = WS_OVERLAPPEDWINDOW | FWS_ADDTOTITLE, CWnd* pParentWnd = nullptr, CCreateContext* pContext = nullptr) override;

// 实现
public:
    virtual ~CMainFrame();
#ifdef _DEBUG
    virtual void AssertValid() const override;
    virtual void Dump(CDumpContext& dc) const override;
#endif

protected:  // 控件条嵌入成员
    CMFCMenuBar       m_wndMenuBar;
    CMFCToolBar       m_wndToolBar;
    CMFCStatusBar     m_wndStatusBar;
    CMFCToolBarImages m_UserImages;
    
    // 停靠窗口
    COutputWnd*       m_pwndOutput;
    CPropertiesWnd*   m_pwndProperties;

// 生成的消息映射函数
protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnWindowManager();
    afx_msg void OnViewCustomize();
    afx_msg LRESULT OnToolbarCreateNew(WPARAM wp, LPARAM lp);
    afx_msg void OnApplicationLook(UINT id);
    afx_msg void OnUpdateApplicationLook(CCmdUI* pCmdUI);
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    
    // 采集命令处理
    afx_msg void OnAcquisitionStart();
    afx_msg void OnAcquisitionStop();
    afx_msg void OnUpdateAcquisitionStart(CCmdUI* pCmdUI);
    afx_msg void OnUpdateAcquisitionStop(CCmdUI* pCmdUI);
    
    // 分析命令处理
    afx_msg void OnAnalysisIntegrate();
    afx_msg void OnAnalysisBaseline();
    
    // 视图命令处理
    afx_msg void OnViewZoomIn();
    afx_msg void OnViewZoomOut();
    afx_msg void OnViewZoomFit();
    
    DECLARE_MESSAGE_MAP()

    BOOL CreateDockingWindows();
    void SetDockingWindowIcons(BOOL bHiColorIcons);

private:
    BOOL m_bAcquisitionRunning;
};
