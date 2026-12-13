#include "console.h"
#include "errors.h"
#include <ctime>
#include <iostream>

using namespace std;

string readLine(const string& prompt, const string& def) {
    cout << prompt;
    if (!def.empty()) cout << " [" << def << "]";
    cout << ": ";
    string s;
    if (!getline(cin, s)) {
        cout << "\nВвод завершён. Работа программы окончена.\n";
        exit(0);
    }
    if (s == "!") throw CancelError();
    return s.empty() ? def : s;
}

string readText(const string& prompt, int maxLen, bool required, const string& def) {
    while (true) {
        string s = readLine(prompt, def);
        if (required && s.empty()) {
            cout << "  Ошибка: поле обязательно для заполнения. Повторите ввод или введите ! для отмены.\n";
            continue;
        }
        if (u8len(s) > maxLen || (int)s.size() > maxLen * 2) {
            cout << "  Ошибка: длина не должна превышать " << maxLen << " символов. Повторите ввод или введите ! для отмены.\n";
            continue;
        }
        return s;
    }
}

int readInt(const string& prompt, int minVal, int maxVal, int def) {
    while (true) {
        string s = readLine(prompt, def >= 0 ? to_string(def) : "");
        try {
            size_t pos;
            int v = stoi(s, &pos);
            if (pos == s.size() && v >= minVal && v <= maxVal) return v;
        } catch (const invalid_argument&) {
        } catch (const out_of_range&) {
        }
        cout << "  Ошибка: введите целое число от " << minVal << " до " << maxVal << " или ! для отмены.\n";
    }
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

string readDate(const string& prompt, const string& def) {
    while (true) {
        string s = readLine(prompt + " (ГГГГ-ММ-ДД ЧЧ:ММ)", def);
        if (isValidDate(s)) return s;
        cout << "  Ошибка: неверная дата. Пример: 2026-11-20 14:30. Повторите ввод или введите ! для отмены.\n";
    }
}

Category readCategory(Category def) {
    cout << "Категория:\n";
    for (Category c : allCategories()) cout << "  " << int(c) << ". " << toString(c) << "\n";
    return static_cast<Category>(readInt("Номер категории", 1, allCategories().size(), int(def)));
}

Severity readSeverity(Severity def) {
    cout << "Критичность:\n";
    for (Severity s : allSeverities()) cout << "  " << int(s) << ". " << toString(s) << "\n";
    return static_cast<Severity>(readInt("Номер уровня", 1, allSeverities().size(), int(def)));
}

Status readStatus(Status def) {
    cout << "Статус:\n";
    for (Status s : allStatuses()) cout << "  " << int(s) << ". " << toString(s) << "\n";
    return static_cast<Status>(readInt("Номер статуса", 1, allStatuses().size(), int(def)));
}

bool confirm(const string& question) {
    while (true) {
        string s = lower(readLine(question + " (да/нет)"));
        if (s == "да" || s == "д") return true;
        if (s == "нет" || s == "н") return false;
        cout << "  Ошибка: введите \"да\" или \"нет\".\n";
    }
}

void waitEnter() {
    cout << "\nНажмите Enter для возврата в меню";
    string s;
    getline(cin, s);
}

int u8len(const string& s) {
    int n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

string cell(const string& s, int width) {
    // Один пробел оставляем между колонками
    int limit = width - 1;
    bool tooLong = u8len(s) > limit;
    string r;
    int n = 0;
    size_t i = 0;
    while (i < s.size()) {
        if (tooLong && n == limit - 1) {
            r += "…";
            ++n;
            break;
        }
        unsigned char c = s[i];
        size_t len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        r += s.substr(i, len);
        i += len;
        ++n;
    }
    return r + string(width - n, ' ');
}

string lower(const string& s) {
    string r;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = s[i];
        if (c < 0x80) {
            r += char(tolower(c));
        } else if (c == 0xD0 && i + 1 < s.size()) {
            unsigned char n = s[++i];
            if (n >= 0x90 && n <= 0x9F) {
                r += char(0xD0);
                r += char(n + 0x20);
            } else if (n >= 0xA0 && n <= 0xAF) {
                r += char(0xD1);
                r += char(n - 0x20);
            } else if (n == 0x81) {
                // Ё идёт отдельно от А–Я
                r += char(0xD1);
                r += char(0x91);
            } else {
                r += char(c);
                r += char(n);
            }
        } else {
            r += char(c);
        }
    }
    return r;
}

bool contains(const string& text, const string& part) {
    return lower(text).find(lower(part)) != string::npos;
}

string timeNow() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&t));
    return buf;
}

void printHeader() {
    cout << cell("№", 5) << cell("Название", 30) << cell("Категория", 20) << cell("Критичность", 13)
         << cell("Статус", 10) << cell("Обнаружен", 17) << cell("Ответственный", 16) << "\n";
}

void printTableRow(const Incident& i) {
    cout << cell(to_string(i.id), 5) << cell(i.title, 30) << cell(toString(i.category), 20)
         << cell(toString(i.severity), 13) << cell(toString(i.status), 10) << cell(i.detectedAt, 17)
         << cell(i.assignee, 16) << "\n";
}

void printFooter(int count) {
    cout << "Всего записей: " << count << "\n";
}

void printCard(const Incident& i) {
    cout << "\nИнцидент № " << i.id << "\n"
         << " 1. Название:      " << i.title << "\n"
         << " 2. Описание:      " << (i.description.empty() ? "не указано" : i.description) << "\n"
         << " 3. Категория:     " << toString(i.category) << "\n"
         << " 4. Критичность:   " << toString(i.severity) << "\n"
         << " 5. Статус:        " << toString(i.status) << "\n"
         << " 6. Обнаружен:     " << i.detectedAt << "\n"
         << " 7. Актив:         " << (i.asset.empty() ? "не указано" : i.asset) << "\n"
         << " 8. Сообщил:       " << (i.reporter.empty() ? "не указано" : i.reporter) << "\n"
         << " 9. Ответственный: " << (i.assignee.empty() ? "не указано" : i.assignee) << "\n"
         << "10. Принятые меры: " << (i.resolution.empty() ? "не указано" : i.resolution) << "\n";
}
