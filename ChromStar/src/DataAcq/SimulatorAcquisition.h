// SimulatorAcquisition.h : 模拟采集器（用于测试）
//

#pragma once

#include "DataAcquisition.h"

// 模拟采集器 - 生成测试色谱数据
class CSimulatorAcquisition : public IDataAcquisition
{
public:
    CSimulatorAcquisition();
    virtual ~CSimulatorAcquisition();

    // IDataAcquisition 接口实现
    virtual BOOL Initialize() override;
    virtual void Shutdown() override;
    
    virtual CString GetDeviceName() const override { return _T("Simulator"); }
    virtual CString GetDeviceInfo() const override { return _T("色谱数据模拟器 v1.0"); }
    virtual BOOL IsConnected() const override { return m_bInitialized; }
    
    virtual void SetParams(const CAcquisitionParams& params) override;
    virtual CAcquisitionParams GetParams() const override { return m_params; }
    
    virtual BOOL Start() override;
    virtual BOOL Stop() override;
    virtual BOOL Pause() override;
    virtual BOOL Resume() override;
    
    virtual EAcqState GetState() const override { return m_eState; }
    virtual double GetElapsedTime() const override { return m_dElapsedTime; }
    virtual DWORD GetDataPointCount() const override { return m_dwDataPoints; }
    
    virtual void SetCallback(IDataAcquisitionCallback* pCallback) override { m_pCallback = pCallback; }
    
    virtual CString GetLastError() const override { return m_strLastError; }
    virtual BOOL SelfTest() override;

    // 模拟器特有设置
    void SetPeakCount(int nPeaks) { m_nPeakCount = nPeaks; }
    void SetNoiseLevel(double dNoise) { m_dNoiseLevel = dNoise; }
    void SetBaselineDrift(double dDrift) { m_dBaselineDrift = dDrift; }

private:
    // 工作线程
    static UINT AcquisitionThread(LPVOID pParam);
    void DoAcquisition();
    
    // 生成模拟数据
    double GenerateSignal(double dTime);
    double GaussianPeak(double dTime, double dCenter, double dWidth, double dHeight);
    
private:
    BOOL m_bInitialized;
    EAcqState m_eState;
    CAcquisitionParams m_params;
    IDataAcquisitionCallback* m_pCallback;
    CString m_strLastError;
    
    // 采集线程
    CWinThread* m_pThread;
    BOOL m_bStopRequested;
    BOOL m_bPaused;
    
    // 采集状态
    double m_dElapsedTime;
    DWORD m_dwDataPoints;
    DWORD m_dwStartTime;
    
    // 模拟参数
    int m_nPeakCount;
    double m_dNoiseLevel;
    double m_dBaselineDrift;
    
    // 模拟峰参数
    struct SimPeak
    {
        double dCenter;     // 峰中心时间
        double dWidth;      // 峰宽度
        double dHeight;     // 峰高度
    };
    std::vector<SimPeak> m_simPeaks;
    
    // 同步
    CCriticalSection m_cs;
};
