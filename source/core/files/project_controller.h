// project_controller.h
#pragma once
#include <memory>
#include <string>
#include "storage.h"
#include "project_file.h"
#include "map_file.h"
#include "workspace_file.h"

class ProjectController {
public:
    // Создать новый проект в папке /tmp/mybook.bcp
    bool createNew(IStorage& storage, std::string* err = nullptr);

    // Загрузить три файла + валидация map против project
    bool loadAll(IStorage& storage, std::string* err = nullptr);

    // Сохранить всё (project с .bak, map с .bak, workspace без)
    bool saveAll(IStorage& storage, std::string* err = nullptr);

    // Быстрое сохранение workspace (без .bak)
    bool saveWorkspace(IStorage& storage, std::string* err = nullptr);

    ProjectFile  project;
    MapFile      map;
    WorkspaceFile workspace;
};