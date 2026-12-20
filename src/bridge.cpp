#include "auth.h"
#include "incident_repo.h"
#include "incident_file.h"
#include "incident.h"
#include "errors.h"
#include <iostream>
#include <sstream>
#include <iterator>

string field() {
    string s;
    if (!getline(cin, s, '\0')) throw invalid_argument("field");
    return s;
}

void send(const Incident& inc) {
    cout << inc.id << '\0' << inc.title << '\0' << inc.description << '\0';
    cout << int(inc.category) << '\0' << int(inc.severity) << '\0' << int(inc.status) << '\0';
    cout << inc.detectedAt << '\0' << inc.asset << '\0' << inc.reporter << '\0';
    cout << inc.assignee << '\0' << inc.resolution << '\0';
}

Incident readIncident() {
    Incident item;
    item.id = stoi(field());
    item.title = field();
    item.description = field();
    item.category = Category(stoi(field()));
    item.severity = Severity(stoi(field()));
    item.status = Status(stoi(field()));
    item.detectedAt = field();
    item.asset = field();
    item.reporter = field();
    item.assignee = field();
    item.resolution = field();
    return item;
}

void showLog(Database& db) {
    auto rows = db.run("log_last", {"100"});
    for (int i = 0; i < rows.rows(); i++) {
        for (int j = 0; j < 3; j++) {
            cout << rows.text(i, j) << '\0';
        }
    }
}

int readCopy(IncidentRepo& repo, const string& op, const string& user) {
    IncidentFile copy("копия");
    string bytes(istreambuf_iterator<char>(cin), {});
    istringstream input(bytes);
    auto items = copy.readStream(input);
    if (op == "snapshot") {
        for (const auto& item : items) send(item);
        return 0;
    }

    for (const auto& item : items) {
        if (item.title.empty() || !isValidDate(item.detectedAt)) return 5;
    }
    if (op == "preview") {
        cout << items.size();
    } else {
        repo.restoreAll(items, user);
    }
    return 0;
}

int main() try {
    Database db("sql/queries");
    db.connect();
    IncidentRepo repo(db);
    Auth auth(db);
    string op = field();
    string user = field();
    string action;
    if (op == "configured") {
        cout << auth.isConfigured();
        return 0;
    }
    if (op == "register") {
        try {
            auth.setup(user, field());
        } catch (const DbError&) {
            if (db.run("user_get", {user}).rows()) return 6;
            throw;
        }
        action = "Создана учётная запись";
    } else if (op == "login" || op == "password") {
        if (!auth.check(user, field())) return 2;
        action = "Вход в систему";
        if (op == "password") {
            auth.changePassword(user, field());
            action = "Смена пароля";
        }
    } else if (op == "list") {
        for (const auto& item : repo.all()) send(item);
        return 0;
    } else if (op == "log") {
        showLog(db);
        return 0;
    } else if (op == "demo") {
        vector<Incident> items;
        while (cin.peek() != EOF) {
            Incident item = readIncident();
            if (!isValidDate(item.detectedAt)) return 3;
            items.push_back(item);
        }
        repo.importAll(items, user);
        action = "Загружены примеры";
    } else if (op == "save") {
        Incident item = readIncident();
        if (!isValidDate(item.detectedAt)) return 3;
        if (item.id == 0) {
            int id = repo.add(item, user);
            action = "Добавлена запись № " + to_string(id);
        } else {
            if (!repo.update(item)) return 4;
            action = "Изменена запись № " + to_string(item.id);
        }
    } else if (op == "delete") {
        int id = stoi(field());
        if (!repo.remove(id)) return 4;
        action = "Удалена запись № " + to_string(id);
    } else if (op == "backup" || op == "urgent") {
        IncidentFile copy("копия");
        copy.writeStream(cout, op == "backup" ? repo.all() : repo.urgentList());
        return cout ? 0 : 1;
    } else if (op == "restore" || op == "preview" || op == "snapshot") {
        return readCopy(repo, op, user);
    } else if (op == "logout") {
        action = "Выход из системы";
    } else {
        return 3;
    }

    db.run("log_insert", {user, action});
    return 0;
} catch (const FileError& e) {
    cerr << e.what();
    return 5;
} catch (const exception& e) {
    cerr << e.what();
    return 1;
}
