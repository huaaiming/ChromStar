// Integrator.h : 积分和定量分析类
//

#pragma once

#include "../App/stdafx.h"
#include "ChromData.h"
#include "PeakData.h"

// 定量方法
enum class EQuantMethod
{
    ExternalStandard,   // 外标法
    InternalStandard,   // 内标法
    Normalization,      // 归一化法
    AreaPercent         // 面积百分比法
};

// 校准曲线类型
enum class ECalibCurveType
{
    Linear,             // 线性 y = ax + b
    Quadratic,          // 二次 y = ax^2 + bx + c
    WeightedLinear,     // 加权线性
    PointToPoint        // 点对点
};

// 校准点
struct CCalibrationPoint
{
    double dConcentration;  // 浓度
    double dArea;           // 面积
    double dHeight;         // 峰高
    double dWeight;         // 权重
    
    CCalibrationPoint() 
        : dConcentration(0), dArea(0), dHeight(0), dWeight(1.0) {}
};

// 化合物信息
struct CCompoundInfo
{
    CString strName;            // 化合物名称
    double dRetentionTime;      // 保留时间
    double dRetentionWindow;    // 保留时间窗口
    std::vector<CCalibrationPoint> calibPoints;  // 校准点
    double dResponseFactor;     // 响应因子
    BOOL bIsInternalStd;        // 是否为内标
    int nInternalStdID;         // 内标化合物ID
    
    CCompoundInfo() 
        : dRetentionTime(0), dRetentionWindow(0.1)
        , dResponseFactor(1.0), bIsInternalStd(FALSE), nInternalStdID(-1) {}
};

// 积分器类
class CIntegrator
{
public:
    CIntegrator();
    ~CIntegrator();

    // 积分计算
    void IntegratePeak(const CChromData& data, CPeakData& peak);
    double CalculateArea(const CChromData& data, size_t nStartIdx, size_t nEndIdx,
                         const std::vector<double>& baseline);
    double CalculateHeight(const CChromData& data, size_t nPeakIdx, double dBaseline);
    
    // 定量方法设置
    void SetQuantMethod(EQuantMethod method) { m_eQuantMethod = method; }
    void SetCalibCurveType(ECalibCurveType type) { m_eCalibType = type; }
    void SetUseHeight(BOOL bUseHeight) { m_bUseHeight = bUseHeight; }
    
    // 化合物数据库管理
    void AddCompound(const CCompoundInfo& compound);
    void RemoveCompound(int nIndex);
    CCompoundInfo* GetCompound(int nIndex);
    int GetCompoundCount() const { return (int)m_compounds.size(); }
    void ClearCompounds() { m_compounds.clear(); }
    
    // 峰识别（根据保留时间匹配化合物）
    void IdentifyPeaks(std::vector<CPeakData>& peaks);
    
    // 校准
    void AddCalibrationPoint(int nCompoundIndex, double dConcentration, double dArea, double dHeight);
    void CalculateCalibration(int nCompoundIndex);
    void ClearCalibration(int nCompoundIndex);
    
    // 定量计算
    void Quantitate(std::vector<CPeakData>& peaks, double dInjectionVolume = 1.0,
                    double dDilutionFactor = 1.0);
    
    // 获取校准曲线参数
    void GetCalibrationCurve(int nCompoundIndex, double& dSlope, double& dIntercept,
                             double& dCorrelation) const;
    
    // 计算浓度
    double CalculateConcentration(int nCompoundIndex, double dArea) const;

private:
    // 内部计算
    void CalculateLinearRegression(const std::vector<double>& x, const std::vector<double>& y,
                                   double& dSlope, double& dIntercept, double& dCorrelation);
    void CalculateQuadraticRegression(const std::vector<double>& x, const std::vector<double>& y,
                                      double& dA, double& dB, double& dC);
    double InterpolatePointToPoint(const std::vector<CCalibrationPoint>& points, double dArea) const;

private:
    EQuantMethod m_eQuantMethod;
    ECalibCurveType m_eCalibType;
    BOOL m_bUseHeight;  // 使用峰高还是峰面积定量
    
    std::vector<CCompoundInfo> m_compounds;
    
    // 校准曲线系数（每个化合物）
    std::map<int, std::vector<double>> m_calibCoeffs;
    std::map<int, double> m_calibCorrelations;
};
