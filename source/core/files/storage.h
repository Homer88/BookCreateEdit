#pragma once
#include <string>
#include <vector>

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual bool exists(const std::string& rel) = 0;
    virtual bool dirExists(const std::string& rel) = 0;
    virtual bool readAll(const std::string& rel, std::string& out) = 0;
    virtual bool writeAll(const std::string& rel, const std::string& data) = 0;
    virtual bool replaceAtomically(const std::string& rel, const std::string& data) = 0;
    virtual bool backup(const std::string& rel) = 0;
    virtual bool mkdir(const std::string& rel) = 0;
    virtual bool remove(const std::string& rel) = 0;
    virtual bool list(const std::string& relDir, std::vector<std::string>& out) = 0;
    virtual std::string nativePath(const std::string& rel) const = 0;
};