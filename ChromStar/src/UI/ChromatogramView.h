// ChromatogramView.h : 色谱图视图类的接口
// 使用GDI+进行高性能绘图

#pragma once

#include "../App/stdafx.h"
#include "ChromDoc.h"

// 显示模式
enum class EDisplayMode
{
    Normal,         // 普通显示
    Overlay,        // 叠加显示
    Stack           // 堆叠显示
};

// 鼠标操作模式
enum class EMouseMode
{
    None,
    Pan,            // 平移
    ZoomRect,       // 框选缩放
    PeakEdit,       // 峰编辑
    Cursor          // 光标模式
};

class CChromatogramView : public CView
{
protected:
    CChromatogramView() noexcept;
    DECLARE_DYNCREATE(CChromatogramView)

// 特性
public:
    CChromDoc* GetDocument() const;

// 操作
public:
    // 缩放操作
    void ZoomIn();
    void ZoomOut();
    void ZoomFit();
    void ZoomRect(const CRect& rect);
    void SetZoomRange(double dMinTime, double dMaxTime, double dMinSignal, double dMaxSignal);
    
    // 平移操作
    void Pan(int dx, int dy);
    
    // 显示设置
    void SetDisplayMode(EDisplayMode mode) { m_eDisplayMode = mode; Invalidate(); }
    EDisplayMode GetDisplayMode() const { return m_eDisplayMode; }
    
    void SetShowGrid(BOOL bShow) { m_bShowGrid = bShow; Invalidate(); }
    void SetShowPeaks(BOOL bShow) { m_bShowPeaks = bShow; Invalidate(); }
    void SetShowBaseline(BOOL bShow) { m_bShowBaseline = bShow; Invalidate(); }
    
    // 坐标转换
    CPoint DataToScreen(double dTime, double dSignal) const;
    void ScreenToData(const CPoint& pt, double& dTime, double& dSignal) const;

// 重写
public:
    virtual void OnDraw(CDC* pDC) override;
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;
protected:
    virtual void OnInitialUpdate() override;
    virtual BOOL OnPreparePrinting(CPrintInfo* pInfo) override;
    virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo) override;
    virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo) override;

// 实现
public:
    virtual ~CChromatogramView();
#ifdef _DEBUG
    virtual void AssertValid() const override;
    virtual void Dump(CDumpContext& dc) const override;
#endif

protected:
    // 绘图方法
    void DrawChromatogram(Gdiplus::Graphics& graphics, const CRect& rcClient);
    void DrawGrid(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    void DrawAxes(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    void DrawData(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    void DrawPeaks(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    void DrawBaseline(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    void DrawCursor(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    void DrawPeakLabels(Gdiplus::Graphics& graphics, const CRect& rcPlot);
    
    // 辅助方法
    CRect GetPlotArea(const CRect& rcClient) const;
    void UpdateScrollBars();
    void FormatAxisLabel(CString& str, double dValue, BOOL bTimeAxis);

protected:
    // 显示参数
    double m_dMinTime;          // 显示的最小时间
    double m_dMaxTime;          // 显示的最大时间
    double m_dMinSignal;        // 显示的最小信号值
    double m_dMaxSignal;        // 显示的最大信号值
    
    // 全局范围（用于适应视图）
    double m_dDataMinTime;
    double m_dDataMaxTime;
    double m_dDataMinSignal;
    double m_dDataMaxSignal;
    
    // 显示选项
    EDisplayMode m_eDisplayMode;
    BOOL m_bShowGrid;
    BOOL m_bShowPeaks;
    BOOL m_bShowBaseline;
    BOOL m_bShowPeakLabels;
    BOOL m_bShowRetentionTime;
    
    // 鼠标操作
    EMouseMode m_eMouseMode;
    CPoint m_ptMouseDown;
    CPoint m_ptMouseCurrent;
    BOOL m_bMouseDown;
    
    // 光标位置
    double m_dCursorTime;
    double m_dCursorSignal;
    BOOL m_bCursorVisible;
    
    // 颜色设置
    Gdiplus::Color m_clrBackground;
    Gdiplus::Color m_clrGrid;
    Gdiplus::Color m_clrAxes;
    Gdiplus::Color m_clrData;
    Gdiplus::Color m_clrPeak;
    Gdiplus::Color m_clrBaseline;
    Gdiplus::Color m_clrCursor;
    
    // 边距
    int m_nLeftMargin;
    int m_nRightMargin;
    int m_nTopMargin;
    int m_nBottomMargin;
    
    // 双缓冲
    CBitmap* m_pBufferBitmap;
    CDC* m_pBufferDC;

// 生成的消息映射函数
protected:
    afx_msg void OnFilePrintPreview();
    afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG
inline CChromDoc* CChromatogramView::GetDocument() const
   { return reinterpret_cast<CChromDoc*>(m_pDocument); }
#endif
