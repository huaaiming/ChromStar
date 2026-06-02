// ChromatogramView.cpp : 色谱图视图类的实现
//

#include "../App/stdafx.h"
#include "../App/ChromStarApp.h"
#include "../App/Resource.h"
#include "ChromatogramView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CChromatogramView

IMPLEMENT_DYNCREATE(CChromatogramView, CView)

BEGIN_MESSAGE_MAP(CChromatogramView, CView)
    // 标准打印命令
    ON_COMMAND(ID_FILE_PRINT, &CView::OnFilePrint)
    ON_COMMAND(ID_FILE_PRINT_DIRECT, &CView::OnFilePrint)
    ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CChromatogramView::OnFilePrintPreview)
    ON_WM_CONTEXTMENU()
    ON_WM_RBUTTONUP()
    ON_WM_SIZE()
    ON_WM_MOUSEWHEEL()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_ERASEBKGND()
    ON_WM_KEYDOWN()
END_MESSAGE_MAP()

// CChromatogramView 构造/析构

CChromatogramView::CChromatogramView() noexcept
    : m_dMinTime(0.0)
    , m_dMaxTime(30.0)
    , m_dMinSignal(0.0)
    , m_dMaxSignal(100.0)
    , m_dDataMinTime(0.0)
    , m_dDataMaxTime(30.0)
    , m_dDataMinSignal(0.0)
    , m_dDataMaxSignal(100.0)
    , m_eDisplayMode(EDisplayMode::Normal)
    , m_bShowGrid(TRUE)
    , m_bShowPeaks(TRUE)
    , m_bShowBaseline(TRUE)
    , m_bShowPeakLabels(TRUE)
    , m_bShowRetentionTime(TRUE)
    , m_eMouseMode(EMouseMode::None)
    , m_bMouseDown(FALSE)
    , m_dCursorTime(0.0)
    , m_dCursorSignal(0.0)
    , m_bCursorVisible(FALSE)
    , m_clrBackground(255, 255, 255, 255)
    , m_clrGrid(220, 220, 220)
    , m_clrAxes(0, 0, 0)
    , m_clrData(0, 0, 200)
    , m_clrPeak(200, 100, 100, 100)
    , m_clrBaseline(100, 100, 100)
    , m_clrCursor(255, 0, 0)
    , m_nLeftMargin(60)
    , m_nRightMargin(20)
    , m_nTopMargin(20)
    , m_nBottomMargin(40)
    , m_pBufferBitmap(nullptr)
    , m_pBufferDC(nullptr)
{
}

CChromatogramView::~CChromatogramView()
{
    delete m_pBufferBitmap;
    delete m_pBufferDC;
}

BOOL CChromatogramView::PreCreateWindow(CREATESTRUCT& cs)
{
    return CView::PreCreateWindow(cs);
}

void CChromatogramView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    
    // 初始化显示范围
    ZoomFit();
}

// CChromatogramView 绘图

void CChromatogramView::OnDraw(CDC* pDC)
{
    CChromDoc* pDoc = GetDocument();
    ASSERT_VALID(pDoc);
    if (!pDoc)
        return;

    CRect rcClient;
    GetClientRect(&rcClient);
    
    // 使用GDI+绘图
    Gdiplus::Graphics graphics(pDC->GetSafeHdc());
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    
    // 绘制色谱图
    DrawChromatogram(graphics, rcClient);
}

void CChromatogramView::DrawChromatogram(Gdiplus::Graphics& graphics, const CRect& rcClient)
{
    // 绘制背景
    Gdiplus::SolidBrush brushBackground(m_clrBackground);
    graphics.FillRectangle(&brushBackground, rcClient.left, rcClient.top, 
        rcClient.Width(), rcClient.Height());
    
    // 获取绘图区域
    CRect rcPlot = GetPlotArea(rcClient);
    
    // 绘制网格
    if (m_bShowGrid)
    {
        DrawGrid(graphics, rcPlot);
    }
    
    // 绘制坐标轴
    DrawAxes(graphics, rcPlot);
    
    // 绘制基线
    if (m_bShowBaseline)
    {
        DrawBaseline(graphics, rcPlot);
    }
    
    // 绘制数据
    DrawData(graphics, rcPlot);
    
    // 绘制峰
    if (m_bShowPeaks)
    {
        DrawPeaks(graphics, rcPlot);
    }
    
    // 绘制光标
    if (m_bCursorVisible)
    {
        DrawCursor(graphics, rcPlot);
    }
}

void CChromatogramView::DrawGrid(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    Gdiplus::Pen penGrid(m_clrGrid, 1.0f);
    penGrid.SetDashStyle(Gdiplus::DashStyleDot);
    
    // 计算合适的网格间隔
    double dTimeRange = m_dMaxTime - m_dMinTime;
    double dSignalRange = m_dMaxSignal - m_dMinSignal;
    
    // 时间轴网格（自动计算合适的间隔）
    double dTimeStep = pow(10, floor(log10(dTimeRange / 5)));
    if (dTimeRange / dTimeStep > 10) dTimeStep *= 2;
    if (dTimeRange / dTimeStep < 4) dTimeStep /= 2;
    
    double dTimeStart = ceil(m_dMinTime / dTimeStep) * dTimeStep;
    for (double t = dTimeStart; t <= m_dMaxTime; t += dTimeStep)
    {
        CPoint pt = DataToScreen(t, m_dMinSignal);
        graphics.DrawLine(&penGrid, pt.x, rcPlot.top, pt.x, rcPlot.bottom);
    }
    
    // 信号轴网格
    double dSignalStep = pow(10, floor(log10(dSignalRange / 5)));
    if (dSignalRange / dSignalStep > 10) dSignalStep *= 2;
    if (dSignalRange / dSignalStep < 4) dSignalStep /= 2;
    
    double dSignalStart = ceil(m_dMinSignal / dSignalStep) * dSignalStep;
    for (double s = dSignalStart; s <= m_dMaxSignal; s += dSignalStep)
    {
        CPoint pt = DataToScreen(m_dMinTime, s);
        graphics.DrawLine(&penGrid, rcPlot.left, pt.y, rcPlot.right, pt.y);
    }
}

void CChromatogramView::DrawAxes(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    Gdiplus::Pen penAxes(m_clrAxes, 1.5f);
    Gdiplus::SolidBrush brushText(m_clrAxes);
    Gdiplus::Font font(L"Arial", 9);
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    
    // 绘制坐标轴线
    graphics.DrawLine(&penAxes, rcPlot.left, rcPlot.bottom, rcPlot.right, rcPlot.bottom);  // X轴
    graphics.DrawLine(&penAxes, rcPlot.left, rcPlot.top, rcPlot.left, rcPlot.bottom);      // Y轴
    
    // 计算刻度间隔
    double dTimeRange = m_dMaxTime - m_dMinTime;
    double dSignalRange = m_dMaxSignal - m_dMinSignal;
    
    double dTimeStep = pow(10, floor(log10(dTimeRange / 5)));
    if (dTimeRange / dTimeStep > 10) dTimeStep *= 2;
    if (dTimeRange / dTimeStep < 4) dTimeStep /= 2;
    
    double dSignalStep = pow(10, floor(log10(dSignalRange / 5)));
    if (dSignalRange / dSignalStep > 10) dSignalStep *= 2;
    if (dSignalRange / dSignalStep < 4) dSignalStep /= 2;
    
    // 绘制X轴刻度和标签
    double dTimeStart = ceil(m_dMinTime / dTimeStep) * dTimeStep;
    for (double t = dTimeStart; t <= m_dMaxTime; t += dTimeStep)
    {
        CPoint pt = DataToScreen(t, m_dMinSignal);
        
        // 刻度线
        graphics.DrawLine(&penAxes, pt.x, rcPlot.bottom, pt.x, rcPlot.bottom + 5);
        
        // 标签
        CString strLabel;
        FormatAxisLabel(strLabel, t, TRUE);
        
        Gdiplus::RectF rcLabel((Gdiplus::REAL)(pt.x - 30), (Gdiplus::REAL)(rcPlot.bottom + 8), 60, 20);
        graphics.DrawString(CT2W(strLabel), -1, &font, rcLabel, &format, &brushText);
    }
    
    // 绘制Y轴刻度和标签
    format.SetAlignment(Gdiplus::StringAlignmentFar);
    double dSignalStart = ceil(m_dMinSignal / dSignalStep) * dSignalStep;
    for (double s = dSignalStart; s <= m_dMaxSignal; s += dSignalStep)
    {
        CPoint pt = DataToScreen(m_dMinTime, s);
        
        // 刻度线
        graphics.DrawLine(&penAxes, rcPlot.left - 5, pt.y, rcPlot.left, pt.y);
        
        // 标签
        CString strLabel;
        FormatAxisLabel(strLabel, s, FALSE);
        
        Gdiplus::RectF rcLabel((Gdiplus::REAL)(rcPlot.left - 55), (Gdiplus::REAL)(pt.y - 8), 50, 16);
        graphics.DrawString(CT2W(strLabel), -1, &font, rcLabel, &format, &brushText);
    }
    
    // 绘制轴标题
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::Font fontTitle(L"Arial", 10, Gdiplus::FontStyleBold);
    
    // X轴标题
    Gdiplus::RectF rcXTitle((Gdiplus::REAL)rcPlot.left, (Gdiplus::REAL)(rcPlot.bottom + 25), 
        (Gdiplus::REAL)rcPlot.Width(), 20);
    graphics.DrawString(L"时间 (分钟)", -1, &fontTitle, rcXTitle, &format, &brushText);
    
    // Y轴标题（需要旋转）
    Gdiplus::Matrix matrix;
    matrix.RotateAt(-90, Gdiplus::PointF((Gdiplus::REAL)(rcPlot.left - 45), 
        (Gdiplus::REAL)(rcPlot.top + rcPlot.Height() / 2)));
    graphics.SetTransform(&matrix);
    
    Gdiplus::RectF rcYTitle((Gdiplus::REAL)(rcPlot.left - 55), 
        (Gdiplus::REAL)(rcPlot.top + rcPlot.Height() / 2 - 50), 100, 20);
    graphics.DrawString(L"信号 (mV)", -1, &fontTitle, rcYTitle, &format, &brushText);
    
    graphics.ResetTransform();
}

void CChromatogramView::DrawData(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    CChromDoc* pDoc = GetDocument();
    if (!pDoc)
        return;
    
    const CChromData* pData = pDoc->GetChromData();
    if (!pData || pData->GetPointCount() < 2)
        return;
    
    // 创建数据点数组
    std::vector<Gdiplus::PointF> points;
    points.reserve(pData->GetPointCount());
    
    // 设置裁剪区域
    graphics.SetClip(Gdiplus::Rect(rcPlot.left, rcPlot.top, rcPlot.Width(), rcPlot.Height()));
    
    // 转换数据点到屏幕坐标
    for (size_t i = 0; i < pData->GetPointCount(); i++)
    {
        double dTime = pData->GetTime(i);
        double dSignal = pData->GetSignal(i);
        
        // 只处理显示范围内的点
        if (dTime >= m_dMinTime && dTime <= m_dMaxTime)
        {
            CPoint pt = DataToScreen(dTime, dSignal);
            points.push_back(Gdiplus::PointF((Gdiplus::REAL)pt.x, (Gdiplus::REAL)pt.y));
        }
    }
    
    if (points.size() >= 2)
    {
        Gdiplus::Pen penData(m_clrData, 1.5f);
        graphics.DrawLines(&penData, points.data(), (INT)points.size());
    }
    
    graphics.ResetClip();
}

void CChromatogramView::DrawPeaks(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    CChromDoc* pDoc = GetDocument();
    if (!pDoc)
        return;
    
    const std::vector<CPeakData>& peaks = pDoc->GetPeaks();
    if (peaks.empty())
        return;
    
    graphics.SetClip(Gdiplus::Rect(rcPlot.left, rcPlot.top, rcPlot.Width(), rcPlot.Height()));
    
    Gdiplus::SolidBrush brushPeak(m_clrPeak);
    Gdiplus::Pen penPeak(Gdiplus::Color(255, 150, 100, 100), 1.0f);
    
    for (const auto& peak : peaks)
    {
        // 检查峰是否在显示范围内
        if (peak.dEndTime < m_dMinTime || peak.dStartTime > m_dMaxTime)
            continue;
        
        // 创建峰填充区域
        std::vector<Gdiplus::PointF> peakPoints;
        
        // 起点（基线上）
        CPoint ptStart = DataToScreen(peak.dStartTime, peak.dBaselineStart);
        peakPoints.push_back(Gdiplus::PointF((Gdiplus::REAL)ptStart.x, (Gdiplus::REAL)ptStart.y));
        
        // 从色谱数据中获取峰形状
        const CChromData* pData = pDoc->GetChromData();
        for (size_t i = 0; i < pData->GetPointCount(); i++)
        {
            double dTime = pData->GetTime(i);
            if (dTime >= peak.dStartTime && dTime <= peak.dEndTime)
            {
                CPoint pt = DataToScreen(dTime, pData->GetSignal(i));
                peakPoints.push_back(Gdiplus::PointF((Gdiplus::REAL)pt.x, (Gdiplus::REAL)pt.y));
            }
        }
        
        // 终点（基线上）
        CPoint ptEnd = DataToScreen(peak.dEndTime, peak.dBaselineEnd);
        peakPoints.push_back(Gdiplus::PointF((Gdiplus::REAL)ptEnd.x, (Gdiplus::REAL)ptEnd.y));
        
        // 填充峰区域
        if (peakPoints.size() >= 3)
        {
            graphics.FillPolygon(&brushPeak, peakPoints.data(), (INT)peakPoints.size());
            graphics.DrawPolygon(&penPeak, peakPoints.data(), (INT)peakPoints.size());
        }
        
        // 绘制峰顶标记
        CPoint ptPeak = DataToScreen(peak.dPeakTime, peak.dPeakHeight + peak.dBaselineStart);
        Gdiplus::Pen penMarker(Gdiplus::Color(255, 200, 0, 0), 2.0f);
        graphics.DrawLine(&penMarker, ptPeak.x - 3, ptPeak.y - 3, ptPeak.x + 3, ptPeak.y + 3);
        graphics.DrawLine(&penMarker, ptPeak.x - 3, ptPeak.y + 3, ptPeak.x + 3, ptPeak.y - 3);
    }
    
    // 绘制峰标签
    if (m_bShowPeakLabels)
    {
        DrawPeakLabels(graphics, rcPlot);
    }
    
    graphics.ResetClip();
}

void CChromatogramView::DrawPeakLabels(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    CChromDoc* pDoc = GetDocument();
    if (!pDoc)
        return;
    
    const std::vector<CPeakData>& peaks = pDoc->GetPeaks();
    
    Gdiplus::Font font(L"Arial", 8);
    Gdiplus::SolidBrush brushText(Gdiplus::Color(255, 0, 0, 0));
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    
    int nPeakNum = 1;
    for (const auto& peak : peaks)
    {
        if (peak.dEndTime < m_dMinTime || peak.dStartTime > m_dMaxTime)
        {
            nPeakNum++;
            continue;
        }
        
        CPoint ptPeak = DataToScreen(peak.dPeakTime, peak.dPeakHeight + peak.dBaselineStart);
        
        // 标签位置（峰顶上方）
        CString strLabel;
        if (!peak.strCompoundName.IsEmpty())
        {
            strLabel = peak.strCompoundName;
        }
        else
        {
            strLabel.Format(_T("%d"), nPeakNum);
        }
        
        Gdiplus::RectF rcLabel((Gdiplus::REAL)(ptPeak.x - 30), (Gdiplus::REAL)(ptPeak.y - 20), 60, 16);
        graphics.DrawString(CT2W(strLabel), -1, &font, rcLabel, &format, &brushText);
        
        // 保留时间标签
        if (m_bShowRetentionTime)
        {
            strLabel.Format(_T("%.2f"), peak.dPeakTime);
            Gdiplus::RectF rcRT((Gdiplus::REAL)(ptPeak.x - 30), (Gdiplus::REAL)(ptPeak.y - 35), 60, 16);
            graphics.DrawString(CT2W(strLabel), -1, &font, rcRT, &format, &brushText);
        }
        
        nPeakNum++;
    }
}

void CChromatogramView::DrawBaseline(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    // 绘制零基线
    CPoint ptStart = DataToScreen(m_dMinTime, 0);
    CPoint ptEnd = DataToScreen(m_dMaxTime, 0);
    
    Gdiplus::Pen penBaseline(m_clrBaseline, 1.0f);
    penBaseline.SetDashStyle(Gdiplus::DashStyleDash);
    
    graphics.DrawLine(&penBaseline, ptStart.x, ptStart.y, ptEnd.x, ptEnd.y);
}

void CChromatogramView::DrawCursor(Gdiplus::Graphics& graphics, const CRect& rcPlot)
{
    CPoint ptCursor = DataToScreen(m_dCursorTime, m_dCursorSignal);
    
    if (ptCursor.x < rcPlot.left || ptCursor.x > rcPlot.right)
        return;
    
    Gdiplus::Pen penCursor(m_clrCursor, 1.0f);
    penCursor.SetDashStyle(Gdiplus::DashStyleDash);
    
    // 垂直线
    graphics.DrawLine(&penCursor, ptCursor.x, rcPlot.top, ptCursor.x, rcPlot.bottom);
    
    // 水平线
    graphics.DrawLine(&penCursor, rcPlot.left, ptCursor.y, rcPlot.right, ptCursor.y);
    
    // 光标位置信息
    Gdiplus::Font font(L"Arial", 9, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush brushText(m_clrCursor);
    
    CString strInfo;
    strInfo.Format(_T("T=%.3f min, S=%.2f"), m_dCursorTime, m_dCursorSignal);
    
    Gdiplus::RectF rcInfo((Gdiplus::REAL)(ptCursor.x + 5), (Gdiplus::REAL)(ptCursor.y - 20), 150, 20);
    graphics.DrawString(CT2W(strInfo), -1, &font, rcInfo, nullptr, &brushText);
}

CRect CChromatogramView::GetPlotArea(const CRect& rcClient) const
{
    CRect rcPlot = rcClient;
    rcPlot.left += m_nLeftMargin;
    rcPlot.right -= m_nRightMargin;
    rcPlot.top += m_nTopMargin;
    rcPlot.bottom -= m_nBottomMargin;
    return rcPlot;
}

CPoint CChromatogramView::DataToScreen(double dTime, double dSignal) const
{
    CRect rcClient;
    GetClientRect(&rcClient);
    CRect rcPlot = GetPlotArea(rcClient);
    
    double dTimeRange = m_dMaxTime - m_dMinTime;
    double dSignalRange = m_dMaxSignal - m_dMinSignal;
    
    CPoint pt;
    if (dTimeRange > 0)
        pt.x = rcPlot.left + (int)((dTime - m_dMinTime) / dTimeRange * rcPlot.Width());
    else
        pt.x = rcPlot.left;
    
    if (dSignalRange > 0)
        pt.y = rcPlot.bottom - (int)((dSignal - m_dMinSignal) / dSignalRange * rcPlot.Height());
    else
        pt.y = rcPlot.bottom;
    
    return pt;
}

void CChromatogramView::ScreenToData(const CPoint& pt, double& dTime, double& dSignal) const
{
    CRect rcClient;
    GetClientRect(&rcClient);
    CRect rcPlot = GetPlotArea(rcClient);
    
    double dTimeRange = m_dMaxTime - m_dMinTime;
    double dSignalRange = m_dMaxSignal - m_dMinSignal;
    
    if (rcPlot.Width() > 0)
        dTime = m_dMinTime + (pt.x - rcPlot.left) * dTimeRange / rcPlot.Width();
    else
        dTime = m_dMinTime;
    
    if (rcPlot.Height() > 0)
        dSignal = m_dMinSignal + (rcPlot.bottom - pt.y) * dSignalRange / rcPlot.Height();
    else
        dSignal = m_dMinSignal;
}

void CChromatogramView::FormatAxisLabel(CString& str, double dValue, BOOL bTimeAxis)
{
    if (fabs(dValue) < 0.001)
        str = _T("0");
    else if (fabs(dValue) >= 1000)
        str.Format(_T("%.0f"), dValue);
    else if (fabs(dValue) >= 100)
        str.Format(_T("%.1f"), dValue);
    else if (fabs(dValue) >= 10)
        str.Format(_T("%.2f"), dValue);
    else
        str.Format(_T("%.3f"), dValue);
}

// 缩放和平移操作

void CChromatogramView::ZoomIn()
{
    double dTimeMid = (m_dMinTime + m_dMaxTime) / 2;
    double dSignalMid = (m_dMinSignal + m_dMaxSignal) / 2;
    double dTimeRange = (m_dMaxTime - m_dMinTime) / 1.5;
    double dSignalRange = (m_dMaxSignal - m_dMinSignal) / 1.5;
    
    m_dMinTime = dTimeMid - dTimeRange / 2;
    m_dMaxTime = dTimeMid + dTimeRange / 2;
    m_dMinSignal = dSignalMid - dSignalRange / 2;
    m_dMaxSignal = dSignalMid + dSignalRange / 2;
    
    Invalidate();
}

void CChromatogramView::ZoomOut()
{
    double dTimeMid = (m_dMinTime + m_dMaxTime) / 2;
    double dSignalMid = (m_dMinSignal + m_dMaxSignal) / 2;
    double dTimeRange = (m_dMaxTime - m_dMinTime) * 1.5;
    double dSignalRange = (m_dMaxSignal - m_dMinSignal) * 1.5;
    
    m_dMinTime = dTimeMid - dTimeRange / 2;
    m_dMaxTime = dTimeMid + dTimeRange / 2;
    m_dMinSignal = dSignalMid - dSignalRange / 2;
    m_dMaxSignal = dSignalMid + dSignalRange / 2;
    
    Invalidate();
}

void CChromatogramView::ZoomFit()
{
    CChromDoc* pDoc = GetDocument();
    if (!pDoc)
        return;
    
    const CChromData* pData = pDoc->GetChromData();
    if (!pData || pData->GetPointCount() == 0)
    {
        // 默认范围
        m_dMinTime = 0;
        m_dMaxTime = 30;
        m_dMinSignal = 0;
        m_dMaxSignal = 100;
    }
    else
    {
        pData->GetDataRange(m_dDataMinTime, m_dDataMaxTime, m_dDataMinSignal, m_dDataMaxSignal);
        
        // 添加一些边距
        double dTimeMargin = (m_dDataMaxTime - m_dDataMinTime) * 0.05;
        double dSignalMargin = (m_dDataMaxSignal - m_dDataMinSignal) * 0.1;
        
        m_dMinTime = m_dDataMinTime - dTimeMargin;
        m_dMaxTime = m_dDataMaxTime + dTimeMargin;
        m_dMinSignal = m_dDataMinSignal - dSignalMargin;
        m_dMaxSignal = m_dDataMaxSignal + dSignalMargin;
        
        // 确保最小值不小于0
        if (m_dMinTime < 0) m_dMinTime = 0;
        if (m_dMinSignal < 0) m_dMinSignal = 0;
    }
    
    Invalidate();
}

void CChromatogramView::ZoomRect(const CRect& rect)
{
    double dMinTime, dMaxTime, dMinSignal, dMaxSignal;
    
    ScreenToData(rect.TopLeft(), dMinTime, dMaxSignal);
    ScreenToData(rect.BottomRight(), dMaxTime, dMinSignal);
    
    if (dMaxTime > dMinTime && dMaxSignal > dMinSignal)
    {
        m_dMinTime = dMinTime;
        m_dMaxTime = dMaxTime;
        m_dMinSignal = dMinSignal;
        m_dMaxSignal = dMaxSignal;
        Invalidate();
    }
}

void CChromatogramView::SetZoomRange(double dMinTime, double dMaxTime, double dMinSignal, double dMaxSignal)
{
    m_dMinTime = dMinTime;
    m_dMaxTime = dMaxTime;
    m_dMinSignal = dMinSignal;
    m_dMaxSignal = dMaxSignal;
    Invalidate();
}

void CChromatogramView::Pan(int dx, int dy)
{
    CRect rcClient;
    GetClientRect(&rcClient);
    CRect rcPlot = GetPlotArea(rcClient);
    
    double dTimeRange = m_dMaxTime - m_dMinTime;
    double dSignalRange = m_dMaxSignal - m_dMinSignal;
    
    double dTimeDelta = -dx * dTimeRange / rcPlot.Width();
    double dSignalDelta = dy * dSignalRange / rcPlot.Height();
    
    m_dMinTime += dTimeDelta;
    m_dMaxTime += dTimeDelta;
    m_dMinSignal += dSignalDelta;
    m_dMaxSignal += dSignalDelta;
    
    Invalidate();
}

// CChromatogramView 打印

void CChromatogramView::OnFilePrintPreview()
{
#ifndef SHARED_HANDLERS
    AFXPrintPreview(this);
#endif
}

BOOL CChromatogramView::OnPreparePrinting(CPrintInfo* pInfo)
{
    return DoPreparePrinting(pInfo);
}

void CChromatogramView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
}

void CChromatogramView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
}

void CChromatogramView::OnRButtonUp(UINT /* nFlags */, CPoint point)
{
    ClientToScreen(&point);
    OnContextMenu(this, point);
}

void CChromatogramView::OnContextMenu(CWnd* /* pWnd */, CPoint point)
{
#ifndef SHARED_HANDLERS
    theApp.GetContextMenuManager()->ShowPopupMenu(IDR_MAINFRAME, point.x, point.y, this, TRUE);
#endif
}

// CChromatogramView 诊断

#ifdef _DEBUG
void CChromatogramView::AssertValid() const
{
    CView::AssertValid();
}

void CChromatogramView::Dump(CDumpContext& dc) const
{
    CView::Dump(dc);
}

CChromDoc* CChromatogramView::GetDocument() const
{
    ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CChromDoc)));
    return (CChromDoc*)m_pDocument;
}
#endif //_DEBUG

// CChromatogramView 消息处理程序

void CChromatogramView::OnSize(UINT nType, int cx, int cy)
{
    CView::OnSize(nType, cx, cy);
    Invalidate();
}

BOOL CChromatogramView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    if (zDelta > 0)
        ZoomIn();
    else
        ZoomOut();
    
    return CView::OnMouseWheel(nFlags, zDelta, pt);
}

void CChromatogramView::OnLButtonDown(UINT nFlags, CPoint point)
{
    m_ptMouseDown = point;
    m_bMouseDown = TRUE;
    
    if (nFlags & MK_CONTROL)
    {
        m_eMouseMode = EMouseMode::ZoomRect;
    }
    else
    {
        m_eMouseMode = EMouseMode::Pan;
    }
    
    SetCapture();
    CView::OnLButtonDown(nFlags, point);
}

void CChromatogramView::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (m_bMouseDown)
    {
        if (m_eMouseMode == EMouseMode::ZoomRect)
        {
            CRect rect(m_ptMouseDown, point);
            rect.NormalizeRect();
            if (rect.Width() > 10 && rect.Height() > 10)
            {
                ZoomRect(rect);
            }
        }
        
        m_bMouseDown = FALSE;
        m_eMouseMode = EMouseMode::None;
        ReleaseCapture();
    }
    
    CView::OnLButtonUp(nFlags, point);
}

void CChromatogramView::OnMouseMove(UINT nFlags, CPoint point)
{
    // 更新光标位置
    ScreenToData(point, m_dCursorTime, m_dCursorSignal);
    m_bCursorVisible = TRUE;
    
    if (m_bMouseDown)
    {
        if (m_eMouseMode == EMouseMode::Pan)
        {
            int dx = point.x - m_ptMouseCurrent.x;
            int dy = point.y - m_ptMouseCurrent.y;
            Pan(dx, dy);
        }
        else if (m_eMouseMode == EMouseMode::ZoomRect)
        {
            // 绘制选择框
            Invalidate();
        }
    }
    
    m_ptMouseCurrent = point;
    Invalidate();
    
    CView::OnMouseMove(nFlags, point);
}

BOOL CChromatogramView::OnEraseBkgnd(CDC* pDC)
{
    // 禁用背景擦除以防止闪烁
    return TRUE;
}

void CChromatogramView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    switch (nChar)
    {
    case VK_ADD:
    case VK_OEM_PLUS:
        ZoomIn();
        break;
    case VK_SUBTRACT:
    case VK_OEM_MINUS:
        ZoomOut();
        break;
    case VK_HOME:
        ZoomFit();
        break;
    case VK_LEFT:
        Pan(20, 0);
        break;
    case VK_RIGHT:
        Pan(-20, 0);
        break;
    case VK_UP:
        Pan(0, 20);
        break;
    case VK_DOWN:
        Pan(0, -20);
        break;
    }
    
    CView::OnKeyDown(nChar, nRepCnt, nFlags);
}
