// ChromData.cpp : 色谱数据类实现
//

#include "../App/stdafx.h"
#include "ChromData.h"

CChromData::CChromData()
    : m_bRangeCached(false)
    , m_dCachedMinTime(0)
    , m_dCachedMaxTime(0)
    , m_dCachedMinSignal(0)
    , m_dCachedMaxSignal(0)
{
}

CChromData::~CChromData()
{
}

void CChromData::Clear()
{
    m_times.clear();
    m_signals.clear();
    InvalidateCache();
}

void CChromData::AddPoint(double dTime, double dSignal)
{
    m_times.push_back(dTime);
    m_signals.push_back(dSignal);
    InvalidateCache();
}

void CChromData::SetData(const std::vector<double>& times, const std::vector<double>& signals)
{
    ASSERT(times.size() == signals.size());
    m_times = times;
    m_signals = signals;
    InvalidateCache();
}

void CChromData::Reserve(size_t nCount)
{
    m_times.reserve(nCount);
    m_signals.reserve(nCount);
}

double CChromData::GetTime(size_t nIndex) const
{
    if (nIndex < m_times.size())
        return m_times[nIndex];
    return 0.0;
}

double CChromData::GetSignal(size_t nIndex) const
{
    if (nIndex < m_signals.size())
        return m_signals[nIndex];
    return 0.0;
}

void CChromData::GetDataRange(double& dMinTime, double& dMaxTime, 
                              double& dMinSignal, double& dMaxSignal) const
{
    UpdateCache();
    dMinTime = m_dCachedMinTime;
    dMaxTime = m_dCachedMaxTime;
    dMinSignal = m_dCachedMinSignal;
    dMaxSignal = m_dCachedMaxSignal;
}

void CChromData::InvalidateCache()
{
    m_bRangeCached = false;
}

void CChromData::UpdateCache() const
{
    if (m_bRangeCached)
        return;
    
    if (m_times.empty())
    {
        m_dCachedMinTime = 0;
        m_dCachedMaxTime = 0;
        m_dCachedMinSignal = 0;
        m_dCachedMaxSignal = 0;
    }
    else
    {
        auto timeMinMax = std::minmax_element(m_times.begin(), m_times.end());
        auto signalMinMax = std::minmax_element(m_signals.begin(), m_signals.end());
        
        m_dCachedMinTime = *timeMinMax.first;
        m_dCachedMaxTime = *timeMinMax.second;
        m_dCachedMinSignal = *signalMinMax.first;
        m_dCachedMaxSignal = *signalMinMax.second;
    }
    
    m_bRangeCached = true;
}

double CChromData::GetInterpolatedSignal(double dTime) const
{
    if (m_times.empty())
        return 0.0;
    
    if (dTime <= m_times.front())
        return m_signals.front();
    
    if (dTime >= m_times.back())
        return m_signals.back();
    
    // 二分查找
    auto it = std::lower_bound(m_times.begin(), m_times.end(), dTime);
    size_t nIndex = it - m_times.begin();
    
    if (nIndex == 0)
        return m_signals[0];
    
    // 线性插值
    double t1 = m_times[nIndex - 1];
    double t2 = m_times[nIndex];
    double s1 = m_signals[nIndex - 1];
    double s2 = m_signals[nIndex];
    
    double dRatio = (dTime - t1) / (t2 - t1);
    return s1 + dRatio * (s2 - s1);
}

void CChromData::SubtractBaseline(const std::vector<double>& baseline)
{
    if (baseline.size() != m_signals.size())
        return;
    
    for (size_t i = 0; i < m_signals.size(); i++)
    {
        m_signals[i] -= baseline[i];
    }
    
    InvalidateCache();
}

void CChromData::Smooth(int nWindowSize)
{
    if (m_signals.size() < (size_t)nWindowSize)
        return;
    
    std::vector<double> smoothed(m_signals.size());
    int nHalfWindow = nWindowSize / 2;
    
    for (size_t i = 0; i < m_signals.size(); i++)
    {
        double dSum = 0;
        int nCount = 0;
        
        for (int j = -nHalfWindow; j <= nHalfWindow; j++)
        {
            int nIdx = (int)i + j;
            if (nIdx >= 0 && nIdx < (int)m_signals.size())
            {
                dSum += m_signals[nIdx];
                nCount++;
            }
        }
        
        smoothed[i] = dSum / nCount;
    }
    
    m_signals = smoothed;
    InvalidateCache();
}

void CChromData::Normalize()
{
    if (m_signals.empty())
        return;
    
    double dMin = GetMinSignal();
    double dMax = GetMaxSignal();
    double dRange = dMax - dMin;
    
    if (dRange < 1e-10)
        return;
    
    for (auto& s : m_signals)
    {
        s = (s - dMin) / dRange;
    }
    
    InvalidateCache();
}

void CChromData::Serialize(CArchive& ar)
{
    if (ar.IsStoring())
    {
        ar << (DWORD)m_times.size();
        for (size_t i = 0; i < m_times.size(); i++)
        {
            ar << m_times[i];
            ar << m_signals[i];
        }
    }
    else
    {
        Clear();
        DWORD dwCount;
        ar >> dwCount;
        m_times.resize(dwCount);
        m_signals.resize(dwCount);
        for (DWORD i = 0; i < dwCount; i++)
        {
            ar >> m_times[i];
            ar >> m_signals[i];
        }
        InvalidateCache();
    }
}

double CChromData::GetMinSignal() const
{
    UpdateCache();
    return m_dCachedMinSignal;
}

double CChromData::GetMaxSignal() const
{
    UpdateCache();
    return m_dCachedMaxSignal;
}

double CChromData::GetMeanSignal() const
{
    if (m_signals.empty())
        return 0.0;
    
    double dSum = 0;
    for (const auto& s : m_signals)
        dSum += s;
    
    return dSum / m_signals.size();
}

double CChromData::GetStdDev() const
{
    if (m_signals.size() < 2)
        return 0.0;
    
    double dMean = GetMeanSignal();
    double dSumSq = 0;
    
    for (const auto& s : m_signals)
    {
        double dDiff = s - dMean;
        dSumSq += dDiff * dDiff;
    }
    
    return sqrt(dSumSq / (m_signals.size() - 1));
}
