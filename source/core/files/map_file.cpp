// map_file.cpp
#include "map_file.h"
#include "project_data.h"
#include <set>

bool MapFile::load(IStorage& storage, std::string* err) {
    std::string raw;
    if (!storage.readAll(FilePath, raw)) {
        if (err) *err = "Не удалось прочитать map.json";
        return false;
    }
    try { data = nlohmann::json::parse(raw).get<MapData>(); }
    catch (const std::exception& e) {
        if (err) *err = std::string("Ошибка map.json: ") + e.what();
        return false;
    }
    return true;
}

bool MapFile::save(IStorage& storage, std::string* err) {
    std::string raw = nlohmann::json(data).dump(2);
    if (!storage.replaceAtomically(FilePath, raw)) {
        if (err) *err = "Не удалось записать map.json";
        return false;
    }
    return true;
}

static bool walkValidate(const std::vector<MapNode>& nodes,
                         const std::set<std::string>& ids,
                         std::string* err) {
    for (auto& n : nodes) {
        if (!n.topicId.empty() && !ids.count(n.topicId)) {
            if (err) *err = "В map.json неизвестный topicId: " + n.topicId;
            return false;
        }
        if (!walkValidate(n.children, ids, err)) return false;
    }
    return true;
}

bool MapFile::validateAgainst(const ProjectData& project, std::string* err) const {
    std::set<std::string> ids;
    for (auto& t : project.topics) ids.insert(t.id);
    return walkValidate(data.nodes, ids, err);
}