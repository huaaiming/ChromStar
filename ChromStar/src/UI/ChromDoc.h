// ChromDoc.h : 色谱文档类的接口
//

#pragma once

#include "../App/stdafx.h"
#include "../Analysis/ChromData.h"
#include "../Analysis/PeakData.h"

class CChromDoc : public CDocument
{
protected:
    CChromDoc() noexcept;
    DECLARE_DYNCREATE(CChromDoc)

// 特性
public:
    // 色谱数据
    CChromData* GetChromData() { return &m_chromData; }
    const CChromData* GetChromData() const { return &m_chromData; }
    
    // 峰列表
    std::vector<CPeakData>& GetPeaks() { return m_peaks; }
    const std::vector<CPeakData>& GetPeaks() const { return m_peaks; }
    
    // 方法参数
    double GetSamplingRate() const { return m_dSamplingRate; }
    void SetSamplingRate(double dRate) { m_dSamplingRate = dRate; }
    
    // 分析状态
    BOOL IsIntegrated() const { return m_bIntegrated; }
    void SetIntegrated(BOOL bIntegrated) { m_bIntegrated = bIntegrated; }

// 操作
public:
    // 数据操作
    void ClearData();
    void AddDataPoint(double dTime, double dSignal);
    void ImportData(const std::vector<double>& times, const std::vector<double>& signals);
    
    // 分析操作
    void PerformIntegration();
    void PerformBaselineCorrection();
    void ClearPeaks();

// 重写
public:
    virtual BOOL OnNewDocument() override;
    virtual void Serialize(CArchive& ar) override;
    virtual BOOL OnOpenDocument(LPCTSTR lpszPathName) override;
    virtual BOOL OnSaveDocument(LPCTSTR lpszPathName) override;
#ifdef SHARED_HANDLERS
    virtual void InitializeSearchContent() override;
    virtual void OnDrawThumbnail(CDC& dc, LPRECT lprcBounds) override;
#endif // SHARED_HANDLERS

// 实现
public:
    virtual ~CChromDoc();
#ifdef _DEBUG
    virtual void AssertValid() const override;
    virtual void Dump(CDumpContext& dc) const override;
#endif

protected:
    // 色谱数据
    CChromData m_chromData;
    
    // 峰数据
    std::vector<CPeakData> m_peaks;
    
    // 方法参数
    double m_dSamplingRate;     // 采样率 (Hz)
    double m_dRunTime;          // 运行时间 (分钟)
    CString m_strMethodName;    // 方法名称
    CString m_strSampleName;    // 样品名称
    CString m_strSampleID;      // 样品ID
    
    // 状态标志
    BOOL m_bIntegrated;         // 是否已积分
    BOOL m_bBaselineCorrected;  // 是否已基线校正

// 生成的消息映射函数
protected:
    DECLARE_MESSAGE_MAP()

#ifdef SHARED_HANDLERS
    void SetSearchContent(const CString& value);
#endif // SHARED_HANDLERS
};
