#pragma once
#include <stdexcept>
#include <string>

using namespace std;

class FileError : public runtime_error {
public:
    explicit FileError(const string& msg) : runtime_error(msg) {}
};

class CancelError : public runtime_error {
public:
    CancelError() : runtime_error("Операция отменена") {}
};

class DbError : public runtime_error {
public:
    explicit DbError(const string& msg) : runtime_error(msg) {}
};
