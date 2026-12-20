#include "incident.h"
#include <cstring>

using namespace std;

static void copyField(char* dst, size_t size, const string& src) {
    memset(dst, 0, size);
    strncpy(dst, src.c_str(), size - 1);
}

static string readField(const char* src, size_t size) {
    return string(src, strnlen(src, size));
}

IncidentRecord toRecord(const Incident& inc) {
    IncidentRecord r;
    memset(&r, 0, sizeof(r));
    r.id = inc.id;
    copyField(r.title, sizeof(r.title), inc.title);
    copyField(r.description, sizeof(r.description), inc.description);
    r.category = int(inc.category);
    r.severity = int(inc.severity);
    r.status = int(inc.status);
    copyField(r.detectedAt, sizeof(r.detectedAt), inc.detectedAt);
    copyField(r.asset, sizeof(r.asset), inc.asset);
    copyField(r.reporter, sizeof(r.reporter), inc.reporter);
    copyField(r.assignee, sizeof(r.assignee), inc.assignee);
    copyField(r.resolution, sizeof(r.resolution), inc.resolution);
    return r;
}

Incident fromRecord(const IncidentRecord& r) {
    Incident inc;
    inc.id = r.id;
    inc.title = readField(r.title, sizeof(r.title));
    inc.description = readField(r.description, sizeof(r.description));
    inc.category = static_cast<Category>(r.category);
    inc.severity = static_cast<Severity>(r.severity);
    inc.status = static_cast<Status>(r.status);
    inc.detectedAt = readField(r.detectedAt, sizeof(r.detectedAt));
    inc.asset = readField(r.asset, sizeof(r.asset));
    inc.reporter = readField(r.reporter, sizeof(r.reporter));
    inc.assignee = readField(r.assignee, sizeof(r.assignee));
    inc.resolution = readField(r.resolution, sizeof(r.resolution));
    return inc;
}

bool isValidRecord(const IncidentRecord& r) {
    return r.id > 0 && r.category >= 1 && r.category <= 7 && r.severity >= 1 && r.severity <= 4 &&
           r.status >= 1 && r.status <= 4;
}

string toString(Category c) {
    switch (c) {
        case Category::Malware: return "Вредоносное ПО";
        case Category::Phishing: return "Фишинг";
        case Category::UnauthorizedAccess: return "НСД";
        case Category::DataLeak: return "Утечка данных";
        case Category::DoS: return "DoS/DDoS";
        case Category::PolicyViolation: return "Нарушение политики";
        default: return "Прочее";
    }
}

string toString(Severity s) {
    switch (s) {
        case Severity::Low: return "Низкий";
        case Severity::Medium: return "Средний";
        case Severity::High: return "Высокий";
        default: return "Критический";
    }
}

string toString(Status s) {
    switch (s) {
        case Status::New: return "Новый";
        case Status::InProgress: return "В работе";
        case Status::Resolved: return "Устранён";
        default: return "Закрыт";
    }
}

const vector<Category>& allCategories() {
    static const vector<Category> v{Category::Malware, Category::Phishing, Category::UnauthorizedAccess,
                                    Category::DataLeak, Category::DoS, Category::PolicyViolation, Category::Other};
    return v;
}

const vector<Severity>& allSeverities() {
    static const vector<Severity> v{Severity::Low, Severity::Medium, Severity::High, Severity::Critical};
    return v;
}

const vector<Status>& allStatuses() {
    static const vector<Status> v{Status::New, Status::InProgress, Status::Resolved, Status::Closed};
    return v;
}

bool isOpen(const Incident& inc) {
    return inc.status == Status::New || inc.status == Status::InProgress;
}
bool isValidDate(const string& s) {
    if (s.size() != 16) return false;
    for (int k = 0; k < 16; ++k) {
        if (k == 4 || k == 7) {
            if (s[k] != '-') return false;
        } else if (k == 10) {
            if (s[k] != ' ') return false;
        } else if (k == 13) {
            if (s[k] != ':') return false;
        } else if (s[k] < '0' || s[k] > '9') {
            return false;
        }
    }
    int year = stoi(s.substr(0, 4));
    int month = stoi(s.substr(5, 2));
    int day = stoi(s.substr(8, 2));
    int hour = stoi(s.substr(11, 2));
    int minute = stoi(s.substr(14, 2));
    if (year < 2000 || year > 2100 || month < 1 || month > 12 || hour > 23 || minute > 59) return false;
    int monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) monthDays[1] = 29;
    return day >= 1 && day <= monthDays[month - 1];
}
