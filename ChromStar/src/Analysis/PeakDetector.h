// PeakDetector.h : 峰检测算法类
//

#pragma once

#include "../App/stdafx.h"
#include "ChromData.h"
#include "PeakData.h"

// 峰检测方法
enum class EPeakDetectMethod
{
    Derivative,         // 导数法
    Wavelet,           // 小波变换
    ModelFit,          // 模型拟合
    Threshold          // 阈值法
};

// 峰检测器类
class CPeakDetector
{
public:
    CPeakDetector();
    ~CPeakDetector();

    // 设置检测参数
    void SetMethod(EPeakDetectMethod method) { m_eMethod = method; }
    void SetSlopeThreshold(double dThreshold) { m_dSlopeThreshold = dThreshold; }
    void SetMinPeakHeight(double dHeight) { m_dMinPeakHeight = dHeight; }
    void SetMinPeakWidth(double dWidth) { m_dMinPeakWidth = dWidth; }
    void SetMinPeakArea(double dArea) { m_dMinPeakArea = dArea; }
    void SetNoiseLevel(double dNoise) { m_dNoiseLevel = dNoise; }
    void SetSNRatio(double dSNR) { m_dSNRatio = dSNR; }
    
    // 获取参数
    double GetSlopeThreshold() const { return m_dSlopeThreshold; }
    double GetMinPeakHeight() const { return m_dMinPeakHeight; }
    double GetMinPeakWidth() const { return m_dMinPeakWidth; }
    
    // 检测峰
    std::vector<CPeakData> DetectPeaks(const CChromData& data);
    
    // 检测峰（带基线）
    std::vector<CPeakData> DetectPeaks(const CChromData& data, 
                                        const std::vector<double>& baseline);
    
    // 重叠峰处理
    void DeconvolvePeaks(const CChromData& data, std::vector<CPeakData>& peaks);
    
    // 手动添加/删除峰
    void AddManualPeak(std::vector<CPeakData>& peaks, 
                       double dStartTime, double dPeakTime, double dEndTime);
    void RemovePeak(std::vector<CPeakData>& peaks, int nIndex);

private:
    // 检测方法实现
    std::vector<CPeakData> DetectByDerivative(const CChromData& data,
                                               const std::vector<double>& baseline);
    std::vector<CPeakData> DetectByThreshold(const CChromData& data,
                                              const std::vector<double>& baseline);
    
    // 辅助函数
    std::vector<double> CalculateDerivative(const std::vector<double>& data, 
                                             const std::vector<double>& times);
    std::vector<double> SmoothData(const std::vector<double>& data, int nWindow);
    void FindPeakBoundaries(const CChromData& data, const std::vector<double>& baseline,
                            size_t nPeakIndex, size_t& nStartIndex, size_t& nEndIndex);
    void CalculatePeakParameters(const CChromData& data, const std::vector<double>& baseline,
                                 CPeakData& peak);
    bool ValidatePeak(const CPeakData& peak);

private:
    EPeakDetectMethod m_eMethod;
    double m_dSlopeThreshold;   // 斜率阈值
    double m_dMinPeakHeight;    // 最小峰高
    double m_dMinPeakWidth;     // 最小峰宽（分钟）
    double m_dMinPeakArea;      // 最小峰面积
    double m_dNoiseLevel;       // 噪声水平
    double m_dSNRatio;          // 信噪比阈值
    int m_nSmoothWindow;        // 平滑窗口大小
};
