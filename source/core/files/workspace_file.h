// workspace_file.h
#pragma once
#include "storage.h"
#include "workspace_data.h"

class WorkspaceFile {
public:
    static constexpr const char* FilePath = "workspace.json";
    bool load(IStorage& storage, std::string* err = nullptr);
    bool save(IStorage& storage, std::string* err = nullptr);
    WorkspaceData data;
};