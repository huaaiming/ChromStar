// BaselineDetector.h : 基线检测算法类
//

#pragma once

#include "../App/stdafx.h"
#include "ChromData.h"

// 基线检测方法
enum class EBaselineMethod
{
    Polynomial,         // 多项式拟合
    SNIP,              // 统计敏感非线性迭代峰削波 (SNIP)
    TopHat,            // 形态学Top-Hat变换
    AsLS,              // 非对称最小二乘
    Manual             // 手动指定
};

// 基线检测器类
class CBaselineDetector
{
public:
    CBaselineDetector();
    ~CBaselineDetector();

    // 设置参数
    void SetMethod(EBaselineMethod method) { m_eMethod = method; }
    void SetPolynomialOrder(int nOrder) { m_nPolynomialOrder = nOrder; }
    void SetSNIPIterations(int nIterations) { m_nSNIPIterations = nIterations; }
    void SetSmoothingWindow(int nWindow) { m_nSmoothingWindow = nWindow; }
    void SetLambda(double dLambda) { m_dLambda = dLambda; }  // AsLS参数
    void SetP(double dP) { m_dP = dP; }  // AsLS asymmetry参数
    
    // 检测基线
    std::vector<double> DetectBaseline(const CChromData& data);
    
    // 手动指定基线点
    void AddManualPoint(double dTime, double dSignal);
    void ClearManualPoints();
    
    // 获取基线统计
    double GetBaselineNoise() const { return m_dBaselineNoise; }
    double GetBaselineDrift() const { return m_dBaselineDrift; }

private:
    // 检测方法实现
    std::vector<double> DetectPolynomial(const CChromData& data);
    std::vector<double> DetectSNIP(const CChromData& data);
    std::vector<double> DetectTopHat(const CChromData& data);
    std::vector<double> DetectAsLS(const CChromData& data);
    std::vector<double> DetectManual(const CChromData& data);
    
    // 辅助函数
    void PolyFit(const std::vector<double>& x, const std::vector<double>& y, 
                 int nOrder, std::vector<double>& coeffs);
    double PolyEval(const std::vector<double>& coeffs, double x);
    
private:
    EBaselineMethod m_eMethod;
    int m_nPolynomialOrder;
    int m_nSNIPIterations;
    int m_nSmoothingWindow;
    double m_dLambda;           // AsLS smoothing parameter
    double m_dP;                // AsLS asymmetry parameter
    
    // 手动基线点
    std::vector<std::pair<double, double>> m_manualPoints;
    
    // 统计信息
    double m_dBaselineNoise;
    double m_dBaselineDrift;
};
