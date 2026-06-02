// BaselineDetector.cpp : 基线检测算法实现
//

#include "../App/stdafx.h"
#include "BaselineDetector.h"

CBaselineDetector::CBaselineDetector()
    : m_eMethod(EBaselineMethod::Polynomial)
    , m_nPolynomialOrder(3)
    , m_nSNIPIterations(100)
    , m_nSmoothingWindow(5)
    , m_dLambda(1e5)
    , m_dP(0.001)
    , m_dBaselineNoise(0)
    , m_dBaselineDrift(0)
{
}

CBaselineDetector::~CBaselineDetector()
{
}

std::vector<double> CBaselineDetector::DetectBaseline(const CChromData& data)
{
    switch (m_eMethod)
    {
    case EBaselineMethod::Polynomial:
        return DetectPolynomial(data);
    case EBaselineMethod::SNIP:
        return DetectSNIP(data);
    case EBaselineMethod::TopHat:
        return DetectTopHat(data);
    case EBaselineMethod::AsLS:
        return DetectAsLS(data);
    case EBaselineMethod::Manual:
        return DetectManual(data);
    default:
        return DetectPolynomial(data);
    }
}

std::vector<double> CBaselineDetector::DetectPolynomial(const CChromData& data)
{
    size_t nPoints = data.GetPointCount();
    std::vector<double> baseline(nPoints, 0.0);
    
    if (nPoints < (size_t)(m_nPolynomialOrder + 1))
        return baseline;
    
    // 迭代法：先拟合全部数据，然后排除峰区域，重新拟合
    const std::vector<double>& times = data.GetTimes();
    std::vector<double> signals = data.GetSignals();
    
    std::vector<double> coeffs;
    
    // 第一次拟合
    PolyFit(times, signals, m_nPolynomialOrder, coeffs);
    
    // 计算残差，排除大残差点（可能是峰）
    for (int iter = 0; iter < 3; iter++)
    {
        std::vector<double> residuals(nPoints);
        double dMeanResidual = 0;
        
        for (size_t i = 0; i < nPoints; i++)
        {
            double dFitted = PolyEval(coeffs, times[i]);
            residuals[i] = signals[i] - dFitted;
            dMeanResidual += residuals[i];
        }
        dMeanResidual /= nPoints;
        
        // 计算标准差
        double dStdDev = 0;
        for (size_t i = 0; i < nPoints; i++)
        {
            double d = residuals[i] - dMeanResidual;
            dStdDev += d * d;
        }
        dStdDev = sqrt(dStdDev / nPoints);
        
        // 排除大于2倍标准差的点
        std::vector<double> filteredTimes;
        std::vector<double> filteredSignals;
        
        for (size_t i = 0; i < nPoints; i++)
        {
            if (residuals[i] < dMeanResidual + 2 * dStdDev)
            {
                filteredTimes.push_back(times[i]);
                filteredSignals.push_back(signals[i]);
            }
        }
        
        if (filteredTimes.size() >= (size_t)(m_nPolynomialOrder + 1))
        {
            PolyFit(filteredTimes, filteredSignals, m_nPolynomialOrder, coeffs);
        }
    }
    
    // 计算最终基线
    for (size_t i = 0; i < nPoints; i++)
    {
        baseline[i] = PolyEval(coeffs, times[i]);
    }
    
    // 计算基线噪声和漂移
    m_dBaselineDrift = baseline.back() - baseline.front();
    
    double dNoiseSum = 0;
    for (size_t i = 1; i < nPoints; i++)
    {
        double d = (signals[i] - baseline[i]) - (signals[i-1] - baseline[i-1]);
        dNoiseSum += d * d;
    }
    m_dBaselineNoise = sqrt(dNoiseSum / (nPoints - 1)) / 1.414;  // RMS noise
    
    return baseline;
}

std::vector<double> CBaselineDetector::DetectSNIP(const CChromData& data)
{
    // SNIP (Statistics-sensitive Non-linear Iterative Peak-clipping) 算法
    size_t nPoints = data.GetPointCount();
    std::vector<double> baseline = data.GetSignals();
    
    if (nPoints < 3)
        return baseline;
    
    // 取对数（如果信号为正）
    std::vector<double> logSignal(nPoints);
    for (size_t i = 0; i < nPoints; i++)
    {
        logSignal[i] = log(log(sqrt(baseline[i] + 1) + 1) + 1);
    }
    
    // 迭代削峰
    for (int iter = m_nSNIPIterations; iter >= 1; iter--)
    {
        for (size_t i = (size_t)iter; i < nPoints - iter; i++)
        {
            double dAvg = (logSignal[i - iter] + logSignal[i + iter]) / 2.0;
            if (logSignal[i] > dAvg)
            {
                logSignal[i] = dAvg;
            }
        }
    }
    
    // 逆变换
    for (size_t i = 0; i < nPoints; i++)
    {
        double temp = exp(logSignal[i]) - 1;
        temp = exp(temp) - 1;
        baseline[i] = temp * temp - 1;
        if (baseline[i] < 0) baseline[i] = 0;
    }
    
    return baseline;
}

std::vector<double> CBaselineDetector::DetectTopHat(const CChromData& data)
{
    // 形态学Top-Hat变换
    size_t nPoints = data.GetPointCount();
    std::vector<double> signal = data.GetSignals();
    std::vector<double> baseline(nPoints);
    
    if (nPoints < (size_t)m_nSmoothingWindow)
    {
        return signal;
    }
    
    int nHalfWindow = m_nSmoothingWindow / 2;
    
    // 腐蚀操作（取局部最小值）
    std::vector<double> eroded(nPoints);
    for (size_t i = 0; i < nPoints; i++)
    {
        double dMin = signal[i];
        for (int j = -nHalfWindow; j <= nHalfWindow; j++)
        {
            int idx = (int)i + j;
            if (idx >= 0 && idx < (int)nPoints)
            {
                dMin = std::min(dMin, signal[idx]);
            }
        }
        eroded[i] = dMin;
    }
    
    // 膨胀操作（取局部最大值）
    for (size_t i = 0; i < nPoints; i++)
    {
        double dMax = eroded[i];
        for (int j = -nHalfWindow; j <= nHalfWindow; j++)
        {
            int idx = (int)i + j;
            if (idx >= 0 && idx < (int)nPoints)
            {
                dMax = std::max(dMax, eroded[idx]);
            }
        }
        baseline[i] = dMax;
    }
    
    return baseline;
}

std::vector<double> CBaselineDetector::DetectAsLS(const CChromData& data)
{
    // 非对称最小二乘法 (Asymmetric Least Squares)
    // 简化实现，实际应使用稀疏矩阵库
    
    size_t nPoints = data.GetPointCount();
    std::vector<double> baseline = data.GetSignals();
    
    if (nPoints < 5)
        return baseline;
    
    std::vector<double> z = baseline;   // 当前基线估计
    std::vector<double> w(nPoints, 1.0); // 权重
    
    // 迭代优化
    for (int iter = 0; iter < 10; iter++)
    {
        // 更新权重
        for (size_t i = 0; i < nPoints; i++)
        {
            if (baseline[i] > z[i])
                w[i] = m_dP;
            else
                w[i] = 1.0 - m_dP;
        }
        
        // 加权平滑（简化版本）
        std::vector<double> newZ(nPoints);
        for (size_t i = 0; i < nPoints; i++)
        {
            double dSumW = 0;
            double dSumWY = 0;
            
            int nWindow = std::min((int)(m_dLambda / 1000), 50);
            for (int j = -nWindow; j <= nWindow; j++)
            {
                int idx = (int)i + j;
                if (idx >= 0 && idx < (int)nPoints)
                {
                    double dWeight = w[idx] * exp(-0.5 * j * j / (nWindow * nWindow / 4.0));
                    dSumW += dWeight;
                    dSumWY += dWeight * baseline[idx];
                }
            }
            
            newZ[i] = dSumWY / dSumW;
        }
        
        z = newZ;
    }
    
    return z;
}

std::vector<double> CBaselineDetector::DetectManual(const CChromData& data)
{
    size_t nPoints = data.GetPointCount();
    std::vector<double> baseline(nPoints, 0.0);
    
    if (m_manualPoints.empty() || nPoints == 0)
        return baseline;
    
    // 按时间排序手动点
    auto sortedPoints = m_manualPoints;
    std::sort(sortedPoints.begin(), sortedPoints.end());
    
    const std::vector<double>& times = data.GetTimes();
    
    // 线性插值
    size_t nManualIdx = 0;
    for (size_t i = 0; i < nPoints; i++)
    {
        double dTime = times[i];
        
        // 找到最近的两个手动点
        while (nManualIdx < sortedPoints.size() - 1 && 
               sortedPoints[nManualIdx + 1].first < dTime)
        {
            nManualIdx++;
        }
        
        if (nManualIdx >= sortedPoints.size() - 1)
        {
            baseline[i] = sortedPoints.back().second;
        }
        else
        {
            double t1 = sortedPoints[nManualIdx].first;
            double t2 = sortedPoints[nManualIdx + 1].first;
            double s1 = sortedPoints[nManualIdx].second;
            double s2 = sortedPoints[nManualIdx + 1].second;
            
            if (t2 > t1)
            {
                double dRatio = (dTime - t1) / (t2 - t1);
                baseline[i] = s1 + dRatio * (s2 - s1);
            }
            else
            {
                baseline[i] = s1;
            }
        }
    }
    
    return baseline;
}

void CBaselineDetector::AddManualPoint(double dTime, double dSignal)
{
    m_manualPoints.push_back(std::make_pair(dTime, dSignal));
}

void CBaselineDetector::ClearManualPoints()
{
    m_manualPoints.clear();
}

void CBaselineDetector::PolyFit(const std::vector<double>& x, const std::vector<double>& y, 
                                 int nOrder, std::vector<double>& coeffs)
{
    // 最小二乘多项式拟合
    int n = (int)x.size();
    int m = nOrder + 1;
    
    if (n < m)
    {
        coeffs.assign(m, 0.0);
        return;
    }
    
    // 构建范德蒙矩阵的 X'X 和 X'y
    std::vector<std::vector<double>> XTX(m, std::vector<double>(m, 0.0));
    std::vector<double> XTy(m, 0.0);
    
    for (int i = 0; i < n; i++)
    {
        double xi = 1.0;
        for (int j = 0; j < m; j++)
        {
            double xij = xi;
            for (int k = 0; k < m; k++)
            {
                XTX[j][k] += xij;
                xij *= x[i];
            }
            XTy[j] += xi * y[i];
            xi *= x[i];
        }
    }
    
    // 高斯消元求解
    coeffs.assign(m, 0.0);
    
    for (int i = 0; i < m; i++)
    {
        // 选主元
        int maxRow = i;
        for (int k = i + 1; k < m; k++)
        {
            if (fabs(XTX[k][i]) > fabs(XTX[maxRow][i]))
                maxRow = k;
        }
        std::swap(XTX[i], XTX[maxRow]);
        std::swap(XTy[i], XTy[maxRow]);
        
        // 消元
        for (int k = i + 1; k < m; k++)
        {
            if (fabs(XTX[i][i]) > 1e-10)
            {
                double c = XTX[k][i] / XTX[i][i];
                for (int j = i; j < m; j++)
                {
                    XTX[k][j] -= c * XTX[i][j];
                }
                XTy[k] -= c * XTy[i];
            }
        }
    }
    
    // 回代
    for (int i = m - 1; i >= 0; i--)
    {
        coeffs[i] = XTy[i];
        for (int j = i + 1; j < m; j++)
        {
            coeffs[i] -= XTX[i][j] * coeffs[j];
        }
        if (fabs(XTX[i][i]) > 1e-10)
            coeffs[i] /= XTX[i][i];
        else
            coeffs[i] = 0;
    }
}

double CBaselineDetector::PolyEval(const std::vector<double>& coeffs, double x)
{
    double result = 0;
    double xi = 1.0;
    
    for (size_t i = 0; i < coeffs.size(); i++)
    {
        result += coeffs[i] * xi;
        xi *= x;
    }
    
    return result;
}
