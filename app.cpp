#include "app.h"
#include "console.h"
#include "errors.h"
#include <iomanip>
#include <iostream>

using namespace std;

const int MENU_MAX = 16;

App::App(const string& dataDir, const string& sqlDir)
    : dataDir_(dataDir),
      db_(sqlDir),
      incidents(db_),
      auth_(db_),
      urgentFile(dataDir + "/critical.dat"),
      backupFile(dataDir + "/backup.dat") {}

void App::writeLog(const string& action) {
    try {
        db_.run("log_insert", {currentUser, action});
    } catch (const DbError&) {
    }
}

void App::run() {
    cout << "ИНЦИДЕНТ-ИБ: система ведения базы данных инцидентов\n"
         << "информационной безопасности\n";
    try {
        db_.connect();
        if (!auth_.isConfigured()) {
            if (!firstSetup()) return;
        }
        if (!login()) return;
    } catch (const DbError& e) {
        cout << "Ошибка: " << e.what() << "\nРабота программы завершена.\n";
        return;
    } catch (const FileError& e) {
        cout << "Ошибка: " << e.what() << ". Работа программы завершена.\n";
        return;
    }
    mainMenu();
}

bool App::firstSetup() {
    cout << "\nУчётные данные не найдены. Выполняется первичная настройка.\n"
         << "Придумайте логин и пароль (введите ! для отмены).\n";
    try {
        string login, password;
        while (true) {
            login = readText("Логин (латинские буквы и цифры)", 32, true);
            bool ok = true;
            for (char c : login)
                if (!isalnum((unsigned char)c) && c != '_') ok = false;
            if (ok) break;
            cout << "  Ошибка: логин может содержать только латинские буквы, цифры и _.\n";
        }
        while (true) {
            password = readText("Пароль (не менее 6 символов)", 64, true);
            if (u8len(password) < 6) {
                cout << "  Ошибка: пароль слишком короткий.\n";
                continue;
            }
            if (readLine("Повторите пароль") == password) break;
            cout << "  Ошибка: пароли не совпадают. Повторите ввод.\n";
        }
        auth_.setup(login, password);
        currentUser = login;
        writeLog("Первичная настройка учётных данных");
        cout << "Учётные данные сохранены. Выполните вход.\n";
        return true;
    } catch (const CancelError&) {
        cout << "Настройка отменена. Работа программы завершена.\n";
        return false;
    }
}

bool App::login() {
    cout << "\nВход в систему\n";
    for (int attempt = 1; attempt <= 3; ++attempt) {
        try {
            string l = readLine("Логин");
            string p = readLine("Пароль");
            if (auth_.check(l, p)) {
                currentUser = l;
                writeLog("Вход в систему");
                cout << "Вход выполнен. Пользователь: " << currentUser << "\n";
                return true;
            }
        } catch (const CancelError&) {
            cout << "Вход отменён.\n";
            return false;
        }
        cout << "Ошибка: неверный логин или пароль. Осталось попыток: " << 3 - attempt << "\n";
    }
    currentUser = "";
    writeLog("Три неудачные попытки входа");
    cout << "Доступ к записям закрыт. Работа программы завершена.\n";
    return false;
}

void App::mainMenu() {
    while (true) {
        cout << "\nГЛАВНОЕ МЕНЮ\n"
             << " 1. Просмотреть все инциденты\n"
             << " 2. Добавить инцидент\n"
             << " 3. Изменить инцидент\n"
             << " 4. Удалить инцидент\n"
             << " 5. Поиск по регистрационному номеру\n"
             << " 6. Поиск по фрагменту названия или актива\n"
             << " 7. Сортировка\n"
             << " 8. Фильтрация\n"
             << " 9. Сформировать второй файл (открытые инциденты высокой и критической важности)\n"
             << "10. Просмотреть второй файл\n"
             << "11. Сводный отчёт по инцидентам\n"
             << "12. Сохранить резервную копию в бинарный файл\n"
             << "13. Восстановить записи из резервной копии\n"
             << "14. Журнал действий\n"
             << "15. Сменить пароль\n"
             << "16. Загрузить демонстрационные записи\n"
             << " 0. Выход\n"
             << "В любом запросе можно ввести ! для отмены операции.\n";
        string s;
        cout << "Выберите пункт меню: ";
        if (!getline(cin, s)) s = "0";
        int choice = -1;
        try {
            size_t pos;
            choice = stoi(s, &pos);
            if (pos != s.size()) choice = -1;
        } catch (const exception&) {
            choice = -1;
        }
        if (choice < 0 || choice > MENU_MAX) {
            cout << "Ошибка: неизвестная команда \"" << s << "\". Введите номер от 0 до " << MENU_MAX << ".\n";
            continue;
        }
        if (choice == 0) {
            urgentFile.close();
            backupFile.close();
            writeLog("Выход из системы");
            cout << "Все изменения сохранены. Работа программы завершена.\n";
            return;
        }
        handleChoice(choice);
    }
}

void App::handleChoice(int choice) {
    try {
        switch (choice) {
            case 1: showAll(); break;
            case 2: addIncident(); break;
            case 3: editIncident(); break;
            case 4: deleteIncident(); break;
            case 5: searchById(); break;
            case 6: searchByText(); break;
            case 7: sortIncidents(); break;
            case 8: filterIncidents(); break;
            case 9: saveUrgent(); break;
            case 10: showUrgent(); break;
            case 11: showStats(); break;
            case 12: backup(); break;
            case 13: restore(); break;
            case 14: showLog(); break;
            case 15: changePassword(); break;
            case 16: loadDemo(); break;
        }
    } catch (const CancelError&) {
        cout << "Операция отменена. Данные не изменены.\n";
    } catch (const FileError& e) {
        urgentFile.close();
        backupFile.close();
        cout << "Ошибка: " << e.what() << ". Операция не выполнена.\n";
    } catch (const DbError& e) {
        cout << "Ошибка: " << e.what() << "Операция не выполнена.\n";
    }
}

void App::printList(const vector<Incident>& list, const string& emptyMsg) {
    if (list.empty()) {
        cout << emptyMsg << "\n";
        return;
    }
    printHeader();
    for (const Incident& i : list) printTableRow(i);
    printFooter(list.size());
}

Incident App::readIncident() {
    Incident inc;
    inc.title = readText("Название (до 60 символов)", TITLE_LEN, true);
    inc.description = readText("Описание (до 120 символов)", DESCR_LEN, false);
    inc.category = readCategory(Category::Other);
    inc.severity = readSeverity(Severity::Medium);
    inc.status = Status::New;
    inc.detectedAt = readDate("Дата и время обнаружения", timeNow());
    inc.asset = readText("Затронутый актив (до 40 символов)", ASSET_LEN, false);
    inc.reporter = readText("Кто сообщил (до 30 символов)", PERSON_LEN, false);
    inc.assignee = readText("Ответственный (до 30 символов)", PERSON_LEN, false, currentUser);
    return inc;
}

void App::showAll() {
    cout << "\nВСЕ ИНЦИДЕНТЫ\n";
    printList(incidents.all(), "База данных пуста: записи отсутствуют.");
    waitEnter();
}

void App::addIncident() {
    cout << "\nДобавление записи\n";
    Incident inc = readIncident();
    int id = incidents.add(inc, currentUser);
    writeLog("Добавлена запись № " + to_string(id));
    cout << "Запись добавлена. Присвоен регистрационный номер " << id << ".\n";
}

void App::editIncident() {
    cout << "\nИзменение записи\n";
    int id = readInt("Регистрационный номер записи", 1, 1000000);
    Incident inc;
    if (!incidents.findById(id, inc)) {
        cout << "Запись с номером " << id << " не найдена.\n";
        return;
    }
    Incident draft = inc;
    while (true) {
        printCard(draft);
        int field = readInt("Номер поля для изменения (0 для завершения)", 0, 10, 0);
        if (field == 0) break;
        switch (field) {
            case 1: draft.title = readText("Название", TITLE_LEN, true, draft.title); break;
            case 2: draft.description = readText("Описание", DESCR_LEN, false, draft.description); break;
            case 3: draft.category = readCategory(draft.category); break;
            case 4: draft.severity = readSeverity(draft.severity); break;
            case 5: draft.status = readStatus(draft.status); break;
            case 6: draft.detectedAt = readDate("Дата обнаружения", draft.detectedAt); break;
            case 7: draft.asset = readText("Актив", ASSET_LEN, false, draft.asset); break;
            case 8: draft.reporter = readText("Кто сообщил", PERSON_LEN, false, draft.reporter); break;
            case 9: draft.assignee = readText("Ответственный", PERSON_LEN, false, draft.assignee); break;
            case 10: draft.resolution = readText("Принятые меры", RESOL_LEN, false, draft.resolution); break;
        }
    }
    if ((draft.status == Status::Resolved || draft.status == Status::Closed) && draft.resolution.empty())
        draft.resolution = readText("Для устранённого инцидента укажите принятые меры", RESOL_LEN, true);
    if (!confirm("Сохранить изменения записи № " + to_string(id) + "?")) throw CancelError();
    if (!incidents.update(draft)) {
        cout << "Запись с номером " << id << " не найдена.\n";
        return;
    }
    writeLog("Изменена запись № " + to_string(id));
    cout << "Запись № " << id << " изменена.\n";
}

void App::deleteIncident() {
    cout << "\nУдаление записи\n";
    int id = readInt("Регистрационный номер записи", 1, 1000000);
    Incident inc;
    if (!incidents.findById(id, inc)) {
        cout << "Запись с номером " << id << " не найдена.\n";
        return;
    }
    printCard(inc);
    if (!confirm("Удалить эту запись?")) throw CancelError();
    incidents.remove(id);
    writeLog("Удалена запись № " + to_string(id));
    cout << "Запись № " << id << " удалена.\n";
}

void App::searchById() {
    cout << "\nПоиск по регистрационному номеру\n";
    int id = readInt("Регистрационный номер", 1, 1000000);
    Incident inc;
    if (incidents.findById(id, inc)) printCard(inc);
    else cout << "Запись с номером " << id << " не найдена.\n";
    waitEnter();
}

void App::searchByText() {
    cout << "\nПоиск по фрагменту названия или актива\n";
    string searchTerm = readText("Фрагмент текста", TITLE_LEN, true);
    printList(incidents.searchText(searchTerm), "Записи, содержащие \"" + searchTerm + "\", не найдены.");
    waitEnter();
}

void App::sortIncidents() {
    cout << "\nСортировка\n"
         << "Поле сортировки:\n 1. Регистрационный номер\n 2. Дата обнаружения\n 3. Критичность\n"
         << " 4. Статус\n 5. Название\n";
    int field = readInt("Номер поля", 1, 5, 1);
    bool descending = readInt("Направление (1 по возрастанию, 2 по убыванию)", 1, 2, 1) == 2;
    printList(incidents.sorted(field, descending), "База данных пуста: записи отсутствуют.");
    waitEnter();
}

void App::filterIncidents() {
    cout << "\nФильтрация\nДля пропуска условия введите 0 или оставьте поле пустым.\n";
    Filters filters;
    cout << "Категория:\n";
    for (Category c : allCategories()) cout << "  " << int(c) << ". " << toString(c) << "\n";
    filters.category = readInt("Номер категории (0 любая)", 0, allCategories().size(), 0);
    cout << "Минимальная критичность:\n";
    for (Severity s : allSeverities()) cout << "  " << int(s) << ". " << toString(s) << "\n";
    filters.minSeverity = readInt("Номер уровня (0 любой)", 0, allSeverities().size(), 0);
    cout << "Статус:\n";
    for (Status s : allStatuses()) cout << "  " << int(s) << ". " << toString(s) << "\n";
    filters.status = readInt("Номер статуса (0 любой)", 0, allStatuses().size(), 0);
    while (true) {
        filters.from = readLine("Дата обнаружения с (ГГГГ-ММ-ДД)");
        if (filters.from.empty() || isValidDate(filters.from + " 00:00")) break;
        cout << "  Ошибка: неверная дата.\n";
    }
    while (true) {
        filters.to = readLine("Дата обнаружения по (ГГГГ-ММ-ДД)");
        if (filters.to.empty() || isValidDate(filters.to + " 00:00")) break;
        cout << "  Ошибка: неверная дата.\n";
    }
    printList(incidents.filter(filters), "Записи, удовлетворяющие условию, не найдены.");
    waitEnter();
}

void App::saveUrgent() {
    cout << "\nФормирование второго файла\n"
         << "Условие отбора: статус \"Новый\" или \"В работе\" и критичность \"Высокий\" или \"Критический\".\n";
    vector<Incident> list = incidents.urgentList();
    urgentFile.writeAll(list);
    writeLog("Сформирован второй файл, записей: " + to_string(list.size()));
    cout << "Второй файл " << urgentFile.path() << " сформирован. Отобрано записей: " << list.size() << ".\n"
         << "Данные в базе не изменены.\n";
}

void App::showUrgent() {
    cout << "\nВТОРОЙ ФАЙЛ (открытые инциденты высокой и критической важности)\n";
    urgentFile.openForRead();
    Incident inc;
    int n = 0;
    while (urgentFile.next(inc)) {
        if (n == 0) printHeader();
        printTableRow(inc);
        ++n;
    }
    urgentFile.close();
    if (n == 0) cout << "Файл пуст: записи отсутствуют.\n";
    else printFooter(n);
    waitEnter();
}

static void printBar(const string& name, int n, int total) {
    double percent = total > 0 ? 100.0 * n / total : 0;
    cout << "  " << cell(name, 20) << setw(4) << n << setw(8) << fixed << setprecision(1) << percent << "%  "
         << string(total > 0 ? n * 30 / total : 0, '#') << "\n";
}

void App::showStats() {
    Summary s = incidents.summary();
    cout << "\nСВОДНЫЙ ОТЧЁТ ПО ИНЦИДЕНТАМ\n"
         << "Дата формирования: " << timeNow() << "\n"
         << "Всего зарегистрировано инцидентов: " << s.total << "\n";
    if (s.total == 0) {
        cout << "База данных пуста: данные для отчёта отсутствуют.\n";
        waitEnter();
        return;
    }
    const char* groups[][2] = {{"По категориям:", "report_by_category"},
                                 {"По критичности:", "report_by_severity"},
                                 {"По статусу:", "report_by_status"},
                                 {"По месяцам обнаружения:", "report_by_month"}};
    for (auto& sec : groups) {
        cout << "\n" << sec[0] << "\n";
        for (const CountRow& row : incidents.countBy(sec[1])) printBar(row.name, row.count, s.total);
    }
    cout << "\nОткрытых инцидентов: " << s.open << " из " << s.total << "\n"
         << "Открытых инцидентов высокой и критической важности: " << s.criticalCount << "\n";
    if (s.open > 0) cout << "Самый давний открытый инцидент: № " << s.oldestId << " от " << s.oldestDate << "\n";
    writeLog("Сформирован сводный отчёт");
    waitEnter();
}

void App::backup() {
    cout << "\nРезервная копия\n";
    vector<Incident> list = incidents.all();
    backupFile.writeAll(list);
    writeLog("Сохранена резервная копия, записей: " + to_string(list.size()));
    cout << "Резервная копия " << backupFile.path() << " сохранена. Записей: " << list.size() << ".\n";
}

void App::restore() {
    cout << "\nВосстановление из резервной копии\n";
    backupFile.openForRead();
    vector<Incident> list;
    Incident inc;
    while (backupFile.next(inc)) list.push_back(inc);
    backupFile.close();
    if (list.empty()) {
        cout << "Файл пуст: записи отсутствуют.\n";
        return;
    }
    cout << "Записей в резервной копии: " << list.size() << ".\n";
    if (!confirm("Добавить их в базу данных?")) throw CancelError();
    int n = incidents.importAll(list, currentUser);
    writeLog("Восстановлено записей из резервной копии: " + to_string(n));
    cout << "Добавлено записей: " << n << ". Номера записям присвоены заново.\n";
}

void App::showLog() {
    cout << "\nЖУРНАЛ ДЕЙСТВИЙ (последние 20 записей)\n";
    QueryResult row = db_.run("log_last", {"20"});
    // База отдаёт новые записи первыми, выводим с самой старой
    for (int i = row.rows() - 1; i >= 0; --i) cout << row.text(i, 0) << "  " << cell(row.text(i, 1), 12) << row.text(i, 2) << "\n";
    waitEnter();
}

void App::changePassword() {
    cout << "\nСмена пароля\n";
    string oldPass = readLine("Текущий пароль");
    if (!auth_.check(currentUser, oldPass)) {
        cout << "Ошибка: неверный текущий пароль. Пароль не изменён.\n";
        return;
    }
    string password;
    while (true) {
        password = readText("Новый пароль (не менее 6 символов)", 64, true);
        if (u8len(password) < 6) {
            cout << "  Ошибка: пароль слишком короткий.\n";
            continue;
        }
        if (readLine("Повторите пароль") == password) break;
        cout << "  Ошибка: пароли не совпадают.\n";
    }
    auth_.changePassword(currentUser, password);
    writeLog("Смена пароля");
    cout << "Пароль изменён.\n";
}

void App::loadDemo() {
    if (!confirm("Добавить 7 демонстрационных записей в базу данных?")) throw CancelError();
    struct Sample {
        const char *title, *descr;
        Category cat;
        Severity sev;
        Status st;
        const char *date, *asset, *reporter, *assignee, *resolution;
    };
    const Sample samples[] = {
        {"Заражение АРМ бухгалтера", "Антивирус обнаружил троян во вложении письма", Category::Malware,
         Severity::High, Status::Resolved, "2026-09-03 10:15", "АРМ-BUH-04", "Иванова А.", "Петров С.",
         "Изоляция АРМ, переустановка ОС"},
        {"Фишинговая рассылка", "Сотрудникам пришло 40 писем со ссылкой на поддельный сайт", Category::Phishing,
         Severity::Medium, Status::Closed, "2026-09-11 09:02", "Почтовый сервер", "Отдел ИБ", "Сидоров К.",
         "Блокировка домена, инструктаж"},
        {"Подбор пароля к VPN", "1200 неудачных попыток входа с одного адреса за час",
         Category::UnauthorizedAccess, Severity::High, Status::InProgress, "2026-10-02 23:40", "VPN-шлюз",
         "Система мониторинга", "Петров С.", ""},
        {"Копирование базы клиентов", "Зафиксировано копирование 5 ГБ данных на флеш-накопитель",
         Category::DataLeak, Severity::Critical, Status::New, "2026-10-15 17:20", "Файловый сервер FS01",
         "Отдел ИБ", "Сидоров К.", ""},
        {"DDoS-атака на сайт", "Сайт недоступен 40 минут", Category::DoS, Severity::Critical, Status::Resolved,
         "2026-10-20 13:05", "Веб-сайт", "Системный администратор", "Петров С.", "Подключена фильтрация трафика"},
        {"Использование личного облака", "Загрузка рабочих документов в личное облачное хранилище",
         Category::PolicyViolation, Severity::Low, Status::New, "2026-11-05 11:30", "АРМ-SALES-12",
         "Руководитель отдела", "Сидоров К.", ""},
        {"Майнер на сервере приложений", "Загрузка процессора 100%, неизвестный процесс", Category::Malware,
         Severity::Medium, Status::InProgress, "2026-11-18 08:45", "APP-SRV-02", "Системный администратор",
         "Петров С.", ""},
    };
    for (const Sample& s : samples) {
        Incident inc;
        inc.title = s.title;
        inc.description = s.descr;
        inc.category = s.cat;
        inc.severity = s.sev;
        inc.status = s.st;
        inc.detectedAt = s.date;
        inc.asset = s.asset;
        inc.reporter = s.reporter;
        inc.assignee = s.assignee;
        inc.resolution = s.resolution;
        incidents.add(inc, currentUser);
    }
    writeLog("Загружены демонстрационные записи");
    cout << "Добавлено записей: 7.\n";
}
