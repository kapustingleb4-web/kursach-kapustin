#include <cstdlib>
#include "database.h"
#include "errors.h"
#include <fstream>
#include <sstream>

using namespace std;

int QueryResult::affected() const {
    string rowCount = PQcmdTuples(res_);
    return rowCount.empty() ? 0 : stoi(rowCount);
}

Database::Database(const string& sqlDir) : sqlDir_(sqlDir) {}

Database::~Database() {
    if (conn_) PQfinish(conn_);
}

void Database::connect() {
    const char* url = std::getenv("DATABASE_URL");
    conn_ = PQconnectdb(url ? url : "");
    if (PQstatus(conn_) != CONNECTION_OK) {
        string msg = PQerrorMessage(conn_);
        PQfinish(conn_);
        conn_ = nullptr;
        throw DbError("Не удалось подключиться к базе данных: " + msg);
    }
    PQsetClientEncoding(conn_, "UTF8");
}

const string& Database::loadSql(const string& queryName) {
    map<string, string>::iterator it = sqlCache.find(queryName);
    if (it != sqlCache.end()) return it->second;
    string path = sqlDir_ + "/" + queryName + ".sql";
    ifstream in(path);
    if (!in) throw FileError("Не найден файл запроса " + path);
    stringstream buffer;
    buffer << in.rdbuf();
    return sqlCache[queryName] = buffer.str();
}

QueryResult Database::run(const string& queryName, const vector<string>& params) {
    if (!conn_) throw DbError("Нет подключения к базе данных");
    const string& sql = loadSql(queryName);
    vector<const char*> values;
    for (const string& p : params) values.push_back(p.empty() ? nullptr : p.c_str());
    PGresult* res = PQexecParams(conn_, sql.c_str(), (int)values.size(), nullptr,
                                 values.empty() ? nullptr : values.data(), nullptr, nullptr, 0);
    ExecStatusType status = PQresultStatus(res);
    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
        string msg = PQresultErrorMessage(res);
        PQclear(res);
        if (PQstatus(conn_) != CONNECTION_OK) PQreset(conn_);
        throw DbError("Ошибка выполнения запроса " + queryName + ": " + msg);
    }
    return QueryResult(res);
}
