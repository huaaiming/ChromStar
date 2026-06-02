// ChromDoc.cpp : 色谱文档类的实现
//

#include "../App/stdafx.h"
#include "../App/ChromStarApp.h"
#include "../App/Resource.h"
#include "ChromDoc.h"
#include "../Analysis/BaselineDetector.h"
#include "../Analysis/PeakDetector.h"
#include "../Analysis/Integrator.h"

#ifndef SHARED_HANDLERS
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CChromDoc

IMPLEMENT_DYNCREATE(CChromDoc, CDocument)

BEGIN_MESSAGE_MAP(CChromDoc, CDocument)
END_MESSAGE_MAP()


// CChromDoc 构造/析构

CChromDoc::CChromDoc() noexcept
    : m_dSamplingRate(10.0)     // 默认10Hz
    , m_dRunTime(30.0)          // 默认30分钟
    , m_bIntegrated(FALSE)
    , m_bBaselineCorrected(FALSE)
{
}

CChromDoc::~CChromDoc()
{
}

BOOL CChromDoc::OnNewDocument()
{
    if (!CDocument::OnNewDocument())
        return FALSE;

    // 清除现有数据
    ClearData();
    
    // 设置默认参数
    m_dSamplingRate = 10.0;
    m_dRunTime = 30.0;
    m_strMethodName = _T("默认方法");
    m_strSampleName = _T("");
    m_strSampleID = _T("");

    return TRUE;
}

void CChromDoc::ClearData()
{
    m_chromData.Clear();
    m_peaks.clear();
    m_bIntegrated = FALSE;
    m_bBaselineCorrected = FALSE;
}

void CChromDoc::AddDataPoint(double dTime, double dSignal)
{
    m_chromData.AddPoint(dTime, dSignal);
    SetModifiedFlag(TRUE);
}

void CChromDoc::ImportData(const std::vector<double>& times, const std::vector<double>& signals)
{
    ClearData();
    
    if (times.size() != signals.size())
        return;
    
    for (size_t i = 0; i < times.size(); i++)
    {
        m_chromData.AddPoint(times[i], signals[i]);
    }
    
    SetModifiedFlag(TRUE);
    UpdateAllViews(NULL);
}

void CChromDoc::PerformIntegration()
{
    if (m_chromData.GetPointCount() == 0)
        return;
    
    // 先执行基线校正（如果尚未校正）
    if (!m_bBaselineCorrected)
    {
        PerformBaselineCorrection();
    }
    
    // 创建峰检测器
    CPeakDetector peakDetector;
    peakDetector.SetMinPeakHeight(0.01);     // 最小峰高
    peakDetector.SetMinPeakWidth(0.1);       // 最小峰宽（分钟）
    peakDetector.SetSlopeThreshold(0.001);   // 斜率阈值
    
    // 检测峰
    m_peaks = peakDetector.DetectPeaks(m_chromData);
    
    // 创建积分器
    CIntegrator integrator;
    
    // 计算每个峰的面积和高度
    for (auto& peak : m_peaks)
    {
        integrator.IntegratePeak(m_chromData, peak);
    }
    
    m_bIntegrated = TRUE;
    SetModifiedFlag(TRUE);
    UpdateAllViews(NULL);
}

void CChromDoc::PerformBaselineCorrection()
{
    if (m_chromData.GetPointCount() == 0)
        return;
    
    // 创建基线检测器
    CBaselineDetector baselineDetector;
    baselineDetector.SetPolynomialOrder(3);  // 三阶多项式
    
    // 计算基线
    std::vector<double> baseline = baselineDetector.DetectBaseline(m_chromData);
    
    // 从信号中减去基线
    m_chromData.SubtractBaseline(baseline);
    
    m_bBaselineCorrected = TRUE;
    SetModifiedFlag(TRUE);
    UpdateAllViews(NULL);
}

void CChromDoc::ClearPeaks()
{
    m_peaks.clear();
    m_bIntegrated = FALSE;
    SetModifiedFlag(TRUE);
    UpdateAllViews(NULL);
}

// CChromDoc 序列化

void CChromDoc::Serialize(CArchive& ar)
{
    if (ar.IsStoring())
    {
        // 保存版本号
        ar << (DWORD)1;
        
        // 保存方法参数
        ar << m_dSamplingRate;
        ar << m_dRunTime;
        ar << m_strMethodName;
        ar << m_strSampleName;
        ar << m_strSampleID;
        
        // 保存色谱数据
        m_chromData.Serialize(ar);
        
        // 保存峰数据
        ar << (DWORD)m_peaks.size();
        for (const auto& peak : m_peaks)
        {
            ar << peak.dStartTime;
            ar << peak.dPeakTime;
            ar << peak.dEndTime;
            ar << peak.dPeakHeight;
            ar << peak.dArea;
            ar << peak.dBaselineStart;
            ar << peak.dBaselineEnd;
            ar << peak.strCompoundName;
        }
        
        // 保存状态标志
        ar << m_bIntegrated;
        ar << m_bBaselineCorrected;
    }
    else
    {
        // 读取版本号
        DWORD dwVersion;
        ar >> dwVersion;
        
        // 读取方法参数
        ar >> m_dSamplingRate;
        ar >> m_dRunTime;
        ar >> m_strMethodName;
        ar >> m_strSampleName;
        ar >> m_strSampleID;
        
        // 读取色谱数据
        m_chromData.Serialize(ar);
        
        // 读取峰数据
        DWORD dwPeakCount;
        ar >> dwPeakCount;
        m_peaks.resize(dwPeakCount);
        for (DWORD i = 0; i < dwPeakCount; i++)
        {
            ar >> m_peaks[i].dStartTime;
            ar >> m_peaks[i].dPeakTime;
            ar >> m_peaks[i].dEndTime;
            ar >> m_peaks[i].dPeakHeight;
            ar >> m_peaks[i].dArea;
            ar >> m_peaks[i].dBaselineStart;
            ar >> m_peaks[i].dBaselineEnd;
            ar >> m_peaks[i].strCompoundName;
        }
        
        // 读取状态标志
        ar >> m_bIntegrated;
        ar >> m_bBaselineCorrected;
    }
}

BOOL CChromDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
    if (!CDocument::OnOpenDocument(lpszPathName))
        return FALSE;

    // 可以在这里添加自定义的文件格式支持
    // 例如导入 AIA/ANDI CDF 文件等

    return TRUE;
}

BOOL CChromDoc::OnSaveDocument(LPCTSTR lpszPathName)
{
    return CDocument::OnSaveDocument(lpszPathName);
}

#ifdef SHARED_HANDLERS

void CChromDoc::OnDrawThumbnail(CDC& dc, LPRECT lprcBounds)
{
    // 简单的缩略图绘制
    dc.FillSolidRect(lprcBounds, RGB(255, 255, 255));
    
    // 绘制色谱图缩略图
    if (m_chromData.GetPointCount() > 0)
    {
        // TODO: 绘制简化的色谱图
    }
}

void CChromDoc::InitializeSearchContent()
{
    CString strSearchContent;
    strSearchContent.Format(_T("%s %s %s"), 
        (LPCTSTR)m_strMethodName, 
        (LPCTSTR)m_strSampleName, 
        (LPCTSTR)m_strSampleID);
    SetSearchContent(strSearchContent);
}

void CChromDoc::SetSearchContent(const CString& value)
{
    if (value.IsEmpty())
    {
        RemoveChunk(PKEY_Search_Contents.fmtid, PKEY_Search_Contents.pid);
    }
    else
    {
        CMFCFilterChunkValueImpl *pChunk = nullptr;
        ATLTRY(pChunk = new CMFCFilterChunkValueImpl);
        if (pChunk != nullptr)
        {
            pChunk->SetTextValue(PKEY_Search_Contents, value, CHUNK_TEXT);
            SetChunkValue(pChunk);
        }
    }
}

#endif // SHARED_HANDLERS

// CChromDoc 诊断

#ifdef _DEBUG
void CChromDoc::AssertValid() const
{
    CDocument::AssertValid();
}

void CChromDoc::Dump(CDumpContext& dc) const
{
    CDocument::Dump(dc);
}
#endif //_DEBUG
