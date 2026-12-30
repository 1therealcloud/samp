//----------------------------------------------------------
//
//	San Andreas Multiplayer Modification For GTA:SA
//	Copyright 2004-2010 SA-MP Team
//
//----------------------------------------------------------

#include "main.h"
#include "sqlite/sqlite3.h"
#include "../saco/game/modelarray.h"

#ifdef _WIN32
#include "linkpad.h"
PAD6(scrsqlite,0)
#endif

int set_amxstring(AMX *amx,cell amx_addr,const char *source,int max);

extern int iDbLogging;
extern int iDbLogQueries;

typedef struct _SQLiteResult
{
	int nRows;
	int nColumns;
	char **pResults;
	char *szErrMsg;
	int nCurrentRow;
} SQLiteResult;

CModelArray<sqlite3*> DbFiles;
CModelArray<SQLiteResult*> DbResults;

//----------------------------------------------------------

// native DB:db_open(name[])
// 0x482190
static cell AMX_NATIVE_CALL n_db_open(AMX *amx, cell *params)
{
	char *szDBName, szPathName[260];
	sqlite3 *db = NULL;
	int i;

	amx_StrParam(amx, params[1], szDBName);
	const char *szEmpty = "";
	if (szDBName == NULL || szDBName == szEmpty) return 0;

	// the name can't start with a slash
	if (szDBName[0] == '\\' || szDBName[0] == '/') return 0;

	// no ".." in the name
	for (i = 1; szDBName[i] != 0; i++)
	{
		if (szDBName[i-1] == '.' && szDBName[i] == '.') return 0;
	}

	// no ":" in the name
	for (i = 0; szDBName[i] != 0; i++)
	{
		if (szDBName[i] == ':') return 0;
	}

	sprintf(szPathName, "scriptfiles/%s", szDBName);

	if (sqlite3_open(szPathName, &db) != SQLITE_OK)
	{
		if (iDbLogging) logprintf("[Error] Can't open sqlite database %s.", szPathName);
		sqlite3_close(db);
		return 0;
	}

	int iIndex = DbFiles.Insert(db);
	if (iIndex < 0) return 0;
	return iIndex + 1;
}

// native db_close(DB:db)
// 0x4822d0
static cell AMX_NATIVE_CALL n_db_close(AMX *amx, cell *params)
{
	DWORD dwIndex = params[1] - 1;
	sqlite3 *db = DbFiles.Get(dwIndex);
	if (!db)
	{
		if (iDbLogging) logprintf("[Error] db_close: invalid database handle %u", params[1]);
		return 0;
	}

	int iError = sqlite3_close(db);
	DbFiles.Remove(dwIndex);
	return iError == SQLITE_OK;
}

// native DBResult:db_query(DB:db, query[])
// 0x482330
static cell AMX_NATIVE_CALL n_db_query(AMX *amx, cell *params)
{
	char *szQuery;

	sqlite3 *db = DbFiles.Get(params[1] - 1);
	if (!db)
	{
		if (iDbLogging) logprintf("[Error] db_query: invalid database handle %u", params[1]);
		return 0;
	}

	amx_StrParam(amx, params[2], szQuery);

	SQLiteResult *result = (SQLiteResult *)calloc(1, sizeof(SQLiteResult));
	result->nCurrentRow = 0;

	if (iDbLogQueries)
	{
		char szLog[1024+1];
		memset(szLog, 0, sizeof(szLog));
		strncpy(szLog, szQuery, 1024);
		logprintf("[db_log_queries]: %s", szLog);
	}

	int iError = sqlite3_get_table(db, szQuery, &result->pResults, &result->nRows, &result->nColumns, &result->szErrMsg);
	if (iError != SQLITE_OK)
	{
		if (iDbLogging) logprintf("[Warning] db_query: Query failed: %s", result->szErrMsg);
		if (result->pResults) sqlite3_free_table(result->pResults);
		if (result->szErrMsg) sqlite3_free(result->szErrMsg);
		free(result);
		return 0;
	}

	int iIndex = DbResults.Insert(result);
	if (iIndex < 0) return 0;
	return iIndex + 1;
}

// native db_free_result(DBResult:result)
// 0x4824c0
static cell AMX_NATIVE_CALL n_db_free_result(AMX *amx, cell *params)
{
	DWORD dwIndex = params[1] - 1;
	SQLiteResult *result = DbResults.Get(dwIndex);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_free_result(): invalid result handle %u", params[1]);
		return 0;
	}

	if (result->pResults) sqlite3_free_table(result->pResults);
	if (result->szErrMsg) sqlite3_free(result->szErrMsg);
	DbResults.Remove(dwIndex);
	free(result);
	return 1;
}

// native db_num_rows(DBResult:result)
// 0x481950
static cell AMX_NATIVE_CALL n_db_num_rows(AMX *amx, cell *params)
{
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_num_rows(): invalid result handle %u", params[1]);
		return 0;
	}
	return result->nRows;
}

// native db_next_row(DBResult:result)
// 0x481990
static cell AMX_NATIVE_CALL n_db_next_row(AMX *amx, cell *params)
{
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_next_row(): invalid result handle %u", params[1]);
		return 0;
	}
	if (result->nCurrentRow == (result->nRows - 1)) return 0;
	result->nCurrentRow++;
	return 1;
}

// native db_num_fields(DBResult:result)
// 0x4819e0
static cell AMX_NATIVE_CALL n_db_num_fields(AMX *amx, cell *params)
{
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_num_fields(): invalid result handle %u", params[1]);
		return 0;
	}
	return result->nColumns;
}

// native db_field_name(DBResult:result, field, result[], maxlength)
// 0x481a20
static cell AMX_NATIVE_CALL n_db_field_name(AMX *amx, cell *params)
{
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_field_name(): invalid result handle %u", params[1]);
		return 0;
	}

	int field = params[2];
	if (field < 0 || field >= result->nColumns)
	{
		set_amxstring(amx, params[3], "", params[4]);
		return 0;
	}

	if (result->pResults[field])
		set_amxstring(amx, params[3], result->pResults[field], params[4]);
	else
		set_amxstring(amx, params[3], "", params[4]);
	return 1;
}

// native db_get_field(DBResult:result, field, result[], maxlength)
// 0x481ac0
static cell AMX_NATIVE_CALL n_db_get_field(AMX *amx, cell *params)
{
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_get_field(): invalid result handle %u", params[1]);
		return 0;
	}

	int field = params[2];
	if (field < 0 || field >= result->nColumns)
	{
		set_amxstring(amx, params[3], "", params[4]);
		return 0;
	}

	char *szValue = result->pResults[result->nColumns * (result->nCurrentRow + 1) + field];
	if (szValue)
		set_amxstring(amx, params[3], szValue, params[4]);
	else
		set_amxstring(amx, params[3], "", params[4]);
	return 1;
}

// native db_get_field_int(DBResult:result, field)
// 0x481b70
static cell AMX_NATIVE_CALL n_db_get_field_int(AMX *amx, cell *params)
{
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_get_field_int(): invalid result handle %u", params[1]);
		return 0;
	}

	int field = params[2];
	if (field < 0 || field >= result->nColumns)
	{
		return 0;
	}

	char *szValue = result->pResults[result->nColumns * (result->nCurrentRow + 1) + field];
	if (!szValue) return 0;
	return atoi(szValue);
}

// native Float:db_get_field_float(DBResult:result, field)
static cell AMX_NATIVE_CALL n_db_get_field_float(AMX *amx, cell *params)
{
	float fValue = 0.0f;
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_get_field_int(): invalid result handle %u", params[1]);
		return 0;
	}

	int field = params[2];
	if (field < 0 || field >= result->nColumns)
	{
		return 0;
	}

	char *szValue = result->pResults[result->nColumns * (result->nCurrentRow + 1) + field];
	if (szValue) fValue = (float)atof(szValue);
	return amx_ftoc(fValue);
}

// native db_get_field_assoc(DBResult:result, const field[], result[], maxlength)
// 0x481c60
static cell AMX_NATIVE_CALL n_db_get_field_assoc(AMX *amx, cell *params)
{
	char *szFieldName;
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_get_field_assoc(): invalid result handle %u", params[1]);
		return 0;
	}

	amx_StrParam(amx, params[2], szFieldName);

	int field = -1;
	for (int i = 0; i < result->nColumns; i++)
	{
		if (strcmp(szFieldName, result->pResults[i]) == 0)
		{
			field = i;
			break;
		}
	}

	if (field < 0 || field >= result->nColumns)
	{
		set_amxstring(amx, params[3], "", params[4]);
		return 0;
	}

	char *szValue = result->pResults[result->nColumns * (result->nCurrentRow + 1) + field];
	if (szValue)
		set_amxstring(amx, params[3], szValue, params[4]);
	else
		set_amxstring(amx, params[3], "", params[4]);
	return 1;
}

// native db_get_field_assoc_int(DBResult:result, const field[])
// 0x481df0
static cell AMX_NATIVE_CALL n_db_get_field_assoc_int(AMX *amx, cell *params)
{
	char *szFieldName;
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_get_field_assoc_int(): invalid result handle %u", params[1]);
		return 0;
	}

	amx_StrParam(amx, params[2], szFieldName);

	int field = -1;
	for (int i = 0; i < result->nColumns; i++)
	{
		if (strcmp(szFieldName, result->pResults[i]) == 0)
		{
			field = i;
			break;
		}
	}

	if (field < 0 || field >= result->nColumns)
	{
		return 0;
	}

	char *szValue = result->pResults[result->nColumns * (result->nCurrentRow + 1) + field];
	if (!szValue) return 0;
	return atoi(szValue);
}

// native Float:db_get_field_assoc_float(DBResult:result, const field[])
// 0x481f40
static cell AMX_NATIVE_CALL n_db_get_field_assoc_float(AMX *amx, cell *params)
{
	char *szFieldName;
	float fValue = 0.0f;
	SQLiteResult *result = DbResults.Get(params[1] - 1);
	if (!result)
	{
		if (iDbLogging) logprintf("[Error] db_get_field_assoc_float(): invalid result handle %u", params[1]);
		return 0;
	}

	amx_StrParam(amx, params[2], szFieldName);

	int field = -1;
	for (int i = 0; i < result->nColumns; i++)
	{
		if (strcmp(szFieldName, result->pResults[i]) == 0)
		{
			field = i;
			break;
		}
	}

	if (field < 0 || field >= result->nColumns)
	{
		return amx_ftoc(fValue);
	}

	char *szValue = result->pResults[result->nColumns * (result->nCurrentRow + 1) + field];
	if (szValue) fValue = (float)atof(szValue);
	return amx_ftoc(fValue);
}

// native db_debug_openfiles()
static cell AMX_NATIVE_CALL n_db_debug_openfiles(AMX *amx, cell *params)
{
	return DbFiles.GetCount();
}

// native db_debug_openresults()
static cell AMX_NATIVE_CALL n_db_debug_openresults(AMX *amx, cell *params)
{
	return DbResults.GetCount();
}

// native db_get_mem_handle(DB:db)
// 0x4820c0
static cell AMX_NATIVE_CALL n_db_get_mem_handle(AMX *amx, cell *params)
{
	return (cell)DbFiles.Get(params[1] - 1);
}

// native db_get_result_mem_handle(DBResult:result)
// 0x4820e0
static cell AMX_NATIVE_CALL n_db_get_result_mem_handle(AMX *amx, cell *params)
{
	return (cell)DbResults.Get(params[1] - 1);
}

//----------------------------------------------------------

AMX_NATIVE_INFO sampDb_Natives[] =
{
	{ "db_open", n_db_open },
	{ "db_close", n_db_close },
	{ "db_query", n_db_query },
	{ "db_free_result", n_db_free_result },
	{ "db_num_rows", n_db_num_rows },
	{ "db_next_row", n_db_next_row },
	{ "db_num_fields", n_db_num_fields },
	{ "db_field_name", n_db_field_name },
	{ "db_get_field", n_db_get_field },
	{ "db_get_field_int", n_db_get_field_int },
	{ "db_get_field_float", n_db_get_field_float },
	{ "db_get_field_assoc", n_db_get_field_assoc },
	{ "db_get_field_assoc_int", n_db_get_field_assoc_int },
	{ "db_get_field_assoc_float", n_db_get_field_assoc_float },
	{ "db_debug_openfiles", n_db_debug_openfiles },
	{ "db_debug_openresults", n_db_debug_openresults },
	{ "db_get_mem_handle", n_db_get_mem_handle },
	{ "db_get_result_mem_handle", n_db_get_result_mem_handle },
	{ NULL, NULL }
};

//----------------------------------------------------------

// 0x481880
extern "C" int amx_sampDbInit(AMX *amx)
{
	return amx_Register(amx, sampDb_Natives, -1);
}

//----------------------------------------------------------

// 0x407de0
extern "C" int amx_sampDbCleanup(AMX *amx)
{
	return AMX_ERR_NONE;
}

//----------------------------------------------------------
