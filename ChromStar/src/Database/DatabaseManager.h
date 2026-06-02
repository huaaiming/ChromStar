// DatabaseManager.h : 数据库管理类（SQLite封装）
//

#pragma once

#include "../App/stdafx.h"

// 前向声明SQLite结构
struct sqlite3;
struct sqlite3_stmt;

// 样品信息结构
struct CSampleInfo
{
    int nID;
    CString strSampleName;
    CString strSampleID;
    CString strMethodName;
    COleDateTime dtAnalysisTime;
    CString strOperator;
    double dInjectionVolume;
    double dDilutionFactor;
    int nVialNumber;
    CString strDataFilePath;
    CString strNotes;
    
    CSampleInfo() 
        : nID(0), dInjectionVolume(1.0), dDilutionFactor(1.0), nVialNumber(1) {}
};

// 分析结果结构
struct CResultInfo
{
    int nID;
    int nSampleID;
    int nPeakNumber;
    CString strCompoundName;
    double dRetentionTime;
    double dArea;
    double dHeight;
    double dAreaPercent;
    double dConcentration;
    double dAmount;
    
    CResultInfo()
        : nID(0), nSampleID(0), nPeakNumber(0)
        , dRetentionTime(0), dArea(0), dHeight(0)
        , dAreaPercent(0), dConcentration(0), dAmount(0) {}
};

// 方法信息结构
struct CMethodInfo
{
    int nID;
    CString strMethodName;
    double dSamplingRate;
    double dRunTime;
    CString strDescription;
    COleDateTime dtCreated;
    COleDateTime dtModified;
    CString strParamsXML;  // 序列化的方法参数
    
    CMethodInfo()
        : nID(0), dSamplingRate(10.0), dRunTime(30.0) {}
};

// 数据库管理类
class CDatabaseManager
{
public:
    CDatabaseManager();
    ~CDatabaseManager();

    // 数据库连接
    BOOL Open(LPCTSTR lpszFilePath);
    void Close();
    BOOL IsOpen() const { return m_pDB != nullptr; }
    
    // 创建新数据库
    BOOL Create(LPCTSTR lpszFilePath);
    
    // 样品管理
    int AddSample(const CSampleInfo& sample);
    BOOL UpdateSample(const CSampleInfo& sample);
    BOOL DeleteSample(int nSampleID);
    BOOL GetSample(int nSampleID, CSampleInfo& sample);
    std::vector<CSampleInfo> GetAllSamples();
    std::vector<CSampleInfo> SearchSamples(LPCTSTR lpszKeyword);
    
    // 结果管理
    int AddResult(const CResultInfo& result);
    BOOL DeleteResults(int nSampleID);
    std::vector<CResultInfo> GetResults(int nSampleID);
    
    // 方法管理
    int AddMethod(const CMethodInfo& method);
    BOOL UpdateMethod(const CMethodInfo& method);
    BOOL DeleteMethod(int nMethodID);
    BOOL GetMethod(int nMethodID, CMethodInfo& method);
    BOOL GetMethodByName(LPCTSTR lpszName, CMethodInfo& method);
    std::vector<CMethodInfo> GetAllMethods();
    
    // 化合物数据库
    int AddCompound(LPCTSTR lpszName, double dRetentionTime, double dRetentionWindow);
    BOOL DeleteCompound(int nCompoundID);
    std::vector<std::pair<int, CString>> GetAllCompounds();
    
    // 数据库维护
    BOOL Compact();
    BOOL Backup(LPCTSTR lpszBackupPath);
    
    // 错误处理
    CString GetLastError() const { return m_strLastError; }

private:
    // 初始化表结构
    BOOL CreateTables();
    
    // 辅助方法
    BOOL ExecuteSQL(LPCTSTR lpszSQL);
    int GetLastInsertID();
    CString EscapeString(LPCTSTR lpszStr);
    
private:
    sqlite3* m_pDB;
    CString m_strFilePath;
    CString m_strLastError;
};

// 数据库单例访问
CDatabaseManager& GetDatabase();
