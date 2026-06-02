// ChromData.h : 色谱数据类
//

#pragma once

#include "../App/stdafx.h"

// 色谱数据类 - 存储时间-信号数据对
class CChromData
{
public:
    CChromData();
    ~CChromData();

    // 数据操作
    void Clear();
    void AddPoint(double dTime, double dSignal);
    void SetData(const std::vector<double>& times, const std::vector<double>& signals);
    void Reserve(size_t nCount);
    
    // 数据访问
    size_t GetPointCount() const { return m_times.size(); }
    double GetTime(size_t nIndex) const;
    double GetSignal(size_t nIndex) const;
    const std::vector<double>& GetTimes() const { return m_times; }
    const std::vector<double>& GetSignals() const { return m_signals; }
    
    // 获取数据范围
    void GetDataRange(double& dMinTime, double& dMaxTime, 
                      double& dMinSignal, double& dMaxSignal) const;
    
    // 信号插值
    double GetInterpolatedSignal(double dTime) const;
    
    // 基线操作
    void SubtractBaseline(const std::vector<double>& baseline);
    
    // 数据处理
    void Smooth(int nWindowSize = 5);  // 平滑滤波
    void Normalize();                   // 归一化
    
    // 序列化
    void Serialize(CArchive& ar);
    
    // 统计信息
    double GetMinSignal() const;
    double GetMaxSignal() const;
    double GetMeanSignal() const;
    double GetStdDev() const;

private:
    std::vector<double> m_times;    // 时间数组（分钟）
    std::vector<double> m_signals;  // 信号数组（mV 或其他单位）
    
    // 缓存的数据范围
    mutable bool m_bRangeCached;
    mutable double m_dCachedMinTime;
    mutable double m_dCachedMaxTime;
    mutable double m_dCachedMinSignal;
    mutable double m_dCachedMaxSignal;
    
    void InvalidateCache();
    void UpdateCache() const;
};
