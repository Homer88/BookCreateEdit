// map_file.h
#pragma once
#include "storage.h"
#include "map_data.h"

class MapFile {
public:
    static constexpr const char* FilePath = "map.json";
    bool load(IStorage& storage, std::string* err = nullptr);
    bool save(IStorage& storage, std::string* err = nullptr);
    // Проверка, что все topicId из дерева существуют в project.topics
    bool validateAgainst(const ProjectData& project, std::string* err = nullptr) const;

    MapData data;
};