#pragma once
#include "database.h"
#include "incident.h"
#include <string>
#include <vector>

using namespace std;

struct CountRow {
    string name;
    int count;
};

struct Summary {
    int total = 0;
    int open = 0;
    int criticalCount = 0;
    int oldestId = 0;
    string oldestDate;
};

struct Filters {
    int category = 0;
    int minSeverity = 0;
    int status = 0;
    string from;
    string to;
};

class IncidentRepo {
public:
    explicit IncidentRepo(Database& db) : db_(db) {}

    int add(const Incident& inc, const string& user);
    bool update(const Incident& inc);
    bool remove(int id);
    bool findById(int id, Incident& out);
    vector<Incident> all();
    vector<Incident> sorted(int field, bool descending);
    vector<Incident> searchText(const string& searchTerm);
    vector<Incident> filter(const Filters& filters);
    vector<Incident> urgentList();
    int count();

    vector<CountRow> countBy(const string& queryName);
    Summary summary();

    int importAll(const vector<Incident>& list, const string& user);
    int restoreAll(const vector<Incident>& list, const string& user);

private:
    vector<Incident> select(const string& queryName, const vector<string>& params = {});
    vector<string> params(const Incident& inc);
    Database& db_;
};
