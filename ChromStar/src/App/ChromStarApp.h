// ChromStarApp.h : ChromStar 应用程序主类
//

#pragma once

#ifndef __AFXWIN_H__
    #error "在包含此文件之前包含 'stdafx.h'"
#endif

#include "Resource.h"

// CChromStarApp:
// 有关此类的实现，请参阅 ChromStarApp.cpp
//

class CChromStarApp : public CWinAppEx
{
public:
    CChromStarApp() noexcept;

// 重写
public:
    virtual BOOL InitInstance() override;
    virtual int ExitInstance() override;

// 实现
    UINT m_nAppLook;
    BOOL m_bHiColorIcons;

    virtual void PreLoadState() override;
    virtual void LoadCustomState() override;
    virtual void SaveCustomState() override;

    // GDI+ 支持
    ULONG_PTR m_gdiplusToken;

    afx_msg void OnAppAbout();
    DECLARE_MESSAGE_MAP()

private:
    void InitializeGDIPlus();
    void ShutdownGDIPlus();
};

extern CChromStarApp theApp;
