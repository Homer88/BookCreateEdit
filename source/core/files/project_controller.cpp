// project_controller.cpp
#include "project_controller.h"
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <random>

// Те же утилиты, что в project_file.cpp (можно вынести в common.h)
static std::string nowIso8601();
static std::string makeUuid();
static std::string newId();

bool ProjectController::createNew(IStorage& storage, std::string* err) {
    // 1. Папки
    storage.mkdir("content");
    storage.mkdir("assets/images");
    storage.mkdir("assets/icons");
    storage.mkdir("assets/css");
    storage.mkdir("templates");

    // 2. Дефолты проекта
    project = ProjectFile{};
    project.data = ProjectData{};
    project.data.generator   = { "BookCreateEdit", "0.1.0" };
    project.data.identifier  = "urn:uuid:" + makeUuid();
    project.data.created     = nowIso8601();
    project.data.modified    = project.data.created;
    project.data.language    = "ru";
    project.data.title       = "Без названия";

    // дефолтные builds — все форматы
    project.data.builds = {
        {"CHM","HTML Help","chm"}, {"PDF","PDF Manual","pdf"},
        {"EPUB","EPUB","epub"},    {"MOBI","Mobi","mobi"},
        {"FB2","FictionBook 2","fb2"}, {"FB3","FictionBook 3","fb3"},
        {"DOCX","Word","docx"},    {"DOC","Word 97-2003","doc"},
        {"RTF","RTF","rtf"},       {"HTML","HTML","html"},
        {"TXT","Plain text","txt"},{"MD","Markdown","md"},
        {"EXE","Windows Reader","exe"},{"ELF","Linux Reader","elf"},
        {"MACHO","macOS Reader","macho"},{"HM","Help & Manual","helpandmain"},
        {"VISUAL","VS Help","visual"}
    };

    // 3. Первая тема
    Topic t;
    t.id = newId();
    t.file = "content/introduction.xhtml";
    t.title = "Введение";
    t.type = "normal";
    t.anchor = "intro";
    project.data.topics.push_back(t);

    // 4. XHTML-файл темы
    std::string xhtml =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<!DOCTYPE html>\n"
        "<html xmlns=\"http://www.w3.org/1999/xhtml\" xml:lang=\"ru\" lang=\"ru\">\n"
        "<head><meta charset=\"UTF-8\"/><title>Введение</title></head>\n"
        "<body>\n<h1 id=\"intro\">Введение</h1>\n<p></p>\n</body>\n</html>\n";
    storage.writeAll(t.file, xhtml);

    // 5. map.json — одна тема в корне
    map = MapFile{};
    map.data.nodes.push_back(MapNode{ "Введение", t.id, {} });

    // 6. workspace.json
    workspace = WorkspaceFile{};
    workspace.data.currentTopicId = t.id;
    workspace.data.cursor.topicId = t.id;

    // 7. Сохранить всё
    return saveAll(storage, err);
}

bool ProjectController::loadAll(IStorage& storage, std::string* err) {
    if (!project.load(storage, err))   return false;
    if (!map.load(storage, err))       return false;
    if (!workspace.load(storage, err)) return false;
    if (!map.validateAgainst(project.data, err)) return false;
    return true;
}

bool ProjectController::saveAll(IStorage& storage, std::string* err) {
    if (!project.save(storage, err))   return false;
    if (!map.save(storage, err))       return false;
    if (!workspace.save(storage, err)) return false;
    return true;
}

bool ProjectController::saveWorkspace(IStorage& storage, std::string* err) {
    return workspace.save(storage, err);
}

// Заглушки для static-функций (реализации — как в project_file.cpp)