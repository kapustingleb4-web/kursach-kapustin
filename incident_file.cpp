#include "incident_file.h"
#include "errors.h"
#include <cstdio>
#include <cstring>

using namespace std;

static const char SIGNATURE[8] = {'I', 'N', 'C', 'D', 'B', '0', '1', '\0'};
static const int VERSION = 1;

struct FileHeader {
    char signature[8];
    int version;
    int recordSize;
};

IncidentFile::IncidentFile(const string& path) : path_(path) {}

bool IncidentFile::exists() const {
    ifstream f(path_, ios::binary);
    return f.good();
}

void IncidentFile::writeHeader(ostream& f) {
    FileHeader h;
    memcpy(h.signature, SIGNATURE, sizeof(SIGNATURE));
    h.version = VERSION;
    h.recordSize = sizeof(IncidentRecord);
    f.write((const char*)&h, sizeof(h));
}

void IncidentFile::checkHeader(istream& f) {
    f.seekg(0, ios::end);
    long long size = f.tellg();
    f.seekg(0, ios::beg);
    FileHeader h;
    if (size < (long long)sizeof(h) || !f.read((char*)&h, sizeof(h)))
        throw FileError("Файл " + path_ + " повреждён или имеет неверный формат");
    // После заголовка должны идти только целые записи
    if (memcmp(h.signature, SIGNATURE, sizeof(SIGNATURE)) != 0 || h.version != VERSION ||
        h.recordSize != (int)sizeof(IncidentRecord) || (size - (long long)sizeof(h)) % sizeof(IncidentRecord) != 0)
        throw FileError("Файл " + path_ + " имеет неверный формат");
}

void IncidentFile::writeAll(const vector<Incident>& list) {
    // Пишем во временный файл, чтобы не потерять старый
    string tempPath = path_ + ".tmp";
    {
        ofstream out(tempPath, ios::binary | ios::trunc);
        if (!out) throw FileError("Не удалось создать файл " + path_ + " (нет доступа)");
        writeStream(out, list);
        if (!out) {
            out.close();
            remove(tempPath.c_str());
            throw FileError("Ошибка записи файла " + path_);
        }
    }
    if (rename(tempPath.c_str(), path_.c_str()) != 0) throw FileError("Не удалось заменить файл " + path_);
}

void IncidentFile::openForRead() {
    close();
    if (!exists()) throw FileError("Файл " + path_ + " не найден");
    reader_.open(path_, ios::in | ios::binary);
    if (!reader_) throw FileError("Нет доступа к файлу " + path_);
    checkHeader(reader_);
}

bool IncidentFile::next(Incident& out) {
    IncidentRecord rec;
    if (!reader_.read((char*)&rec, sizeof(rec))) {
        if (reader_.gcount() != 0) throw FileError("Ошибка чтения файла " + path_);
        return false;
    }
    if (!isValidRecord(rec)) throw FileError("Файл " + path_ + " содержит повреждённую запись");
    out = fromRecord(rec);
    return true;
}

void IncidentFile::close() {
    if (reader_.is_open()) reader_.close();
    reader_.clear();
}


void IncidentFile::writeStream(ostream& out, const vector<Incident>& list) {
    writeHeader(out);
    for (const auto& item : list) {
        auto rec = toRecord(item);
        out.write(reinterpret_cast<const char*>(&rec), sizeof(rec));
    }
}

vector<Incident> IncidentFile::readStream(istream& in) {
    checkHeader(in);
    vector<Incident> items;
    IncidentRecord rec;
    while (in.read(reinterpret_cast<char*>(&rec), sizeof(rec))) {
        if (!isValidRecord(rec)) throw FileError("Повреждённая запись");
        items.push_back(fromRecord(rec));
    }
    if (!in.eof() || in.gcount()) throw FileError("Ошибка чтения копии");
    return items;
}
