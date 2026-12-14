// workspace_file.cpp
#include "workspace_file.h"

bool WorkspaceFile::load(IStorage& storage, std::string* err) {
    std::string raw;
    if (!storage.readAll(FilePath, raw)) {
        if (err) *err = "Не удалось прочитать workspace.json";
        return false;
    }
    try { data = nlohmann::json::parse(raw).get<WorkspaceData>(); }
    catch (const std::exception& e) {
        if (err) *err = std::string("Ошибка workspace.json: ") + e.what();
        return false;
    }
    return true;
}

bool WorkspaceFile::save(IStorage& storage, std::string* err) {
    std::string raw = nlohmann::json(data).dump(2);
    // без .bak — переписывается часто
    if (!storage.writeAll(FilePath, raw)) {
        if (err) *err = "Не удалось записать workspace.json";
        return false;
    }
    return true;
}