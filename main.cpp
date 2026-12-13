#include "app.h"
#include <cstdlib>
#include <filesystem>
#include <iostream>

using namespace std;

int main(int argc, char* argv[]) {
    string dataDir = argc > 1 ? argv[1] : "data";
    const char* sqlEnv = getenv("INCIDENTS_SQL_DIR");
    string sqlDir = sqlEnv ? sqlEnv : "sql/queries";
    try {
        filesystem::create_directories(dataDir);
    } catch (const filesystem::filesystem_error&) {
        cout << "Ошибка: нет доступа к каталогу данных " << dataDir << "\n";
        return 1;
    }
    App app(dataDir, sqlDir);
    app.run();
    return 0;
}
