// DataAcquisition.h : 数据采集接口抽象层
//

#pragma once

#include "../App/stdafx.h"

// 采集状态
enum class EAcqState
{
    Idle,           // 空闲
    Ready,          // 就绪
    Running,        // 运行中
    Paused,         // 暂停
    Stopped,        // 已停止
    Error           // 错误
};

// 数据点结构
struct CDataPoint
{
    double dTime;       // 时间（分钟）
    double dSignal;     // 信号值
    DWORD dwTimestamp;  // 系统时间戳
    
    CDataPoint() : dTime(0), dSignal(0), dwTimestamp(0) {}
    CDataPoint(double t, double s) : dTime(t), dSignal(s), dwTimestamp(GetTickCount()) {}
};

// 采集参数
struct CAcquisitionParams
{
    double dSamplingRate;       // 采样率 (Hz)
    double dRunTime;            // 运行时间 (分钟)
    int nChannels;              // 通道数
    double dGain;               // 增益
    double dOffset;             // 偏移
    int nBitsPerSample;         // 采样位数
    double dInputRange;         // 输入范围 (V)
    BOOL bAutoStart;            // 是否自动启动
    BOOL bExternalTrigger;      // 是否使用外部触发
    
    CAcquisitionParams()
        : dSamplingRate(10.0)
        , dRunTime(30.0)
        , nChannels(1)
        , dGain(1.0)
        , dOffset(0.0)
        , nBitsPerSample(16)
        , dInputRange(10.0)
        , bAutoStart(FALSE)
        , bExternalTrigger(FALSE)
    {}
};

// 数据采集回调接口
class IDataAcquisitionCallback
{
public:
    virtual ~IDataAcquisitionCallback() {}
    virtual void OnDataReceived(const std::vector<CDataPoint>& data) = 0;
    virtual void OnAcquisitionStarted() = 0;
    virtual void OnAcquisitionStopped() = 0;
    virtual void OnAcquisitionError(LPCTSTR lpszError) = 0;
    virtual void OnProgress(double dElapsedTime, double dTotalTime) = 0;
};

// 数据采集基类接口
class IDataAcquisition
{
public:
    virtual ~IDataAcquisition() {}
    
    // 初始化和清理
    virtual BOOL Initialize() = 0;
    virtual void Shutdown() = 0;
    
    // 设备信息
    virtual CString GetDeviceName() const = 0;
    virtual CString GetDeviceInfo() const = 0;
    virtual BOOL IsConnected() const = 0;
    
    // 参数设置
    virtual void SetParams(const CAcquisitionParams& params) = 0;
    virtual CAcquisitionParams GetParams() const = 0;
    
    // 采集控制
    virtual BOOL Start() = 0;
    virtual BOOL Stop() = 0;
    virtual BOOL Pause() = 0;
    virtual BOOL Resume() = 0;
    
    // 状态查询
    virtual EAcqState GetState() const = 0;
    virtual double GetElapsedTime() const = 0;
    virtual DWORD GetDataPointCount() const = 0;
    
    // 回调注册
    virtual void SetCallback(IDataAcquisitionCallback* pCallback) = 0;
    
    // 诊断
    virtual CString GetLastError() const = 0;
    virtual BOOL SelfTest() = 0;
};

// 数据采集工厂
class CDataAcquisitionFactory
{
public:
    enum EDeviceType
    {
        DeviceSimulator,    // 模拟器（用于测试）
        DeviceADCard,       // A/D采集卡
        DeviceSerial,       // 串口
        DeviceNetwork       // 网络
    };
    
    static IDataAcquisition* Create(EDeviceType type);
    static void Destroy(IDataAcquisition* pDevice);
};
