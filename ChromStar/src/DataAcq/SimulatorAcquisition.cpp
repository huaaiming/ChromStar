// SimulatorAcquisition.cpp : 模拟采集器实现
//

#include "../App/stdafx.h"
#include "SimulatorAcquisition.h"
#include <random>

CSimulatorAcquisition::CSimulatorAcquisition()
    : m_bInitialized(FALSE)
    , m_eState(EAcqState::Idle)
    , m_pCallback(nullptr)
    , m_pThread(nullptr)
    , m_bStopRequested(FALSE)
    , m_bPaused(FALSE)
    , m_dElapsedTime(0)
    , m_dwDataPoints(0)
    , m_dwStartTime(0)
    , m_nPeakCount(5)
    , m_dNoiseLevel(0.5)
    , m_dBaselineDrift(0.1)
{
}

CSimulatorAcquisition::~CSimulatorAcquisition()
{
    Shutdown();
}

BOOL CSimulatorAcquisition::Initialize()
{
    if (m_bInitialized)
        return TRUE;
    
    // 生成模拟峰
    m_simPeaks.clear();
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> disTime(2.0, 25.0);
    std::uniform_real_distribution<> disWidth(0.2, 0.8);
    std::uniform_real_distribution<> disHeight(10.0, 100.0);
    
    for (int i = 0; i < m_nPeakCount; i++)
    {
        SimPeak peak;
        peak.dCenter = disTime(gen);
        peak.dWidth = disWidth(gen);
        peak.dHeight = disHeight(gen);
        m_simPeaks.push_back(peak);
    }
    
    // 按保留时间排序
    std::sort(m_simPeaks.begin(), m_simPeaks.end(),
        [](const SimPeak& a, const SimPeak& b) { return a.dCenter < b.dCenter; });
    
    m_bInitialized = TRUE;
    m_eState = EAcqState::Ready;
    
    return TRUE;
}

void CSimulatorAcquisition::Shutdown()
{
    Stop();
    m_bInitialized = FALSE;
    m_eState = EAcqState::Idle;
}

void CSimulatorAcquisition::SetParams(const CAcquisitionParams& params)
{
    CSingleLock lock(&m_cs, TRUE);
    m_params = params;
}

BOOL CSimulatorAcquisition::Start()
{
    if (!m_bInitialized)
    {
        m_strLastError = _T("设备未初始化");
        return FALSE;
    }
    
    if (m_eState == EAcqState::Running)
        return TRUE;
    
    m_bStopRequested = FALSE;
    m_bPaused = FALSE;
    m_dElapsedTime = 0;
    m_dwDataPoints = 0;
    m_dwStartTime = GetTickCount();
    
    // 启动采集线程
    m_pThread = AfxBeginThread(AcquisitionThread, this, THREAD_PRIORITY_NORMAL, 0, 0, nullptr);
    if (!m_pThread)
    {
        m_strLastError = _T("无法创建采集线程");
        return FALSE;
    }
    
    m_eState = EAcqState::Running;
    
    if (m_pCallback)
        m_pCallback->OnAcquisitionStarted();
    
    return TRUE;
}

BOOL CSimulatorAcquisition::Stop()
{
    if (m_eState != EAcqState::Running && m_eState != EAcqState::Paused)
        return TRUE;
    
    m_bStopRequested = TRUE;
    
    // 等待线程结束
    if (m_pThread)
    {
        WaitForSingleObject(m_pThread->m_hThread, 5000);
        m_pThread = nullptr;
    }
    
    m_eState = EAcqState::Stopped;
    
    if (m_pCallback)
        m_pCallback->OnAcquisitionStopped();
    
    return TRUE;
}

BOOL CSimulatorAcquisition::Pause()
{
    if (m_eState != EAcqState::Running)
        return FALSE;
    
    m_bPaused = TRUE;
    m_eState = EAcqState::Paused;
    
    return TRUE;
}

BOOL CSimulatorAcquisition::Resume()
{
    if (m_eState != EAcqState::Paused)
        return FALSE;
    
    m_bPaused = FALSE;
    m_eState = EAcqState::Running;
    
    return TRUE;
}

BOOL CSimulatorAcquisition::SelfTest()
{
    // 简单的自检
    return m_bInitialized;
}

UINT CSimulatorAcquisition::AcquisitionThread(LPVOID pParam)
{
    CSimulatorAcquisition* pThis = (CSimulatorAcquisition*)pParam;
    pThis->DoAcquisition();
    return 0;
}

void CSimulatorAcquisition::DoAcquisition()
{
    double dSampleInterval = 1.0 / m_params.dSamplingRate;  // 以秒为单位
    DWORD dwSleepMs = (DWORD)(dSampleInterval * 1000);
    
    // 确保最小休眠时间
    if (dwSleepMs < 1) dwSleepMs = 1;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0, m_dNoiseLevel);
    
    while (!m_bStopRequested)
    {
        if (m_bPaused)
        {
            Sleep(100);
            continue;
        }
        
        // 计算当前时间（分钟）
        DWORD dwNow = GetTickCount();
        m_dElapsedTime = (dwNow - m_dwStartTime) / 60000.0;  // 转换为分钟
        
        // 检查是否超过运行时间
        if (m_dElapsedTime >= m_params.dRunTime)
        {
            m_bStopRequested = TRUE;
            break;
        }
        
        // 生成数据点
        std::vector<CDataPoint> dataPoints;
        
        double dSignal = GenerateSignal(m_dElapsedTime);
        dSignal += noise(gen);  // 添加噪声
        
        CDataPoint pt(m_dElapsedTime, dSignal);
        dataPoints.push_back(pt);
        
        m_dwDataPoints++;
        
        // 回调
        if (m_pCallback)
        {
            m_pCallback->OnDataReceived(dataPoints);
            m_pCallback->OnProgress(m_dElapsedTime, m_params.dRunTime);
        }
        
        Sleep(dwSleepMs);
    }
    
    m_eState = EAcqState::Stopped;
    
    if (m_pCallback)
        m_pCallback->OnAcquisitionStopped();
}

double CSimulatorAcquisition::GenerateSignal(double dTime)
{
    double dSignal = 0;
    
    // 基线漂移
    dSignal += m_dBaselineDrift * dTime;
    
    // 添加模拟峰
    for (const auto& peak : m_simPeaks)
    {
        dSignal += GaussianPeak(dTime, peak.dCenter, peak.dWidth, peak.dHeight);
    }
    
    return dSignal;
}

double CSimulatorAcquisition::GaussianPeak(double dTime, double dCenter, double dWidth, double dHeight)
{
    // 高斯峰：H * exp(-((t - t0)^2) / (2 * sigma^2))
    double dSigma = dWidth / 2.354;  // FWHM to sigma
    double dDiff = dTime - dCenter;
    return dHeight * exp(-(dDiff * dDiff) / (2 * dSigma * dSigma));
}
