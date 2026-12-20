#pragma once
#include "auth.h"
#include "database.h"
#include "incident_file.h"
#include "incident_repo.h"
#include <string>
#include <vector>

using namespace std;

class App {
public:
    App(const string& dataDir, const string& sqlDir);
    void run();

private:
    bool firstSetup();
    bool login();
    void mainMenu();
    void handleChoice(int choice);

    void showAll();
    void addIncident();
    void editIncident();
    void deleteIncident();
    void searchById();
    void searchByText();
    void sortIncidents();
    void filterIncidents();
    void saveUrgent();
    void showUrgent();
    void showStats();
    void backup();
    void restore();
    void showLog();
    void changePassword();
    void loadDemo();

    Incident readIncident();
    void printList(const vector<Incident>& list, const string& emptyMsg);
    void writeLog(const string& action);

    string dataDir_;
    Database db_;
    IncidentRepo incidents;
    Auth auth_;
    IncidentFile urgentFile;
    IncidentFile backupFile;
    string currentUser;
};
