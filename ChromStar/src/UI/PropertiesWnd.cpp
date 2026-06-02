// PropertiesWnd.cpp : 属性窗口类的实现
//

#include "../App/stdafx.h"
#include "PropertiesWnd.h"
#include "../App/Resource.h"
#include "../App/ChromStarApp.h"
#include "MainFrm.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CPropertiesWnd

CPropertiesWnd::CPropertiesWnd() noexcept
    : m_pGroupPeak(nullptr)
    , m_pGroupMethod(nullptr)
    , m_pGroupSample(nullptr)
{
}

CPropertiesWnd::~CPropertiesWnd()
{
}

BEGIN_MESSAGE_MAP(CPropertiesWnd, CDockablePane)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_COMMAND(ID_EXPAND_ALL, OnExpandAllProperties)
    ON_UPDATE_COMMAND_UI(ID_EXPAND_ALL, OnUpdateExpandAllProperties)
    ON_COMMAND(ID_SORTPROPERTIES, OnSortProperties)
    ON_UPDATE_COMMAND_UI(ID_SORTPROPERTIES, OnUpdateSortProperties)
    ON_WM_SETFOCUS()
    ON_WM_SETTINGCHANGE()
    ON_CBN_SELENDOK(1, OnCbnSelendokCombo)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPropertiesWnd 消息处理程序

void CPropertiesWnd::AdjustLayout()
{
    if (GetSafeHwnd() == nullptr || (AfxGetMainWnd() != nullptr && AfxGetMainWnd()->IsIconic()))
    {
        return;
    }

    CRect rectClient;
    GetClientRect(rectClient);

    int cyCombo = 0;
    if (m_wndObjectCombo.GetSafeHwnd() != nullptr)
    {
        CRect rectCombo;
        m_wndObjectCombo.GetWindowRect(&rectCombo);
        cyCombo = rectCombo.Height();
        m_wndObjectCombo.SetWindowPos(nullptr, rectClient.left, rectClient.top, rectClient.Width(), 200, SWP_NOACTIVATE | SWP_NOZORDER);
    }

    m_wndPropList.SetWindowPos(nullptr, rectClient.left, rectClient.top + cyCombo, rectClient.Width(), rectClient.Height() - cyCombo, SWP_NOACTIVATE | SWP_NOZORDER);
}

int CPropertiesWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDockablePane::OnCreate(lpCreateStruct) == -1)
        return -1;

    CRect rectDummy;
    rectDummy.SetRectEmpty();

    // 创建下拉框:
    const DWORD dwViewStyle = WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_BORDER | CBS_SORT | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

    if (!m_wndObjectCombo.Create(dwViewStyle, rectDummy, this, 1))
    {
        TRACE0("未能创建属性组合框 \n");
        return -1;
    }

    m_wndObjectCombo.AddString(_T("峰信息"));
    m_wndObjectCombo.AddString(_T("方法参数"));
    m_wndObjectCombo.AddString(_T("样品信息"));
    m_wndObjectCombo.SetCurSel(0);

    if (!m_wndPropList.Create(WS_VISIBLE | WS_CHILD, rectDummy, this, 2))
    {
        TRACE0("未能创建属性网格 \n");
        return -1;
    }

    InitPropList();

    AdjustLayout();
    return 0;
}

void CPropertiesWnd::OnSize(UINT nType, int cx, int cy)
{
    CDockablePane::OnSize(nType, cx, cy);
    AdjustLayout();
}

void CPropertiesWnd::OnExpandAllProperties()
{
    m_wndPropList.ExpandAll();
}

void CPropertiesWnd::OnUpdateExpandAllProperties(CCmdUI* /* pCmdUI */)
{
}

void CPropertiesWnd::OnSortProperties()
{
    m_wndPropList.SetAlphabeticMode(!m_wndPropList.IsAlphabeticMode());
}

void CPropertiesWnd::OnUpdateSortProperties(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(m_wndPropList.IsAlphabeticMode());
}

void CPropertiesWnd::InitPropList()
{
    SetPropListFont();

    m_wndPropList.EnableHeaderCtrl(FALSE);
    m_wndPropList.EnableDescriptionArea();
    m_wndPropList.SetVSDotNetLook();
    m_wndPropList.MarkModifiedProperties();

    // 峰信息组
    m_pGroupPeak = new CMFCPropertyGridProperty(_T("峰信息"));

    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("峰编号"), (_variant_t)_T(""), _T("当前选中的峰编号")));
    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("保留时间"), (_variant_t)0.0, _T("峰的保留时间（分钟）")));
    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("峰面积"), (_variant_t)0.0, _T("峰的积分面积")));
    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("峰高"), (_variant_t)0.0, _T("峰的高度")));
    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("峰宽"), (_variant_t)0.0, _T("峰的半高宽（分钟）")));
    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("面积百分比"), (_variant_t)0.0, _T("峰面积占总面积的百分比")));
    m_pGroupPeak->AddSubItem(new CMFCPropertyGridProperty(_T("化合物名称"), (_variant_t)_T(""), _T("已识别的化合物名称")));

    m_wndPropList.AddProperty(m_pGroupPeak);

    // 方法参数组
    m_pGroupMethod = new CMFCPropertyGridProperty(_T("方法参数"));

    m_pGroupMethod->AddSubItem(new CMFCPropertyGridProperty(_T("方法名称"), (_variant_t)_T("默认方法"), _T("当前分析方法的名称")));
    m_pGroupMethod->AddSubItem(new CMFCPropertyGridProperty(_T("采样率"), (_variant_t)10.0, _T("数据采集速率（Hz）")));
    m_pGroupMethod->AddSubItem(new CMFCPropertyGridProperty(_T("运行时间"), (_variant_t)30.0, _T("分析运行时间（分钟）")));
    
    CMFCPropertyGridProperty* pIntegration = new CMFCPropertyGridProperty(_T("积分参数"), 0, TRUE);
    pIntegration->AddSubItem(new CMFCPropertyGridProperty(_T("斜率灵敏度"), (_variant_t)0.001, _T("峰检测的斜率灵敏度")));
    pIntegration->AddSubItem(new CMFCPropertyGridProperty(_T("最小峰宽"), (_variant_t)0.1, _T("最小峰宽度（分钟）")));
    pIntegration->AddSubItem(new CMFCPropertyGridProperty(_T("最小峰高"), (_variant_t)0.01, _T("最小峰高度")));
    pIntegration->AddSubItem(new CMFCPropertyGridProperty(_T("最小面积"), (_variant_t)0.1, _T("最小峰面积")));
    m_pGroupMethod->AddSubItem(pIntegration);

    m_wndPropList.AddProperty(m_pGroupMethod);

    // 样品信息组
    m_pGroupSample = new CMFCPropertyGridProperty(_T("样品信息"));

    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("样品名称"), (_variant_t)_T(""), _T("样品名称")));
    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("样品ID"), (_variant_t)_T(""), _T("样品唯一标识符")));
    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("进样体积"), (_variant_t)1.0, _T("进样体积（µL）")));
    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("稀释因子"), (_variant_t)1.0, _T("样品稀释因子")));
    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("样品瓶号"), (_variant_t)(long)1, _T("自动进样器中的样品瓶位置")));
    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("操作员"), (_variant_t)_T(""), _T("操作员姓名")));
    
    // 日期时间
    COleDateTime dateTime = COleDateTime::GetCurrentTime();
    m_pGroupSample->AddSubItem(new CMFCPropertyGridProperty(_T("分析日期"), dateTime, _T("分析日期和时间")));

    m_wndPropList.AddProperty(m_pGroupSample);

    m_wndPropList.ExpandAll();
}

void CPropertiesWnd::OnSetFocus(CWnd* pOldWnd)
{
    CDockablePane::OnSetFocus(pOldWnd);
    m_wndPropList.SetFocus();
}

void CPropertiesWnd::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
    CDockablePane::OnSettingChange(uFlags, lpszSection);
    SetPropListFont();
}

void CPropertiesWnd::SetPropListFont()
{
    ::DeleteObject(m_fntPropList.Detach());

    LOGFONT lf;
    afxGlobalData.fontRegular.GetLogFont(&lf);

    NONCLIENTMETRICS info;
    info.cbSize = sizeof(info);

    afxGlobalData.GetNonClientMetrics(info);

    lf.lfHeight = info.lfMenuFont.lfHeight;
    lf.lfWeight = info.lfMenuFont.lfWeight;
    lf.lfItalic = info.lfMenuFont.lfItalic;

    m_fntPropList.CreateFontIndirect(&lf);

    m_wndPropList.SetFont(&m_fntPropList);
    m_wndObjectCombo.SetFont(&m_fntPropList);
}

void CPropertiesWnd::OnCbnSelendokCombo()
{
    // 根据选择显示不同的属性组
    int nSel = m_wndObjectCombo.GetCurSel();
    
    m_pGroupPeak->Show(nSel == 0);
    m_pGroupMethod->Show(nSel == 1);
    m_pGroupSample->Show(nSel == 2);
    
    m_wndPropList.AdjustLayout();
}

void CPropertiesWnd::UpdatePeakProperties(int nPeakIndex, double dRetTime, double dArea, double dHeight)
{
    if (!m_pGroupPeak)
        return;
    
    CString strPeakNum;
    strPeakNum.Format(_T("%d"), nPeakIndex);
    
    m_pGroupPeak->GetSubItem(0)->SetValue((_variant_t)(LPCTSTR)strPeakNum);
    m_pGroupPeak->GetSubItem(1)->SetValue((_variant_t)dRetTime);
    m_pGroupPeak->GetSubItem(2)->SetValue((_variant_t)dArea);
    m_pGroupPeak->GetSubItem(3)->SetValue((_variant_t)dHeight);
}

void CPropertiesWnd::UpdateMethodProperties(LPCTSTR lpszMethodName, double dSamplingRate, double dRunTime)
{
    if (!m_pGroupMethod)
        return;
    
    m_pGroupMethod->GetSubItem(0)->SetValue((_variant_t)lpszMethodName);
    m_pGroupMethod->GetSubItem(1)->SetValue((_variant_t)dSamplingRate);
    m_pGroupMethod->GetSubItem(2)->SetValue((_variant_t)dRunTime);
}

void CPropertiesWnd::ClearProperties()
{
    if (m_pGroupPeak)
    {
        m_pGroupPeak->GetSubItem(0)->SetValue((_variant_t)_T(""));
        m_pGroupPeak->GetSubItem(1)->SetValue((_variant_t)0.0);
        m_pGroupPeak->GetSubItem(2)->SetValue((_variant_t)0.0);
        m_pGroupPeak->GetSubItem(3)->SetValue((_variant_t)0.0);
    }
}
