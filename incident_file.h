#pragma once
#include "incident.h"
#include <fstream>
#include <string>
#include <vector>

using namespace std;

class IncidentFile {
public:
    explicit IncidentFile(const string& path);

    const string& path() const { return path_; }
    bool exists() const;
    void writeAll(const vector<Incident>& list);
    void openForRead();
    bool next(Incident& out);
    void close();

private:
    void checkHeader(fstream& f);
    void writeHeader(ostream& f);

    string path_;
    fstream reader_;
};
