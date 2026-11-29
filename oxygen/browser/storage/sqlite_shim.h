#ifndef OXYGEN_BROWSER_STORAGE_SQLITE_SHIM_H_
#define OXYGEN_BROWSER_STORAGE_SQLITE_SHIM_H_

#if defined(OXYGEN_GECKO_BUILD) || defined(MOZILLA_INTERNAL_API)
#include "sqlite3.h"
#else
#include <cstdint>

extern "C" {

typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
typedef void (*sqlite3_destructor_type)(void*);

#define SQLITE_OK 0
#define SQLITE_ROW 100
#define SQLITE_DONE 101

#define SQLITE_OPEN_READONLY 0x00000001
#define SQLITE_OPEN_READWRITE 0x00000002
#define SQLITE_OPEN_CREATE 0x00000004
#define SQLITE_OPEN_FULLMUTEX 0x00010000

#define SQLITE_TRANSIENT ((sqlite3_destructor_type)-1)

int sqlite3_open_v2(const char* filename, sqlite3** ppDb, int flags, const char* zVfs);
int sqlite3_close_v2(sqlite3* db);
const char* sqlite3_errmsg(sqlite3* db);
int sqlite3_exec(sqlite3* db,
                 const char* sql,
                 int (*callback)(void*, int, char**, char**),
                 void* arg,
                 char** errmsg);
void sqlite3_free(void* ptr);

int sqlite3_prepare_v2(sqlite3* db,
                       const char* zSql,
                       int nByte,
                       sqlite3_stmt** ppStmt,
                       const char** pzTail);
int sqlite3_step(sqlite3_stmt* pStmt);
int sqlite3_finalize(sqlite3_stmt* pStmt);
int sqlite3_reset(sqlite3_stmt* pStmt);

int sqlite3_bind_int(sqlite3_stmt* pStmt, int idx, int val);
int sqlite3_bind_int64(sqlite3_stmt* pStmt, int idx, int64_t val);
int sqlite3_bind_text(sqlite3_stmt* pStmt,
                      int idx,
                      const char* val,
                      int nByte,
                      sqlite3_destructor_type destructor);
int sqlite3_bind_null(sqlite3_stmt* pStmt, int idx);

int sqlite3_column_int(sqlite3_stmt* pStmt, int iCol);
int64_t sqlite3_column_int64(sqlite3_stmt* pStmt, int iCol);
const unsigned char* sqlite3_column_text(sqlite3_stmt* pStmt, int iCol);
int sqlite3_column_type(sqlite3_stmt* pStmt, int iCol);

int64_t sqlite3_last_insert_rowid(sqlite3* db);
int sqlite3_changes(sqlite3* db);

}  // extern "C"
#endif

#endif  // OXYGEN_BROWSER_STORAGE_SQLITE_SHIM_H_
