#include "auth.h"
#include "sha256.h"
#include <random>

using namespace std;

string hashPassword(const string& salt, const string& password, int rounds) {
    string passHash = sha256Hex(salt + password);
    // Первый хеш уже посчитан
    for (int i = 1; i < rounds; ++i) passHash = sha256Hex(salt + passHash);
    return passHash;
}

static string makeSalt() {
    const char* hex = "0123456789abcdef";
    random_device rd;
    string s;
    for (int i = 0; i < 32; ++i) s += hex[rd() % 16];
    return s;
}

bool Auth::isConfigured() {
    return db_.run("user_count").number(0, 0) > 0;
}

void Auth::setup(const string& login, const string& password) {
    string salt = makeSalt();
    db_.run("user_insert", {login, salt, hashPassword(salt, password, AUTH_ITERATIONS), to_string(AUTH_ITERATIONS)});
}

void Auth::changePassword(const string& login, const string& password) {
    string salt = makeSalt();
    db_.run("user_update_password",
            {login, salt, hashPassword(salt, password, AUTH_ITERATIONS), to_string(AUTH_ITERATIONS)});
}

bool Auth::check(const string& login, const string& password) {
    QueryResult result = db_.run("user_get", {login});
    if (result.rows() == 0) {
        hashPassword("00000000000000000000000000000000", password, AUTH_ITERATIONS);
        return false;
    }
    return hashPassword(result.text(0, 1), password, result.number(0, 3)) == result.text(0, 2);
}
