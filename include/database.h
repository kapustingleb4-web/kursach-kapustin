#pragma once
#include <libpq-fe.h>
#include <map>
#include <string>
#include <vector>

using namespace std;

class QueryResult {
public:
    explicit QueryResult(PGresult* res) : res_(res) {}
    ~QueryResult() { if (res_) PQclear(res_); }
    QueryResult(const QueryResult&) = delete;
    QueryResult& operator=(const QueryResult&) = delete;
    QueryResult(QueryResult&& other) noexcept : res_(other.res_) { other.res_ = nullptr; }

    int rows() const { return PQntuples(res_); }
    string text(int row, int col) const { return PQgetvalue(res_, row, col); }
    int number(int row, int col) const { return stoi(PQgetvalue(res_, row, col)); }
    bool isNull(int row, int col) const { return PQgetisnull(res_, row, col); }
    int affected() const;

private:
    PGresult* res_;
};

class Database {
public:
    Database(const string& sqlDir);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void connect();
    QueryResult run(const string& queryName, const vector<string>& params = {});

private:
    const string& loadSql(const string& queryName);

    string sqlDir_;
    PGconn* conn_ = nullptr;
    map<string, string> sqlCache;
};
