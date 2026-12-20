#include "incident_file.h"
#include "errors.h"
#include <cassert>
#include <sstream>

int main() {
    Incident item;
    item.id = 7;
    item.title = "Фишинг";
    item.detectedAt = "2026-12-18 10:30";
    item.category = Category::Phishing;

    IncidentFile backup("копия");
    stringstream data;
    backup.writeStream(data, {item});
    auto items = backup.readStream(data);
    assert(items.size() == 1);
    assert(items[0].id == item.id);
    assert(items[0].title == item.title);
    assert(items[0].category == item.category);
    assert(items[0].detectedAt == item.detectedAt);

    string bytes = data.str();
    bytes.pop_back();
    istringstream damaged(bytes);
    try {
        backup.readStream(damaged);
    } catch (const FileError&) {
        return 0;
    }
    return 1;
}
