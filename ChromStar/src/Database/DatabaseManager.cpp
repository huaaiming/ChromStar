// DatabaseManager.cpp : 数据库管理类实现
//

#include "../App/stdafx.h"
#include "DatabaseManager.h"
#include "sqlite3.h"

// 全局数据库实例
static CDatabaseManager g_database;

CDatabaseManager& GetDatabase()
{
    return g_database;
}

CDatabaseManager::CDatabaseManager()
    : m_pDB(nullptr)
{
}

CDatabaseManager::~CDatabaseManager()
{
    Close();
}

BOOL CDatabaseManager::Open(LPCTSTR lpszFilePath)
{
    if (m_pDB)
        Close();
    
    CStringA strPathA(lpszFilePath);
    
    int rc = sqlite3_open(strPathA, &m_pDB);
    if (rc != SQLITE_OK)
    {
        m_strLastError.Format(_T("无法打开数据库: %S"), sqlite3_errmsg(m_pDB));
        m_pDB = nullptr;
        return FALSE;
    }
    
    m_strFilePath = lpszFilePath;
    return TRUE;
}

void CDatabaseManager::Close()
{
    if (m_pDB)
    {
        sqlite3_close(m_pDB);
        m_pDB = nullptr;
    }
    m_strFilePath.Empty();
}

BOOL CDatabaseManager::Create(LPCTSTR lpszFilePath)
{
    // 先打开（会创建新文件）
    if (!Open(lpszFilePath))
        return FALSE;
    
    // 创建表结构
    if (!CreateTables())
    {
        Close();
        DeleteFile(lpszFilePath);
        return FALSE;
    }
    
    return TRUE;
}

BOOL CDatabaseManager::CreateTables()
{
    // 样品表
    const char* sqlSamples = 
        "CREATE TABLE IF NOT EXISTS samples ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  sample_name TEXT NOT NULL,"
        "  sample_id TEXT,"
        "  method_name TEXT,"
        "  analysis_time DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "  operator TEXT,"
        "  injection_volume REAL DEFAULT 1.0,"
        "  dilution_factor REAL DEFAULT 1.0,"
        "  vial_number INTEGER DEFAULT 1,"
        "  data_file_path TEXT,"
        "  notes TEXT"
        ");";
    
    // 结果表
    const char* sqlResults = 
        "CREATE TABLE IF NOT EXISTS results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  sample_id INTEGER REFERENCES samples(id) ON DELETE CASCADE,"
        "  peak_number INTEGER,"
        "  compound_name TEXT,"
        "  retention_time REAL,"
        "  area REAL,"
        "  height REAL,"
        "  area_percent REAL,"
        "  concentration REAL,"
        "  amount REAL"
        ");";
    
    // 方法表
    const char* sqlMethods = 
        "CREATE TABLE IF NOT EXISTS methods ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  method_name TEXT UNIQUE NOT NULL,"
        "  sampling_rate REAL DEFAULT 10.0,"
        "  run_time REAL DEFAULT 30.0,"
        "  description TEXT,"
        "  created_time DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "  modified_time DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "  params_xml TEXT"
        ");";
    
    // 化合物表
    const char* sqlCompounds = 
        "CREATE TABLE IF NOT EXISTS compounds ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  compound_name TEXT NOT NULL,"
        "  retention_time REAL,"
        "  retention_window REAL DEFAULT 0.1,"
        "  response_factor REAL DEFAULT 1.0"
        ");";
    
    // 校准表
    const char* sqlCalibration = 
        "CREATE TABLE IF NOT EXISTS calibration ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  compound_id INTEGER REFERENCES compounds(id) ON DELETE CASCADE,"
        "  concentration REAL,"
        "  area REAL,"
        "  height REAL"
        ");";
    
    // 索引
    const char* sqlIndexes = 
        "CREATE INDEX IF NOT EXISTS idx_samples_name ON samples(sample_name);"
        "CREATE INDEX IF NOT EXISTS idx_results_sample ON results(sample_id);"
        "CREATE INDEX IF NOT EXISTS idx_methods_name ON methods(method_name);";
    
    if (!ExecuteSQL(CString(sqlSamples))) return FALSE;
    if (!ExecuteSQL(CString(sqlResults))) return FALSE;
    if (!ExecuteSQL(CString(sqlMethods))) return FALSE;
    if (!ExecuteSQL(CString(sqlCompounds))) return FALSE;
    if (!ExecuteSQL(CString(sqlCalibration))) return FALSE;
    if (!ExecuteSQL(CString(sqlIndexes))) return FALSE;
    
    return TRUE;
}

BOOL CDatabaseManager::ExecuteSQL(LPCTSTR lpszSQL)
{
    if (!m_pDB)
        return FALSE;
    
    CStringA sqlA(lpszSQL);
    char* errmsg = nullptr;
    
    int rc = sqlite3_exec(m_pDB, sqlA, nullptr, nullptr, &errmsg);
    if (rc != SQLITE_OK)
    {
        if (errmsg)
        {
            m_strLastError.Format(_T("SQL错误: %S"), errmsg);
            sqlite3_free(errmsg);
        }
        return FALSE;
    }
    
    return TRUE;
}

int CDatabaseManager::GetLastInsertID()
{
    if (!m_pDB)
        return 0;
    return (int)sqlite3_last_insert_rowid(m_pDB);
}

CString CDatabaseManager::EscapeString(LPCTSTR lpszStr)
{
    CString str(lpszStr);
    str.Replace(_T("'"), _T("''"));
    return str;
}

int CDatabaseManager::AddSample(const CSampleInfo& sample)
{
    CString sql;
    sql.Format(
        _T("INSERT INTO samples (sample_name, sample_id, method_name, operator, ")
        _T("injection_volume, dilution_factor, vial_number, data_file_path, notes) ")
        _T("VALUES ('%s', '%s', '%s', '%s', %f, %f, %d, '%s', '%s')"),
        (LPCTSTR)EscapeString(sample.strSampleName),
        (LPCTSTR)EscapeString(sample.strSampleID),
        (LPCTSTR)EscapeString(sample.strMethodName),
        (LPCTSTR)EscapeString(sample.strOperator),
        sample.dInjectionVolume,
        sample.dDilutionFactor,
        sample.nVialNumber,
        (LPCTSTR)EscapeString(sample.strDataFilePath),
        (LPCTSTR)EscapeString(sample.strNotes)
    );
    
    if (!ExecuteSQL(sql))
        return 0;
    
    return GetLastInsertID();
}

BOOL CDatabaseManager::UpdateSample(const CSampleInfo& sample)
{
    CString sql;
    sql.Format(
        _T("UPDATE samples SET sample_name='%s', sample_id='%s', method_name='%s', ")
        _T("operator='%s', injection_volume=%f, dilution_factor=%f, vial_number=%d, ")
        _T("data_file_path='%s', notes='%s' WHERE id=%d"),
        (LPCTSTR)EscapeString(sample.strSampleName),
        (LPCTSTR)EscapeString(sample.strSampleID),
        (LPCTSTR)EscapeString(sample.strMethodName),
        (LPCTSTR)EscapeString(sample.strOperator),
        sample.dInjectionVolume,
        sample.dDilutionFactor,
        sample.nVialNumber,
        (LPCTSTR)EscapeString(sample.strDataFilePath),
        (LPCTSTR)EscapeString(sample.strNotes),
        sample.nID
    );
    
    return ExecuteSQL(sql);
}

BOOL CDatabaseManager::DeleteSample(int nSampleID)
{
    // 先删除相关结果
    CString sql;
    sql.Format(_T("DELETE FROM results WHERE sample_id=%d"), nSampleID);
    ExecuteSQL(sql);
    
    // 删除样品
    sql.Format(_T("DELETE FROM samples WHERE id=%d"), nSampleID);
    return ExecuteSQL(sql);
}

BOOL CDatabaseManager::GetSample(int nSampleID, CSampleInfo& sample)
{
    if (!m_pDB)
        return FALSE;
    
    CStringA sql;
    sql.Format("SELECT * FROM samples WHERE id=%d", nSampleID);
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return FALSE;
    
    BOOL bFound = FALSE;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        sample.nID = sqlite3_column_int(stmt, 0);
        sample.strSampleName = CString(sqlite3_column_text(stmt, 1));
        sample.strSampleID = CString(sqlite3_column_text(stmt, 2));
        sample.strMethodName = CString(sqlite3_column_text(stmt, 3));
        // 解析日期时间...
        sample.strOperator = CString(sqlite3_column_text(stmt, 5));
        sample.dInjectionVolume = sqlite3_column_double(stmt, 6);
        sample.dDilutionFactor = sqlite3_column_double(stmt, 7);
        sample.nVialNumber = sqlite3_column_int(stmt, 8);
        sample.strDataFilePath = CString(sqlite3_column_text(stmt, 9));
        sample.strNotes = CString(sqlite3_column_text(stmt, 10));
        bFound = TRUE;
    }
    
    sqlite3_finalize(stmt);
    return bFound;
}

std::vector<CSampleInfo> CDatabaseManager::GetAllSamples()
{
    std::vector<CSampleInfo> samples;
    
    if (!m_pDB)
        return samples;
    
    const char* sql = "SELECT * FROM samples ORDER BY analysis_time DESC";
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return samples;
    
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        CSampleInfo sample;
        sample.nID = sqlite3_column_int(stmt, 0);
        sample.strSampleName = CString(sqlite3_column_text(stmt, 1));
        sample.strSampleID = CString(sqlite3_column_text(stmt, 2));
        sample.strMethodName = CString(sqlite3_column_text(stmt, 3));
        sample.strOperator = CString(sqlite3_column_text(stmt, 5));
        sample.dInjectionVolume = sqlite3_column_double(stmt, 6);
        sample.dDilutionFactor = sqlite3_column_double(stmt, 7);
        sample.nVialNumber = sqlite3_column_int(stmt, 8);
        sample.strDataFilePath = CString(sqlite3_column_text(stmt, 9));
        sample.strNotes = CString(sqlite3_column_text(stmt, 10));
        samples.push_back(sample);
    }
    
    sqlite3_finalize(stmt);
    return samples;
}

std::vector<CSampleInfo> CDatabaseManager::SearchSamples(LPCTSTR lpszKeyword)
{
    std::vector<CSampleInfo> samples;
    
    if (!m_pDB)
        return samples;
    
    CStringA sql;
    CStringA keyword = EscapeString(lpszKeyword);
    sql.Format("SELECT * FROM samples WHERE sample_name LIKE '%%%s%%' OR sample_id LIKE '%%%s%%' "
               "ORDER BY analysis_time DESC", 
               (LPCSTR)(CStringA)keyword, (LPCSTR)(CStringA)keyword);
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return samples;
    
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        CSampleInfo sample;
        sample.nID = sqlite3_column_int(stmt, 0);
        sample.strSampleName = CString(sqlite3_column_text(stmt, 1));
        sample.strSampleID = CString(sqlite3_column_text(stmt, 2));
        sample.strMethodName = CString(sqlite3_column_text(stmt, 3));
        samples.push_back(sample);
    }
    
    sqlite3_finalize(stmt);
    return samples;
}

int CDatabaseManager::AddResult(const CResultInfo& result)
{
    CString sql;
    sql.Format(
        _T("INSERT INTO results (sample_id, peak_number, compound_name, retention_time, ")
        _T("area, height, area_percent, concentration, amount) ")
        _T("VALUES (%d, %d, '%s', %f, %f, %f, %f, %f, %f)"),
        result.nSampleID,
        result.nPeakNumber,
        (LPCTSTR)EscapeString(result.strCompoundName),
        result.dRetentionTime,
        result.dArea,
        result.dHeight,
        result.dAreaPercent,
        result.dConcentration,
        result.dAmount
    );
    
    if (!ExecuteSQL(sql))
        return 0;
    
    return GetLastInsertID();
}

BOOL CDatabaseManager::DeleteResults(int nSampleID)
{
    CString sql;
    sql.Format(_T("DELETE FROM results WHERE sample_id=%d"), nSampleID);
    return ExecuteSQL(sql);
}

std::vector<CResultInfo> CDatabaseManager::GetResults(int nSampleID)
{
    std::vector<CResultInfo> results;
    
    if (!m_pDB)
        return results;
    
    CStringA sql;
    sql.Format("SELECT * FROM results WHERE sample_id=%d ORDER BY peak_number", nSampleID);
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return results;
    
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        CResultInfo result;
        result.nID = sqlite3_column_int(stmt, 0);
        result.nSampleID = sqlite3_column_int(stmt, 1);
        result.nPeakNumber = sqlite3_column_int(stmt, 2);
        result.strCompoundName = CString(sqlite3_column_text(stmt, 3));
        result.dRetentionTime = sqlite3_column_double(stmt, 4);
        result.dArea = sqlite3_column_double(stmt, 5);
        result.dHeight = sqlite3_column_double(stmt, 6);
        result.dAreaPercent = sqlite3_column_double(stmt, 7);
        result.dConcentration = sqlite3_column_double(stmt, 8);
        result.dAmount = sqlite3_column_double(stmt, 9);
        results.push_back(result);
    }
    
    sqlite3_finalize(stmt);
    return results;
}

int CDatabaseManager::AddMethod(const CMethodInfo& method)
{
    CString sql;
    sql.Format(
        _T("INSERT INTO methods (method_name, sampling_rate, run_time, description, params_xml) ")
        _T("VALUES ('%s', %f, %f, '%s', '%s')"),
        (LPCTSTR)EscapeString(method.strMethodName),
        method.dSamplingRate,
        method.dRunTime,
        (LPCTSTR)EscapeString(method.strDescription),
        (LPCTSTR)EscapeString(method.strParamsXML)
    );
    
    if (!ExecuteSQL(sql))
        return 0;
    
    return GetLastInsertID();
}

BOOL CDatabaseManager::UpdateMethod(const CMethodInfo& method)
{
    CString sql;
    sql.Format(
        _T("UPDATE methods SET method_name='%s', sampling_rate=%f, run_time=%f, ")
        _T("description='%s', params_xml='%s', modified_time=CURRENT_TIMESTAMP WHERE id=%d"),
        (LPCTSTR)EscapeString(method.strMethodName),
        method.dSamplingRate,
        method.dRunTime,
        (LPCTSTR)EscapeString(method.strDescription),
        (LPCTSTR)EscapeString(method.strParamsXML),
        method.nID
    );
    
    return ExecuteSQL(sql);
}

BOOL CDatabaseManager::DeleteMethod(int nMethodID)
{
    CString sql;
    sql.Format(_T("DELETE FROM methods WHERE id=%d"), nMethodID);
    return ExecuteSQL(sql);
}

BOOL CDatabaseManager::GetMethod(int nMethodID, CMethodInfo& method)
{
    if (!m_pDB)
        return FALSE;
    
    CStringA sql;
    sql.Format("SELECT * FROM methods WHERE id=%d", nMethodID);
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return FALSE;
    
    BOOL bFound = FALSE;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        method.nID = sqlite3_column_int(stmt, 0);
        method.strMethodName = CString(sqlite3_column_text(stmt, 1));
        method.dSamplingRate = sqlite3_column_double(stmt, 2);
        method.dRunTime = sqlite3_column_double(stmt, 3);
        method.strDescription = CString(sqlite3_column_text(stmt, 4));
        method.strParamsXML = CString(sqlite3_column_text(stmt, 7));
        bFound = TRUE;
    }
    
    sqlite3_finalize(stmt);
    return bFound;
}

BOOL CDatabaseManager::GetMethodByName(LPCTSTR lpszName, CMethodInfo& method)
{
    if (!m_pDB)
        return FALSE;
    
    CStringA sql;
    sql.Format("SELECT * FROM methods WHERE method_name='%s'", (LPCSTR)(CStringA)EscapeString(lpszName));
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return FALSE;
    
    BOOL bFound = FALSE;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        method.nID = sqlite3_column_int(stmt, 0);
        method.strMethodName = CString(sqlite3_column_text(stmt, 1));
        method.dSamplingRate = sqlite3_column_double(stmt, 2);
        method.dRunTime = sqlite3_column_double(stmt, 3);
        method.strDescription = CString(sqlite3_column_text(stmt, 4));
        method.strParamsXML = CString(sqlite3_column_text(stmt, 7));
        bFound = TRUE;
    }
    
    sqlite3_finalize(stmt);
    return bFound;
}

std::vector<CMethodInfo> CDatabaseManager::GetAllMethods()
{
    std::vector<CMethodInfo> methods;
    
    if (!m_pDB)
        return methods;
    
    const char* sql = "SELECT * FROM methods ORDER BY method_name";
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return methods;
    
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        CMethodInfo method;
        method.nID = sqlite3_column_int(stmt, 0);
        method.strMethodName = CString(sqlite3_column_text(stmt, 1));
        method.dSamplingRate = sqlite3_column_double(stmt, 2);
        method.dRunTime = sqlite3_column_double(stmt, 3);
        method.strDescription = CString(sqlite3_column_text(stmt, 4));
        methods.push_back(method);
    }
    
    sqlite3_finalize(stmt);
    return methods;
}

int CDatabaseManager::AddCompound(LPCTSTR lpszName, double dRetentionTime, double dRetentionWindow)
{
    CString sql;
    sql.Format(
        _T("INSERT INTO compounds (compound_name, retention_time, retention_window) ")
        _T("VALUES ('%s', %f, %f)"),
        (LPCTSTR)EscapeString(lpszName),
        dRetentionTime,
        dRetentionWindow
    );
    
    if (!ExecuteSQL(sql))
        return 0;
    
    return GetLastInsertID();
}

BOOL CDatabaseManager::DeleteCompound(int nCompoundID)
{
    CString sql;
    sql.Format(_T("DELETE FROM calibration WHERE compound_id=%d"), nCompoundID);
    ExecuteSQL(sql);
    
    sql.Format(_T("DELETE FROM compounds WHERE id=%d"), nCompoundID);
    return ExecuteSQL(sql);
}

std::vector<std::pair<int, CString>> CDatabaseManager::GetAllCompounds()
{
    std::vector<std::pair<int, CString>> compounds;
    
    if (!m_pDB)
        return compounds;
    
    const char* sql = "SELECT id, compound_name FROM compounds ORDER BY compound_name";
    
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_pDB, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return compounds;
    
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        int nID = sqlite3_column_int(stmt, 0);
        CString strName(sqlite3_column_text(stmt, 1));
        compounds.push_back(std::make_pair(nID, strName));
    }
    
    sqlite3_finalize(stmt);
    return compounds;
}

BOOL CDatabaseManager::Compact()
{
    return ExecuteSQL(_T("VACUUM"));
}

BOOL CDatabaseManager::Backup(LPCTSTR lpszBackupPath)
{
    // 简单的备份：复制文件
    if (!m_pDB || m_strFilePath.IsEmpty())
        return FALSE;
    
    return CopyFile(m_strFilePath, lpszBackupPath, FALSE);
}
