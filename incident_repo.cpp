#include "incident_repo.h"
#include "errors.h"

using namespace std;

static Incident fromRow(const QueryResult& result, int row) {
    Incident inc;
    inc.id = result.number(row, 0);
    inc.title = result.text(row, 1);
    inc.description = result.text(row, 2);
    inc.category = static_cast<Category>(result.number(row, 3));
    inc.severity = static_cast<Severity>(result.number(row, 4));
    inc.status = static_cast<Status>(result.number(row, 5));
    inc.detectedAt = result.text(row, 6);
    inc.asset = result.text(row, 7);
    inc.reporter = result.text(row, 8);
    inc.assignee = result.text(row, 9);
    inc.resolution = result.text(row, 10);
    return inc;
}

vector<string> IncidentRepo::params(const Incident& inc) {
    return {inc.title, inc.description, to_string(int(inc.category)), to_string(int(inc.severity)),
            to_string(int(inc.status)), inc.detectedAt, inc.asset, inc.reporter, inc.assignee, inc.resolution};
}

vector<Incident> IncidentRepo::select(const string& queryName, const vector<string>& args) {
    QueryResult result = db_.run(queryName, args);
    vector<Incident> list;
    for (int i = 0; i < result.rows(); ++i) list.push_back(fromRow(result, i));
    return list;
}

int IncidentRepo::add(const Incident& inc, const string& user) {
    vector<string> args = params(inc);
    args.push_back(user);
    QueryResult result = db_.run("incident_insert", args);
    return result.number(0, 0);
}

bool IncidentRepo::update(const Incident& inc) {
    vector<string> args = params(inc);
    args.insert(args.begin(), to_string(inc.id));
    return db_.run("incident_update", args).affected() == 1;
}

bool IncidentRepo::remove(int id) {
    return db_.run("incident_delete", {to_string(id)}).affected() == 1;
}

bool IncidentRepo::findById(int id, Incident& out) {
    vector<Incident> list = select("incident_by_id", {to_string(id)});
    if (list.empty()) return false;
    out = list[0];
    return true;
}

vector<Incident> IncidentRepo::all() { return select("incident_list"); }

vector<Incident> IncidentRepo::sorted(int field, bool descending) {
    return select("incident_sorted", {to_string(field), descending ? "desc" : "asc"});
}

vector<Incident> IncidentRepo::searchText(const string& searchTerm) {
    return select("incident_search_text", {searchTerm});
}

vector<Incident> IncidentRepo::filter(const Filters& filters) {
    return select("incident_filter", {filters.category ? to_string(filters.category) : "",
                                      filters.minSeverity ? to_string(filters.minSeverity) : "",
                                      filters.status ? to_string(filters.status) : "", filters.from, filters.to});
}

vector<Incident> IncidentRepo::urgentList() { return select("incident_critical_open"); }

int IncidentRepo::count() { return db_.run("incident_count").number(0, 0); }

vector<CountRow> IncidentRepo::countBy(const string& queryName) {
    QueryResult result = db_.run(queryName);
    vector<CountRow> rows;
    for (int i = 0; i < result.rows(); ++i) rows.push_back({result.text(i, 0), result.number(i, 1)});
    return rows;
}

Summary IncidentRepo::summary() {
    Summary s;
    QueryResult result = db_.run("report_summary");
    s.total = result.number(0, 0);
    s.open = result.number(0, 1);
    s.criticalCount = result.number(0, 2);
    QueryResult oldest = db_.run("report_oldest_open");
    if (oldest.rows() > 0) {
        s.oldestId = oldest.number(0, 0);
        s.oldestDate = oldest.text(0, 1);
    }
    return s;
}

int IncidentRepo::importAll(const vector<Incident>& list, const string& user) {
    // При ошибке откатываем весь импорт
    db_.run("tx_begin");
    try {
        for (const Incident& inc : list) add(inc, user);
        db_.run("tx_commit");
    } catch (const DbError&) {
        db_.run("tx_rollback");
        throw;
    }
    return list.size();
}

int IncidentRepo::restoreAll(const vector<Incident>& list, const string& user) {
    db_.run("tx_begin");
    try {
        db_.run("restore_clear");
        for (const auto& x : list) {
            auto args = params(x);
            args.push_back(user);
            args.push_back(to_string(x.id));
            db_.run("restore_insert", args);
        }
        // Следующая запись получит номер после максимального в копии
        db_.run("restore_counter");
        db_.run("log_insert", {user, "Реестр восстановлен из копии. Записей: " + to_string(list.size())});
        db_.run("tx_commit");
    } catch (...) {
        db_.run("tx_rollback");
        throw;
    }
    return list.size();
}
