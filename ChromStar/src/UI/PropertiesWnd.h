// PropertiesWnd.h : 属性窗口类的接口
//

#pragma once

#include "../App/stdafx.h"

class CPropertiesWnd : public CDockablePane
{
public:
    CPropertiesWnd() noexcept;
    virtual ~CPropertiesWnd();

    void AdjustLayout();
    void SetVSDotNetLook(BOOL bSet)
    {
        m_wndPropList.SetVSDotNetLook(bSet);
        m_wndPropList.SetGroupNameFullWidth(bSet);
    }
    
    // 更新属性显示
    void UpdatePeakProperties(int nPeakIndex, double dRetTime, double dArea, double dHeight);
    void UpdateMethodProperties(LPCTSTR lpszMethodName, double dSamplingRate, double dRunTime);
    void ClearProperties();

protected:
    CFont m_fntPropList;
    CComboBox m_wndObjectCombo;
    CMFCPropertyGridCtrl m_wndPropList;

    void InitPropList();
    void SetPropListFont();

    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnExpandAllProperties();
    afx_msg void OnUpdateExpandAllProperties(CCmdUI* pCmdUI);
    afx_msg void OnSortProperties();
    afx_msg void OnUpdateSortProperties(CCmdUI* pCmdUI);
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg void OnSettingChange(UINT uFlags, LPCTSTR lpszSection);
    afx_msg void OnCbnSelendokCombo();

    DECLARE_MESSAGE_MAP()
    
private:
    // 属性组
    CMFCPropertyGridProperty* m_pGroupPeak;
    CMFCPropertyGridProperty* m_pGroupMethod;
    CMFCPropertyGridProperty* m_pGroupSample;
};
