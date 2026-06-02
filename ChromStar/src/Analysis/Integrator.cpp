// Integrator.cpp : 积分和定量分析实现
//

#include "../App/stdafx.h"
#include "Integrator.h"

CIntegrator::CIntegrator()
    : m_eQuantMethod(EQuantMethod::ExternalStandard)
    , m_eCalibType(ECalibCurveType::Linear)
    , m_bUseHeight(FALSE)
{
}

CIntegrator::~CIntegrator()
{
}

void CIntegrator::IntegratePeak(const CChromData& data, CPeakData& peak)
{
    const std::vector<double>& times = data.GetTimes();
    const std::vector<double>& signals = data.GetSignals();
    
    if (peak.nStartIndex >= peak.nEndIndex || peak.nEndIndex >= data.GetPointCount())
        return;
    
    // 创建基线数组
    std::vector<double> baseline(peak.nEndIndex - peak.nStartIndex + 1);
    for (size_t i = peak.nStartIndex; i <= peak.nEndIndex; i++)
    {
        baseline[i - peak.nStartIndex] = peak.GetBaselineAt(times[i]);
    }
    
    // 计算峰面积（梯形法）
    peak.dArea = 0;
    for (size_t i = peak.nStartIndex; i < peak.nEndIndex; i++)
    {
        double dt = times[i + 1] - times[i];
        double dSignal1 = signals[i] - peak.GetBaselineAt(times[i]);
        double dSignal2 = signals[i + 1] - peak.GetBaselineAt(times[i + 1]);
        
        // 确保信号非负
        if (dSignal1 < 0) dSignal1 = 0;
        if (dSignal2 < 0) dSignal2 = 0;
        
        peak.dArea += (dSignal1 + dSignal2) * dt / 2.0;
    }
    
    // 计算峰高
    double dBaselineAtPeak = peak.GetBaselineAt(peak.dPeakTime);
    peak.dPeakHeight = signals[peak.nPeakIndex] - dBaselineAtPeak;
    if (peak.dPeakHeight < 0) peak.dPeakHeight = 0;
}

double CIntegrator::CalculateArea(const CChromData& data, size_t nStartIdx, size_t nEndIdx,
                                   const std::vector<double>& baseline)
{
    const std::vector<double>& times = data.GetTimes();
    const std::vector<double>& signals = data.GetSignals();
    
    double dArea = 0;
    
    for (size_t i = nStartIdx; i < nEndIdx && i < data.GetPointCount() - 1; i++)
    {
        double dt = times[i + 1] - times[i];
        double dSignal1 = signals[i];
        double dSignal2 = signals[i + 1];
        
        if (i < baseline.size())
            dSignal1 -= baseline[i];
        if (i + 1 < baseline.size())
            dSignal2 -= baseline[i + 1];
        
        if (dSignal1 < 0) dSignal1 = 0;
        if (dSignal2 < 0) dSignal2 = 0;
        
        dArea += (dSignal1 + dSignal2) * dt / 2.0;
    }
    
    return dArea;
}

double CIntegrator::CalculateHeight(const CChromData& data, size_t nPeakIdx, double dBaseline)
{
    if (nPeakIdx >= data.GetPointCount())
        return 0;
    
    double dHeight = data.GetSignal(nPeakIdx) - dBaseline;
    return (dHeight > 0) ? dHeight : 0;
}

void CIntegrator::AddCompound(const CCompoundInfo& compound)
{
    m_compounds.push_back(compound);
}

void CIntegrator::RemoveCompound(int nIndex)
{
    if (nIndex >= 0 && nIndex < (int)m_compounds.size())
    {
        m_compounds.erase(m_compounds.begin() + nIndex);
    }
}

CCompoundInfo* CIntegrator::GetCompound(int nIndex)
{
    if (nIndex >= 0 && nIndex < (int)m_compounds.size())
    {
        return &m_compounds[nIndex];
    }
    return nullptr;
}

void CIntegrator::IdentifyPeaks(std::vector<CPeakData>& peaks)
{
    for (auto& peak : peaks)
    {
        peak.nCompoundID = -1;
        peak.strCompoundName.Empty();
        
        // 根据保留时间匹配化合物
        for (int i = 0; i < (int)m_compounds.size(); i++)
        {
            const CCompoundInfo& compound = m_compounds[i];
            
            double dDiff = fabs(peak.dPeakTime - compound.dRetentionTime);
            if (dDiff <= compound.dRetentionWindow)
            {
                peak.nCompoundID = i;
                peak.strCompoundName = compound.strName;
                break;
            }
        }
    }
}

void CIntegrator::AddCalibrationPoint(int nCompoundIndex, double dConcentration, 
                                       double dArea, double dHeight)
{
    if (nCompoundIndex < 0 || nCompoundIndex >= (int)m_compounds.size())
        return;
    
    CCalibrationPoint point;
    point.dConcentration = dConcentration;
    point.dArea = dArea;
    point.dHeight = dHeight;
    
    m_compounds[nCompoundIndex].calibPoints.push_back(point);
}

void CIntegrator::CalculateCalibration(int nCompoundIndex)
{
    if (nCompoundIndex < 0 || nCompoundIndex >= (int)m_compounds.size())
        return;
    
    CCompoundInfo& compound = m_compounds[nCompoundIndex];
    
    if (compound.calibPoints.size() < 2)
        return;
    
    // 准备数据
    std::vector<double> x, y;
    for (const auto& point : compound.calibPoints)
    {
        x.push_back(m_bUseHeight ? point.dHeight : point.dArea);
        y.push_back(point.dConcentration);
    }
    
    std::vector<double> coeffs;
    double dCorrelation = 0;
    
    switch (m_eCalibType)
    {
    case ECalibCurveType::Linear:
    case ECalibCurveType::WeightedLinear:
        {
            double dSlope, dIntercept;
            CalculateLinearRegression(x, y, dSlope, dIntercept, dCorrelation);
            coeffs.push_back(dIntercept);
            coeffs.push_back(dSlope);
        }
        break;
        
    case ECalibCurveType::Quadratic:
        {
            double dA, dB, dC;
            CalculateQuadraticRegression(x, y, dA, dB, dC);
            coeffs.push_back(dC);
            coeffs.push_back(dB);
            coeffs.push_back(dA);
        }
        break;
        
    case ECalibCurveType::PointToPoint:
        // 点对点不需要预计算系数
        break;
    }
    
    m_calibCoeffs[nCompoundIndex] = coeffs;
    m_calibCorrelations[nCompoundIndex] = dCorrelation;
}

void CIntegrator::ClearCalibration(int nCompoundIndex)
{
    if (nCompoundIndex < 0 || nCompoundIndex >= (int)m_compounds.size())
        return;
    
    m_compounds[nCompoundIndex].calibPoints.clear();
    m_calibCoeffs.erase(nCompoundIndex);
    m_calibCorrelations.erase(nCompoundIndex);
}

void CIntegrator::Quantitate(std::vector<CPeakData>& peaks, double dInjectionVolume,
                              double dDilutionFactor)
{
    // 计算总面积（用于归一化）
    double dTotalArea = 0;
    for (const auto& peak : peaks)
    {
        if (!peak.bExcluded)
            dTotalArea += peak.dArea;
    }
    
    // 找到内标峰（如果使用内标法）
    double dInternalStdArea = 0;
    double dInternalStdConc = 0;
    
    if (m_eQuantMethod == EQuantMethod::InternalStandard)
    {
        for (const auto& peak : peaks)
        {
            if (peak.nCompoundID >= 0 && peak.nCompoundID < (int)m_compounds.size())
            {
                if (m_compounds[peak.nCompoundID].bIsInternalStd)
                {
                    dInternalStdArea = peak.dArea;
                    // 从校准数据获取内标浓度
                    break;
                }
            }
        }
    }
    
    // 定量计算
    for (auto& peak : peaks)
    {
        if (peak.bExcluded)
            continue;
        
        // 面积百分比
        if (dTotalArea > 0)
        {
            peak.dAreaPercent = peak.dArea / dTotalArea * 100.0;
        }
        
        switch (m_eQuantMethod)
        {
        case EQuantMethod::ExternalStandard:
            if (peak.nCompoundID >= 0)
            {
                double dResponse = m_bUseHeight ? peak.dPeakHeight : peak.dArea;
                peak.dConcentration = CalculateConcentration(peak.nCompoundID, dResponse);
                peak.dAmount = peak.dConcentration * dInjectionVolume * dDilutionFactor;
            }
            break;
            
        case EQuantMethod::InternalStandard:
            if (peak.nCompoundID >= 0 && dInternalStdArea > 0)
            {
                double dRatio = peak.dArea / dInternalStdArea;
                CCompoundInfo* pCompound = GetCompound(peak.nCompoundID);
                if (pCompound)
                {
                    peak.dConcentration = dRatio * pCompound->dResponseFactor * dInternalStdConc;
                }
            }
            break;
            
        case EQuantMethod::Normalization:
            peak.dConcentration = peak.dAreaPercent;
            break;
            
        case EQuantMethod::AreaPercent:
            peak.dConcentration = peak.dAreaPercent;
            break;
        }
    }
}

void CIntegrator::GetCalibrationCurve(int nCompoundIndex, double& dSlope, double& dIntercept,
                                       double& dCorrelation) const
{
    dSlope = 0;
    dIntercept = 0;
    dCorrelation = 0;
    
    auto itCoeffs = m_calibCoeffs.find(nCompoundIndex);
    auto itCorr = m_calibCorrelations.find(nCompoundIndex);
    
    if (itCoeffs != m_calibCoeffs.end() && itCoeffs->second.size() >= 2)
    {
        dIntercept = itCoeffs->second[0];
        dSlope = itCoeffs->second[1];
    }
    
    if (itCorr != m_calibCorrelations.end())
    {
        dCorrelation = itCorr->second;
    }
}

double CIntegrator::CalculateConcentration(int nCompoundIndex, double dArea) const
{
    if (nCompoundIndex < 0 || nCompoundIndex >= (int)m_compounds.size())
        return 0;
    
    auto itCoeffs = m_calibCoeffs.find(nCompoundIndex);
    
    if (m_eCalibType == ECalibCurveType::PointToPoint)
    {
        return InterpolatePointToPoint(m_compounds[nCompoundIndex].calibPoints, dArea);
    }
    
    if (itCoeffs == m_calibCoeffs.end() || itCoeffs->second.empty())
        return 0;
    
    const std::vector<double>& coeffs = itCoeffs->second;
    
    switch (m_eCalibType)
    {
    case ECalibCurveType::Linear:
    case ECalibCurveType::WeightedLinear:
        if (coeffs.size() >= 2)
        {
            return coeffs[0] + coeffs[1] * dArea;
        }
        break;
        
    case ECalibCurveType::Quadratic:
        if (coeffs.size() >= 3)
        {
            return coeffs[0] + coeffs[1] * dArea + coeffs[2] * dArea * dArea;
        }
        break;
        
    default:
        break;
    }
    
    return 0;
}

void CIntegrator::CalculateLinearRegression(const std::vector<double>& x, const std::vector<double>& y,
                                             double& dSlope, double& dIntercept, double& dCorrelation)
{
    int n = (int)x.size();
    if (n < 2 || x.size() != y.size())
    {
        dSlope = 0;
        dIntercept = 0;
        dCorrelation = 0;
        return;
    }
    
    double dSumX = 0, dSumY = 0, dSumXY = 0, dSumX2 = 0, dSumY2 = 0;
    
    for (int i = 0; i < n; i++)
    {
        dSumX += x[i];
        dSumY += y[i];
        dSumXY += x[i] * y[i];
        dSumX2 += x[i] * x[i];
        dSumY2 += y[i] * y[i];
    }
    
    double dDenom = n * dSumX2 - dSumX * dSumX;
    
    if (fabs(dDenom) < 1e-10)
    {
        dSlope = 0;
        dIntercept = dSumY / n;
        dCorrelation = 0;
        return;
    }
    
    dSlope = (n * dSumXY - dSumX * dSumY) / dDenom;
    dIntercept = (dSumY - dSlope * dSumX) / n;
    
    // 计算相关系数
    double dNumerator = n * dSumXY - dSumX * dSumY;
    double dDenomCorr = sqrt((n * dSumX2 - dSumX * dSumX) * (n * dSumY2 - dSumY * dSumY));
    
    if (dDenomCorr > 1e-10)
    {
        dCorrelation = dNumerator / dDenomCorr;
    }
    else
    {
        dCorrelation = 0;
    }
}

void CIntegrator::CalculateQuadraticRegression(const std::vector<double>& x, const std::vector<double>& y,
                                                double& dA, double& dB, double& dC)
{
    int n = (int)x.size();
    if (n < 3)
    {
        dA = dB = dC = 0;
        return;
    }
    
    // 构建增广矩阵 [X'X | X'y]
    double sumX = 0, sumX2 = 0, sumX3 = 0, sumX4 = 0;
    double sumY = 0, sumXY = 0, sumX2Y = 0;
    
    for (int i = 0; i < n; i++)
    {
        double xi = x[i];
        double yi = y[i];
        double xi2 = xi * xi;
        
        sumX += xi;
        sumX2 += xi2;
        sumX3 += xi2 * xi;
        sumX4 += xi2 * xi2;
        sumY += yi;
        sumXY += xi * yi;
        sumX2Y += xi2 * yi;
    }
    
    // 高斯消元求解
    // [n     sumX   sumX2 | sumY  ]
    // [sumX  sumX2  sumX3 | sumXY ]
    // [sumX2 sumX3  sumX4 | sumX2Y]
    
    double a[3][4] = {
        { (double)n, sumX, sumX2, sumY },
        { sumX, sumX2, sumX3, sumXY },
        { sumX2, sumX3, sumX4, sumX2Y }
    };
    
    // 消元
    for (int i = 0; i < 3; i++)
    {
        // 选主元
        int maxRow = i;
        for (int k = i + 1; k < 3; k++)
        {
            if (fabs(a[k][i]) > fabs(a[maxRow][i]))
                maxRow = k;
        }
        
        // 交换行
        for (int j = 0; j < 4; j++)
        {
            double temp = a[i][j];
            a[i][j] = a[maxRow][j];
            a[maxRow][j] = temp;
        }
        
        // 消元
        for (int k = i + 1; k < 3; k++)
        {
            if (fabs(a[i][i]) > 1e-10)
            {
                double c = a[k][i] / a[i][i];
                for (int j = i; j < 4; j++)
                {
                    a[k][j] -= c * a[i][j];
                }
            }
        }
    }
    
    // 回代
    double result[3] = { 0, 0, 0 };
    for (int i = 2; i >= 0; i--)
    {
        result[i] = a[i][3];
        for (int j = i + 1; j < 3; j++)
        {
            result[i] -= a[i][j] * result[j];
        }
        if (fabs(a[i][i]) > 1e-10)
            result[i] /= a[i][i];
    }
    
    dC = result[0];  // 常数项
    dB = result[1];  // 一次项系数
    dA = result[2];  // 二次项系数
}

double CIntegrator::InterpolatePointToPoint(const std::vector<CCalibrationPoint>& points, 
                                             double dArea) const
{
    if (points.empty())
        return 0;
    
    if (points.size() == 1)
    {
        if (points[0].dArea > 0)
            return dArea * points[0].dConcentration / points[0].dArea;
        return 0;
    }
    
    // 排序点
    std::vector<CCalibrationPoint> sortedPoints = points;
    std::sort(sortedPoints.begin(), sortedPoints.end(),
        [](const CCalibrationPoint& a, const CCalibrationPoint& b) {
            return a.dArea < b.dArea;
        });
    
    // 查找插值位置
    if (dArea <= sortedPoints.front().dArea)
    {
        // 外推（低端）
        if (sortedPoints.front().dArea > 0)
            return dArea * sortedPoints.front().dConcentration / sortedPoints.front().dArea;
        return 0;
    }
    
    if (dArea >= sortedPoints.back().dArea)
    {
        // 外推（高端）
        if (sortedPoints.back().dArea > 0)
            return dArea * sortedPoints.back().dConcentration / sortedPoints.back().dArea;
        return 0;
    }
    
    // 线性插值
    for (size_t i = 0; i < sortedPoints.size() - 1; i++)
    {
        if (dArea >= sortedPoints[i].dArea && dArea <= sortedPoints[i + 1].dArea)
        {
            double dRatio = (dArea - sortedPoints[i].dArea) / 
                           (sortedPoints[i + 1].dArea - sortedPoints[i].dArea);
            return sortedPoints[i].dConcentration + 
                   dRatio * (sortedPoints[i + 1].dConcentration - sortedPoints[i].dConcentration);
        }
    }
    
    return 0;
}
