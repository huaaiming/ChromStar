// ChildFrm.h : CChildFrame 类的接口
//

#pragma once

#include "../App/stdafx.h"

class CChildFrame : public CMDIChildWndEx
{
    DECLARE_DYNCREATE(CChildFrame)
public:
    CChildFrame() noexcept;

// 特性
public:

// 操作
public:

// 重写
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;

// 实现
public:
    virtual ~CChildFrame();
#ifdef _DEBUG
    virtual void AssertValid() const override;
    virtual void Dump(CDumpContext& dc) const override;
#endif

// 生成的消息映射函数
protected:
    DECLARE_MESSAGE_MAP()
};
