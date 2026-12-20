#pragma once
#include <string>
#include <vector>

using namespace std;

enum class Category { Malware = 1, Phishing, UnauthorizedAccess, DataLeak, DoS, PolicyViolation, Other };
enum class Severity { Low = 1, Medium, High, Critical };
enum class Status { New = 1, InProgress, Resolved, Closed };

const int TITLE_LEN = 60;
const int DESCR_LEN = 120;
const int ASSET_LEN = 40;
const int PERSON_LEN = 30;
const int RESOL_LEN = 80;
const int DATE_LEN = 16;

struct Incident {
    int id = 0;
    string title;
    string description;
    Category category = Category::Other;
    Severity severity = Severity::Medium;
    Status status = Status::New;
    string detectedAt;
    string asset;
    string reporter;
    string assignee;
    string resolution;
};

struct IncidentRecord {
    int id;
    char title[TITLE_LEN * 2 + 1];
    char description[DESCR_LEN * 2 + 1];
    int category;
    int severity;
    int status;
    char detectedAt[DATE_LEN + 1];
    char asset[ASSET_LEN * 2 + 1];
    char reporter[PERSON_LEN * 2 + 1];
    char assignee[PERSON_LEN * 2 + 1];
    char resolution[RESOL_LEN * 2 + 1];
};

IncidentRecord toRecord(const Incident& inc);
Incident fromRecord(const IncidentRecord& rec);
bool isValidRecord(const IncidentRecord& rec);

string toString(Category c);
string toString(Severity s);
string toString(Status s);
const vector<Category>& allCategories();
const vector<Severity>& allSeverities();
const vector<Status>& allStatuses();

bool isOpen(const Incident& inc);
bool isValidDate(const string& s);
