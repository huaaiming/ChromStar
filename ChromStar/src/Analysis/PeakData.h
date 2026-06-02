// PeakData.h : 峰数据结构
//

#pragma once

#include "../App/stdafx.h"

// 峰类型
enum class EPeakType
{
    Normal,         // 普通峰
    Fronting,       // 前延峰
    Tailing,        // 拖尾峰
    Shoulder,       // 肩峰
    Overlap         // 重叠峰
};

// 峰数据结构
struct CPeakData
{
    // 峰的时间参数
    double dStartTime;      // 峰开始时间（分钟）
    double dPeakTime;       // 峰顶时间（保留时间，分钟）
    double dEndTime;        // 峰结束时间（分钟）
    
    // 峰的基线参数
    double dBaselineStart;  // 起点基线值
    double dBaselineEnd;    // 终点基线值
    
    // 峰的测量参数
    double dPeakHeight;     // 峰高（扣除基线后）
    double dArea;           // 峰面积
    double dWidthHalf;      // 半高宽（分钟）
    double dWidthBase;      // 基线宽（分钟）
    double dAsymmetry;      // 不对称因子
    double dPlates;         // 理论塔板数
    double dResolution;     // 分离度（与前一个峰）
    
    // 定量参数
    double dAreaPercent;    // 面积百分比
    double dHeightPercent;  // 高度百分比
    double dConcentration;  // 浓度
    double dAmount;         // 含量
    
    // 峰识别
    CString strCompoundName;    // 化合物名称
    int nCompoundID;            // 化合物数据库ID
    EPeakType ePeakType;        // 峰类型
    
    // 索引
    size_t nStartIndex;     // 起点数据索引
    size_t nPeakIndex;      // 峰顶数据索引
    size_t nEndIndex;       // 终点数据索引
    
    // 用户标记
    BOOL bManuallyEdited;   // 是否被手动编辑
    BOOL bExcluded;         // 是否排除
    
    // 构造函数
    CPeakData()
        : dStartTime(0), dPeakTime(0), dEndTime(0)
        , dBaselineStart(0), dBaselineEnd(0)
        , dPeakHeight(0), dArea(0)
        , dWidthHalf(0), dWidthBase(0)
        , dAsymmetry(1.0), dPlates(0), dResolution(0)
        , dAreaPercent(0), dHeightPercent(0)
        , dConcentration(0), dAmount(0)
        , nCompoundID(-1)
        , ePeakType(EPeakType::Normal)
        , nStartIndex(0), nPeakIndex(0), nEndIndex(0)
        , bManuallyEdited(FALSE), bExcluded(FALSE)
    {
    }
    
    // 计算峰宽
    double GetWidth() const { return dEndTime - dStartTime; }
    
    // 计算保留时间
    double GetRetentionTime() const { return dPeakTime; }
    
    // 计算基线斜率
    double GetBaselineSlope() const 
    { 
        if (dEndTime > dStartTime)
            return (dBaselineEnd - dBaselineStart) / (dEndTime - dStartTime);
        return 0;
    }
    
    // 获取指定时间点的基线值
    double GetBaselineAt(double dTime) const
    {
        if (dTime <= dStartTime)
            return dBaselineStart;
        if (dTime >= dEndTime)
            return dBaselineEnd;
        
        double dRatio = (dTime - dStartTime) / (dEndTime - dStartTime);
        return dBaselineStart + dRatio * (dBaselineEnd - dBaselineStart);
    }
};

// 峰列表类型
typedef std::vector<CPeakData> CPeakList;
