# ChromStar 色谱工作站

专业的Windows色谱数据分析软件，基于C++/MFC开发。

## 功能特性

### 数据采集
- 支持多种数据采集方式：A/D采集卡、串口通信、网络通信
- 内置数据模拟器用于测试
- 实时数据显示和监控
- 可配置的采样率和运行时间

### 色谱图显示
- 高性能GDI+绘图引擎
- 支持缩放、平移、光标追踪
- 多色谱图叠加显示
- 峰区域高亮显示

### 色谱分析
- **基线检测**：多项式拟合、SNIP算法、形态学方法
- **峰检测**：导数法峰检测，自动峰边界识别
- **积分计算**：梯形法面积积分，峰高测量
- **定性分析**：保留时间匹配，化合物识别
- **定量分析**：外标法、内标法、归一化法、校准曲线

### 数据管理
- SQLite嵌入式数据库
- 样品信息管理
- 方法参数管理
- 分析结果存储和查询

## 系统要求

- Windows 10 或更高版本
- Visual Studio 2022
- MFC库（静态链接）

## 项目结构

```
ChromStar/
├── ChromStar.sln                    # Visual Studio 解决方案
├── ChromStar/
│   ├── ChromStar.vcxproj            # 项目文件
│   ├── res/                         # 资源文件
│   │   ├── ChromStar.rc             # 资源脚本
│   │   ├── ChromStar.ico            # 应用程序图标
│   │   └── Toolbar.bmp              # 工具栏图片
│   └── src/
│       ├── App/                     # 应用程序核心
│       │   ├── ChromStarApp.cpp/h   # 应用程序入口
│       │   ├── stdafx.cpp/h         # 预编译头
│       │   └── Resource.h           # 资源ID定义
│       ├── UI/                      # 用户界面
│       │   ├── MainFrm.cpp/h        # 主框架窗口
│       │   ├── ChildFrm.cpp/h       # MDI子窗口
│       │   ├── ChromDoc.cpp/h       # 色谱文档
│       │   ├── ChromatogramView.cpp/h # 色谱图视图
│       │   ├── OutputWnd.cpp/h      # 输出窗口
│       │   └── PropertiesWnd.cpp/h  # 属性窗口
│       ├── Analysis/                # 分析算法
│       │   ├── ChromData.cpp/h      # 色谱数据类
│       │   ├── PeakData.h           # 峰数据结构
│       │   ├── BaselineDetector.cpp/h # 基线检测
│       │   ├── PeakDetector.cpp/h   # 峰检测
│       │   └── Integrator.cpp/h     # 积分定量
│       ├── DataAcq/                 # 数据采集
│       │   ├── DataAcquisition.cpp/h # 采集接口
│       │   └── SimulatorAcquisition.cpp/h # 模拟器
│       └── Database/                # 数据库
│           └── DatabaseManager.cpp/h # SQLite封装
└── Docs/                            # 文档
```

## 编译说明

1. 使用Visual Studio 2022打开 `ChromStar.sln`
2. 选择配置（Debug/Release）和平台（x86/x64）
3. 生成解决方案

### 依赖项

项目需要以下第三方库：
- **SQLite3** - 需要下载sqlite3.c和sqlite3.h添加到项目中
- MFC标准库已静态链接，无需额外配置

### 添加SQLite支持

1. 从 https://www.sqlite.org/download.html 下载 sqlite-amalgamation
2. 将 `sqlite3.c` 和 `sqlite3.h` 复制到项目目录
3. 将 `sqlite3.c` 添加到项目中（需要禁用预编译头）

### 添加图标资源

需要创建以下图标文件：
- `res/ChromStar.ico` - 应用程序图标 (256x256, 48x48, 32x32, 16x16)
- `res/ChromStarDoc.ico` - 文档图标
- `res/Toolbar.bmp` - 工具栏位图 (16x15 每个按钮)

## 使用说明

### 基本操作

1. **新建/打开**：通过文件菜单创建新文档或打开现有色谱数据文件
2. **数据采集**：配置采集参数后点击"开始采集"
3. **分析**：采集完成后执行积分分析
4. **报表**：导出分析结果

### 快捷键

| 快捷键 | 功能 |
|--------|------|
| F5 | 开始采集 |
| F6 | 停止采集 |
| F7 | 执行积分 |
| + | 放大 |
| - | 缩小 |
| Home | 适应窗口 |
| Ctrl+N | 新建 |
| Ctrl+O | 打开 |
| Ctrl+S | 保存 |

### 色谱图交互

- **缩放**：鼠标滚轮或+/-键
- **平移**：鼠标左键拖拽
- **框选缩放**：Ctrl+鼠标左键框选
- **光标**：鼠标移动显示当前位置数据

## 扩展开发

### 添加新的采集设备

1. 继承 `IDataAcquisition` 接口
2. 实现所有虚函数
3. 在 `CDataAcquisitionFactory::Create` 中注册

### 添加新的分析算法

1. 在 `Analysis` 目录下创建新的算法类
2. 参考现有的 `CBaselineDetector` 或 `CPeakDetector` 实现

## 版本历史

- **v1.0** - 初始版本
  - 基本框架
  - 数据模拟器
  - 色谱图显示
  - 峰检测和积分

## 许可证

Copyright (C) 2024

## 联系方式

如有问题或建议，请联系开发团队。
