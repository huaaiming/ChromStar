// PeakDetector.cpp : 峰检测算法实现
//

#include "../App/stdafx.h"
#include "PeakDetector.h"

CPeakDetector::CPeakDetector()
    : m_eMethod(EPeakDetectMethod::Derivative)
    , m_dSlopeThreshold(0.001)
    , m_dMinPeakHeight(0.01)
    , m_dMinPeakWidth(0.1)
    , m_dMinPeakArea(0.1)
    , m_dNoiseLevel(0.001)
    , m_dSNRatio(3.0)
    , m_nSmoothWindow(5)
{
}

CPeakDetector::~CPeakDetector()
{
}

std::vector<CPeakData> CPeakDetector::DetectPeaks(const CChromData& data)
{
    // 使用零基线
    std::vector<double> baseline(data.GetPointCount(), 0.0);
    return DetectPeaks(data, baseline);
}

std::vector<CPeakData> CPeakDetector::DetectPeaks(const CChromData& data, 
                                                   const std::vector<double>& baseline)
{
    switch (m_eMethod)
    {
    case EPeakDetectMethod::Derivative:
        return DetectByDerivative(data, baseline);
    case EPeakDetectMethod::Threshold:
        return DetectByThreshold(data, baseline);
    default:
        return DetectByDerivative(data, baseline);
    }
}

std::vector<CPeakData> CPeakDetector::DetectByDerivative(const CChromData& data,
                                                          const std::vector<double>& baseline)
{
    std::vector<CPeakData> peaks;
    
    size_t nPoints = data.GetPointCount();
    if (nPoints < 5)
        return peaks;
    
    const std::vector<double>& times = data.GetTimes();
    const std::vector<double>& signals = data.GetSignals();
    
    // 计算基线校正后的信号
    std::vector<double> correctedSignals(nPoints);
    for (size_t i = 0; i < nPoints; i++)
    {
        correctedSignals[i] = signals[i] - baseline[i];
    }
    
    // 平滑
    std::vector<double> smoothed = SmoothData(correctedSignals, m_nSmoothWindow);
    
    // 计算一阶导数
    std::vector<double> derivative = CalculateDerivative(smoothed, times);
    
    // 计算二阶导数
    std::vector<double> derivative2 = CalculateDerivative(derivative, times);
    
    // 寻找峰顶（一阶导数过零点且二阶导数为负）
    for (size_t i = 2; i < nPoints - 2; i++)
    {
        // 检查一阶导数过零点（从正到负）
        if (derivative[i-1] > 0 && derivative[i] <= 0 && derivative[i+1] < 0)
        {
            // 检查二阶导数为负（确认是峰顶）
            if (derivative2[i] < 0)
            {
                // 检查信号高度是否超过阈值
                if (smoothed[i] < m_dMinPeakHeight)
                    continue;
                
                // 创建峰数据
                CPeakData peak;
                peak.nPeakIndex = i;
                peak.dPeakTime = times[i];
                
                // 寻找峰边界
                FindPeakBoundaries(data, baseline, i, peak.nStartIndex, peak.nEndIndex);
                
                peak.dStartTime = times[peak.nStartIndex];
                peak.dEndTime = times[peak.nEndIndex];
                peak.dBaselineStart = baseline[peak.nStartIndex];
                peak.dBaselineEnd = baseline[peak.nEndIndex];
                
                // 计算峰参数
                CalculatePeakParameters(data, baseline, peak);
                
                // 验证峰
                if (ValidatePeak(peak))
                {
                    peaks.push_back(peak);
                }
            }
        }
    }
    
    // 按保留时间排序
    std::sort(peaks.begin(), peaks.end(), 
        [](const CPeakData& a, const CPeakData& b) { return a.dPeakTime < b.dPeakTime; });
    
    // 计算面积百分比
    double dTotalArea = 0;
    for (const auto& peak : peaks)
    {
        dTotalArea += peak.dArea;
    }
    
    if (dTotalArea > 0)
    {
        for (auto& peak : peaks)
        {
            peak.dAreaPercent = peak.dArea / dTotalArea * 100.0;
        }
    }
    
    return peaks;
}

std::vector<CPeakData> CPeakDetector::DetectByThreshold(const CChromData& data,
                                                         const std::vector<double>& baseline)
{
    std::vector<CPeakData> peaks;
    
    size_t nPoints = data.GetPointCount();
    if (nPoints < 5)
        return peaks;
    
    const std::vector<double>& times = data.GetTimes();
    const std::vector<double>& signals = data.GetSignals();
    
    // 简单阈值法：信号超过阈值即为峰区域
    bool bInPeak = false;
    size_t nStartIdx = 0;
    size_t nPeakIdx = 0;
    double dMaxSignal = 0;
    
    for (size_t i = 0; i < nPoints; i++)
    {
        double dCorrected = signals[i] - baseline[i];
        
        if (!bInPeak && dCorrected > m_dMinPeakHeight)
        {
            // 进入峰区域
            bInPeak = true;
            nStartIdx = i;
            nPeakIdx = i;
            dMaxSignal = dCorrected;
        }
        else if (bInPeak)
        {
            if (dCorrected > dMaxSignal)
            {
                dMaxSignal = dCorrected;
                nPeakIdx = i;
            }
            
            if (dCorrected < m_dMinPeakHeight * 0.5)
            {
                // 离开峰区域
                bInPeak = false;
                
                CPeakData peak;
                peak.nStartIndex = nStartIdx;
                peak.nPeakIndex = nPeakIdx;
                peak.nEndIndex = i;
                peak.dStartTime = times[nStartIdx];
                peak.dPeakTime = times[nPeakIdx];
                peak.dEndTime = times[i];
                peak.dBaselineStart = baseline[nStartIdx];
                peak.dBaselineEnd = baseline[i];
                
                CalculatePeakParameters(data, baseline, peak);
                
                if (ValidatePeak(peak))
                {
                    peaks.push_back(peak);
                }
            }
        }
    }
    
    return peaks;
}

std::vector<double> CPeakDetector::CalculateDerivative(const std::vector<double>& data, 
                                                        const std::vector<double>& times)
{
    size_t n = data.size();
    std::vector<double> derivative(n, 0.0);
    
    if (n < 3)
        return derivative;
    
    // 使用中心差分（内点）
    for (size_t i = 1; i < n - 1; i++)
    {
        double dt = times[i + 1] - times[i - 1];
        if (dt > 0)
        {
            derivative[i] = (data[i + 1] - data[i - 1]) / dt;
        }
    }
    
    // 边界点使用前向/后向差分
    derivative[0] = derivative[1];
    derivative[n - 1] = derivative[n - 2];
    
    return derivative;
}

std::vector<double> CPeakDetector::SmoothData(const std::vector<double>& data, int nWindow)
{
    size_t n = data.size();
    std::vector<double> smoothed(n);
    
    int nHalf = nWindow / 2;
    
    for (size_t i = 0; i < n; i++)
    {
        double dSum = 0;
        int nCount = 0;
        
        for (int j = -nHalf; j <= nHalf; j++)
        {
            int idx = (int)i + j;
            if (idx >= 0 && idx < (int)n)
            {
                dSum += data[idx];
                nCount++;
            }
        }
        
        smoothed[i] = dSum / nCount;
    }
    
    return smoothed;
}

void CPeakDetector::FindPeakBoundaries(const CChromData& data, const std::vector<double>& baseline,
                                        size_t nPeakIndex, size_t& nStartIndex, size_t& nEndIndex)
{
    const std::vector<double>& signals = data.GetSignals();
    size_t nPoints = data.GetPointCount();
    
    // 计算导数
    std::vector<double> derivative = CalculateDerivative(signals, data.GetTimes());
    
    // 向左寻找起点（导数接近零或信号接近基线）
    nStartIndex = nPeakIndex;
    for (size_t i = nPeakIndex; i > 0; i--)
    {
        double dCorrected = signals[i] - baseline[i];
        
        // 导数接近零或信号接近基线
        if (fabs(derivative[i]) < m_dSlopeThreshold || 
            dCorrected < m_dMinPeakHeight * 0.1)
        {
            nStartIndex = i;
            break;
        }
        nStartIndex = i;
    }
    
    // 向右寻找终点
    nEndIndex = nPeakIndex;
    for (size_t i = nPeakIndex; i < nPoints - 1; i++)
    {
        double dCorrected = signals[i] - baseline[i];
        
        if (fabs(derivative[i]) < m_dSlopeThreshold || 
            dCorrected < m_dMinPeakHeight * 0.1)
        {
            nEndIndex = i;
            break;
        }
        nEndIndex = i;
    }
}

void CPeakDetector::CalculatePeakParameters(const CChromData& data, 
                                             const std::vector<double>& baseline,
                                             CPeakData& peak)
{
    const std::vector<double>& times = data.GetTimes();
    const std::vector<double>& signals = data.GetSignals();
    
    // 计算峰高
    double dBaselineAtPeak = peak.dBaselineStart + 
        (peak.dBaselineEnd - peak.dBaselineStart) * 
        (peak.dPeakTime - peak.dStartTime) / (peak.dEndTime - peak.dStartTime);
    peak.dPeakHeight = signals[peak.nPeakIndex] - dBaselineAtPeak;
    
    // 计算峰宽（基线宽度）
    peak.dWidthBase = peak.dEndTime - peak.dStartTime;
    
    // 计算半高宽
    double dHalfHeight = peak.dPeakHeight / 2.0 + dBaselineAtPeak;
    
    // 寻找左半高点
    double dLeftHalf = peak.dStartTime;
    for (size_t i = peak.nStartIndex; i < peak.nPeakIndex; i++)
    {
        if (signals[i] >= dHalfHeight)
        {
            // 线性插值
            if (i > peak.nStartIndex)
            {
                double dRatio = (dHalfHeight - signals[i-1]) / (signals[i] - signals[i-1]);
                dLeftHalf = times[i-1] + dRatio * (times[i] - times[i-1]);
            }
            else
            {
                dLeftHalf = times[i];
            }
            break;
        }
    }
    
    // 寻找右半高点
    double dRightHalf = peak.dEndTime;
    for (size_t i = peak.nPeakIndex; i < peak.nEndIndex; i++)
    {
        if (signals[i] <= dHalfHeight)
        {
            if (i > peak.nPeakIndex)
            {
                double dRatio = (dHalfHeight - signals[i-1]) / (signals[i] - signals[i-1]);
                dRightHalf = times[i-1] + dRatio * (times[i] - times[i-1]);
            }
            else
            {
                dRightHalf = times[i];
            }
            break;
        }
    }
    
    peak.dWidthHalf = dRightHalf - dLeftHalf;
    
    // 计算不对称因子
    double dLeftWidth = peak.dPeakTime - dLeftHalf;
    double dRightWidth = dRightHalf - peak.dPeakTime;
    if (dLeftWidth > 0)
    {
        peak.dAsymmetry = dRightWidth / dLeftWidth;
    }
    
    // 计算峰面积（梯形法）
    peak.dArea = 0;
    for (size_t i = peak.nStartIndex; i < peak.nEndIndex; i++)
    {
        double dBaseline1 = peak.GetBaselineAt(times[i]);
        double dBaseline2 = peak.GetBaselineAt(times[i + 1]);
        
        double dCorrected1 = signals[i] - dBaseline1;
        double dCorrected2 = signals[i + 1] - dBaseline2;
        
        double dt = times[i + 1] - times[i];
        peak.dArea += (dCorrected1 + dCorrected2) * dt / 2.0;
    }
    
    // 计算理论塔板数
    if (peak.dWidthHalf > 0)
    {
        peak.dPlates = 5.545 * pow(peak.dPeakTime / peak.dWidthHalf, 2);
    }
}

bool CPeakDetector::ValidatePeak(const CPeakData& peak)
{
    // 检查峰高
    if (peak.dPeakHeight < m_dMinPeakHeight)
        return false;
    
    // 检查峰宽
    if (peak.dWidthBase < m_dMinPeakWidth)
        return false;
    
    // 检查峰面积
    if (peak.dArea < m_dMinPeakArea)
        return false;
    
    // 检查信噪比
    if (m_dNoiseLevel > 0 && peak.dPeakHeight / m_dNoiseLevel < m_dSNRatio)
        return false;
    
    return true;
}

void CPeakDetector::DeconvolvePeaks(const CChromData& data, std::vector<CPeakData>& peaks)
{
    // 简单的垂直分割法处理重叠峰
    // 实际应用中可使用更复杂的算法（如高斯拟合）
    
    if (peaks.size() < 2)
        return;
    
    for (size_t i = 0; i < peaks.size() - 1; i++)
    {
        CPeakData& peak1 = peaks[i];
        CPeakData& peak2 = peaks[i + 1];
        
        // 检查是否重叠
        if (peak1.dEndTime > peak2.dStartTime)
        {
            // 使用垂直分割
            double dSplitTime = (peak1.dPeakTime + peak2.dPeakTime) / 2.0;
            
            // 在谷点处寻找最小值
            const std::vector<double>& signals = data.GetSignals();
            const std::vector<double>& times = data.GetTimes();
            
            double dMinSignal = signals[peak1.nPeakIndex];
            double dMinTime = dSplitTime;
            
            for (size_t j = peak1.nPeakIndex; j <= peak2.nPeakIndex; j++)
            {
                if (signals[j] < dMinSignal)
                {
                    dMinSignal = signals[j];
                    dMinTime = times[j];
                }
            }
            
            // 更新峰边界
            peak1.dEndTime = dMinTime;
            peak2.dStartTime = dMinTime;
            
            // 重新计算面积
            // ... (简化处理)
        }
    }
}

void CPeakDetector::AddManualPeak(std::vector<CPeakData>& peaks, 
                                   double dStartTime, double dPeakTime, double dEndTime)
{
    CPeakData peak;
    peak.dStartTime = dStartTime;
    peak.dPeakTime = dPeakTime;
    peak.dEndTime = dEndTime;
    peak.bManuallyEdited = TRUE;
    
    peaks.push_back(peak);
    
    // 重新排序
    std::sort(peaks.begin(), peaks.end(),
        [](const CPeakData& a, const CPeakData& b) { return a.dPeakTime < b.dPeakTime; });
}

void CPeakDetector::RemovePeak(std::vector<CPeakData>& peaks, int nIndex)
{
    if (nIndex >= 0 && nIndex < (int)peaks.size())
    {
        peaks.erase(peaks.begin() + nIndex);
    }
}
