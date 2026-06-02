// ChromStarApp.cpp : 定义应用程序的类行为
//

#include "stdafx.h"
#include "ChromStarApp.h"
#include "../UI/MainFrm.h"
#include "../UI/ChildFrm.h"
#include "../UI/ChromDoc.h"
#include "../UI/ChromatogramView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CChromStarApp

BEGIN_MESSAGE_MAP(CChromStarApp, CWinAppEx)
    ON_COMMAND(ID_APP_ABOUT, &CChromStarApp::OnAppAbout)
    // 基于文件的标准文档命令
    ON_COMMAND(ID_FILE_NEW, &CWinAppEx::OnFileNew)
    ON_COMMAND(ID_FILE_OPEN, &CWinAppEx::OnFileOpen)
    // 标准打印设置命令
    ON_COMMAND(ID_FILE_PRINT_SETUP, &CWinAppEx::OnFilePrintSetup)
END_MESSAGE_MAP()

// CChromStarApp 构造

CChromStarApp::CChromStarApp() noexcept
    : m_gdiplusToken(0)
    , m_nAppLook(0)
    , m_bHiColorIcons(TRUE)
{
    // 支持重新启动管理器
    m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_ALL_ASPECTS;
#ifdef _MANAGED
    // 如果应用程序是使用公共语言运行时支持(/clr)生成的，请:
    //     1) 必须有此附加设置，才能使"重新启动管理器"支持正确工作。
    //     2) 在您的项目中，必须添加对 System.Windows.Forms 的引用才能使用 WPF 控件。
    System::Windows::Forms::Application::SetUnhandledExceptionMode(System::Windows::Forms::UnhandledExceptionMode::ThrowException);
#endif

    // 将所有重要的初始化放在 InitInstance 中
    SetAppID(_T("ChromStar.ChromatographyWorkstation.1.0"));
}

// 唯一的 CChromStarApp 对象

CChromStarApp theApp;

// CChromStarApp 初始化

BOOL CChromStarApp::InitInstance()
{
    // 如果一个运行在 Windows XP 上的应用程序清单指定要
    // 使用 ComCtl32.dll 版本 6 或更高版本来启用可视化方式，
    // 则需要 InitCommonControlsEx()。  否则，将无法创建窗口。
    INITCOMMONCONTROLSEX InitCtrls;
    InitCtrls.dwSize = sizeof(InitCtrls);
    // 将它设置为包括所有要在应用程序中使用的
    // 公共控件类。
    InitCtrls.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&InitCtrls);

    CWinAppEx::InitInstance();

    // 初始化 OLE 库
    if (!AfxOleInit())
    {
        AfxMessageBox(_T("OLE 初始化失败"));
        return FALSE;
    }

    // 初始化 GDI+
    InitializeGDIPlus();

    AfxEnableControlContainer();
    EnableTaskbarInteraction(FALSE);

    // 使用 RichEdit 控件需要 AfxInitRichEdit2()
    // AfxInitRichEdit2();

    // 标准初始化
    SetRegistryKey(_T("ChromStar"));
    LoadStdProfileSettings(10);  // 加载标准 INI 文件选项(包括 MRU)

    InitContextMenuManager();
    InitKeyboardManager();
    InitTooltipManager();

    CMFCToolTipInfo ttParams;
    ttParams.m_bVislManagerTheme = TRUE;
    theApp.GetTooltipManager()->SetTooltipParams(AFX_TOOLTIP_TYPE_ALL,
        RUNTIME_CLASS(CMFCToolTipCtrl), &ttParams);

    // 注册应用程序的文档模板
    CMultiDocTemplate* pDocTemplate;
    pDocTemplate = new CMultiDocTemplate(IDR_ChromStarTYPE,
        RUNTIME_CLASS(CChromDoc),
        RUNTIME_CLASS(CChildFrame),
        RUNTIME_CLASS(CChromatogramView));
    if (!pDocTemplate)
        return FALSE;
    AddDocTemplate(pDocTemplate);

    // 创建主 MDI 框架窗口
    CMainFrame* pMainFrame = new CMainFrame;
    if (!pMainFrame || !pMainFrame->LoadFrame(IDR_MAINFRAME))
    {
        delete pMainFrame;
        return FALSE;
    }
    m_pMainWnd = pMainFrame;

    // 分析标准 shell 命令、DDE、打开文件操作的命令行
    CCommandLineInfo cmdInfo;
    ParseCommandLine(cmdInfo);

    // 仅当未使用 /RegServer、/Register、/Unregserver 或 /Unregister 时分派命令。
    if (!ProcessShellCommand(cmdInfo))
        return FALSE;

    // 主窗口已初始化，因此显示它并对其进行更新
    pMainFrame->ShowWindow(m_nCmdShow);
    pMainFrame->UpdateWindow();

    return TRUE;
}

int CChromStarApp::ExitInstance()
{
    // 关闭 GDI+
    ShutdownGDIPlus();

    AfxOleTerm(FALSE);
    return CWinAppEx::ExitInstance();
}

void CChromStarApp::InitializeGDIPlus()
{
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, NULL);
}

void CChromStarApp::ShutdownGDIPlus()
{
    if (m_gdiplusToken != 0)
    {
        Gdiplus::GdiplusShutdown(m_gdiplusToken);
        m_gdiplusToken = 0;
    }
}

// CChromStarApp 消息处理程序

// 用于应用程序"关于"菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg() noexcept;

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ABOUTBOX };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

// 实现
protected:
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() noexcept : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

// 用于运行对话框的应用程序命令
void CChromStarApp::OnAppAbout()
{
    CAboutDlg aboutDlg;
    aboutDlg.DoModal();
}

// CChromStarApp 自定义加载/保存方法

void CChromStarApp::PreLoadState()
{
    BOOL bNameValid;
    CString strName;
    bNameValid = strName.LoadString(IDS_TOOLBAR_STANDARD);
    ASSERT(bNameValid);
    GetContextMenuManager()->AddMenu(strName, IDR_MAINFRAME);
}

void CChromStarApp::LoadCustomState()
{
    m_nAppLook = theApp.GetInt(_T("ApplicationLook"), ID_VIEW_APPLOOK_VS_2008);
}

void CChromStarApp::SaveCustomState()
{
    WriteInt(_T("ApplicationLook"), m_nAppLook);
}
