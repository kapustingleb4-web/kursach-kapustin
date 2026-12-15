#include "auth.h"
#include "incident_repo.h"
#include "incident_file.h"
#include "console.h"
#include "errors.h"
#include <iostream>
#include <filesystem>

string field() {
    string s;
    if (!getline(cin,s,'\0')) throw invalid_argument("field");
    return s;
}

void send(const Incident& x) {
    for (auto& v : vector<string>{to_string(x.id), x.title, x.description,
         to_string(int(x.category)), to_string(int(x.severity)), to_string(int(x.status)),
         x.detectedAt, x.asset, x.reporter, x.assignee, x.resolution})
        cout << v << '\0';
}

int main() try {
    Database db("sql/queries");
    db.connect();
    IncidentRepo repo(db);
    Auth auth(db);
    auto op = field(), user = field();
    IncidentFile backup("data/backup.dat"), urgent("data/critical.dat");
    string action;
    if (op=="configured") { cout << auth.isConfigured(); return 0; }
    if (op=="register") {
        try {
            auth.setup(user,field());
        } catch (const DbError&) {
            if (db.run("user_get",{user}).rows()) return 6;
            throw;
        }
        action="Создана учётная запись";
    } else if (op=="login" || op=="password") {
        if (!auth.check(user,field())) return 2;
        action="Вход в систему";
        if (op=="password") {
            auth.changePassword(user,field());
            action="Смена пароля";
        }
    } else if (op=="list") {
        for (auto& x:repo.all()) send(x);
        return 0;
    } else if (op=="log") {
        auto rows=db.run("log_last",{"100"});
        for(int i=0;i<rows.rows();i++)
            for(int j=0;j<3;j++) cout << rows.text(i,j) << '\0';
        return 0;
    } else if (op=="save" || op=="demo") {
        vector<Incident> items;
        while (cin.peek()!=EOF) {
            Incident x;
            x.id=stoi(field());
            x.title=field(); x.description=field();
            x.category=Category(stoi(field()));
            x.severity=Severity(stoi(field()));
            x.status=Status(stoi(field()));
            x.detectedAt=field();
            if (!isValidDate(x.detectedAt)) return 3;
            x.asset=field(); x.reporter=field(); x.assignee=field(); x.resolution=field();
            items.push_back(x);
        }
        if(op=="demo") {
            repo.importAll(items,user);
            action="Загружены примеры";
        } else {
            auto& x=items.at(0);
            if(x.id) {
                if(!repo.update(x)) return 4;
                action="Изменена запись № "+to_string(x.id);
            } else action="Добавлена запись № "+to_string(repo.add(x,user));
        }
    } else if (op=="delete") {
        int id=stoi(field());
        if(!repo.remove(id)) return 4;
        action="Удалена запись № "+to_string(id);
    } else if (op=="backup" || op=="urgent") {
        if(op=="backup") backup.writeAll(repo.all());
        else urgent.writeAll(repo.urgentList());
        action=op=="backup"?"Создана резервная копия":"Сохранён список срочных";
    } else if (op=="restore" || op=="preview" || op=="snapshot") {
        auto& file = op=="snapshot"?urgent:backup;
        file.openForRead();
        Incident x;
        vector<Incident> items;
        while(file.next(x)) items.push_back(x);
        if(op=="snapshot") { for(auto& item:items) send(item); return 0; }
        for (const auto& item : items)
            if (item.title.empty() || !isValidDate(item.detectedAt)) return 5;
        if (op=="preview") { cout << items.size(); return 0; }
        repo.restoreAll(items,user);
        return 0;
    } else if(op=="logout") action="Выход из системы";
    else return 3;
    db.run("log_insert",{user,action});
    return 0;
} catch(const FileError& e) {
    cerr << e.what(); return 5;
} catch(const exception& e) {
    cerr << e.what(); return 1;
}
