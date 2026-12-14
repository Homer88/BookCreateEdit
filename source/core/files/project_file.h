#pragma once
#include "storage.h"
#include "project_data.h"

// Чтение/запись project.json — «паспорта» проекта.
//
// Класс ничего не знает про map.json, workspace.json и content/*.xhtml:
// его зона ответственности — один файл. Координация — в ProjectController.
class ProjectFile {
public:
    // Имя файла в корне проекта. Константа, чтобы не хардкодить строку
    // в ProjectController::createNew и в диагностических сообщениях.
    static constexpr const char* ManifestPath = "project.json";

    // Загрузить project.json из storage. После чтения выполняет validate().
    // При ошибке возвращает false и пишет причину в *err (если err != nullptr).
    bool load(IStorage& storage, std::string* err = nullptr);

    // Сохранить project.json. Перед записью обновляет data.modified на
    // текущее UTC-время. Запись атомарная (tmp → rename), старая версия
    // уходит в project.json.bak.
    bool save(IStorage& storage, std::string* err = nullptr);

    // Структурная валидация:
    //   * format == "bcp", formatVersion в поддерживаемом диапазоне;
    //   * Topic::id не пустые и не дублируются;
    //   * contextIds не дублируются (глобально по проекту);
    //   * не больше одного Asset с role == "cover".
    // Возвращает false при первой ошибке.
    bool validate(std::string* err = nullptr) const;

    ProjectData data;
};