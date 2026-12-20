#pragma once
#include "database.h"
#include <string>

using namespace std;

const int AUTH_ITERATIONS = 10000;

class Auth {
public:
    explicit Auth(Database& db) : db_(db) {}
    bool isConfigured();
    void setup(const string& login, const string& password);
    void changePassword(const string& login, const string& password);
    bool check(const string& login, const string& password);

private:
    Database& db_;
};

string hashPassword(const string& salt, const string& password, int rounds);
