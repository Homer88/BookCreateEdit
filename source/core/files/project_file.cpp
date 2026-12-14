#include "project_file.h"
#include "common.h"
#include <set>

bool ProjectFile::load(IStorage& storage, std::string* err) {
    std::string raw;
    if (!storage.readAll(ManifestPath, raw)) {
        if (err) *err = "Не удалось прочитать project.json";
        return false;
    }

    // Парсинг в два шага: сначала синтаксис JSON, потом схема.
    // Это даёт разные сообщения об ошибках — «битый JSON» vs «нет поля id».
    nlohmann::json j;
    try {
        j = nlohmann::json::parse(raw);
    } catch (const std::exception& e) {
        if (err) *err = std::string("Ошибка JSON: ") + e.what();
        return false;
    }

    try {
        data = j.get<ProjectData>();
    } catch (const std::exception& e) {
        // Сюда попадаем, если тип поля не совпал: например, "title": 42
        // вместо строки. from_json использует .value(), поэтому большинство
        // несоответствий молча станет дефолтом; исключение — только для
        // структур, которые не удалось разобрать целиком.
        if (err) *err = std::string("Ошибка схемы: ") + e.what();
        return false;
    }

    // Структурная валидация ПОСЛЕ парсинга: так мы ловим семантические
    // ошибки (дубли id), которые JSON-парсер пропустит.
    return validate(err);
}

bool ProjectFile::save(IStorage& storage, std::string* err) {
    // modified обновляется здесь, а не в вызывающем коде, — чтобы
    // гарантировать: любой save() даёт актуальную метку.
    data.modified = nowIso8601();

    nlohmann::json j = data;
    // dump(2) — с отступами в 2 пробела. Размер не критичен, зато
    // project.json читаем глазами и диффится построчно в git.
    std::string raw = j.dump(2);

    // replaceAtomically: tmp → .bak → rename. Если приложение упадёт
    // посреди сохранения, читатель увидит старый project.json.
    if (!storage.replaceAtomically(ManifestPath, raw)) {
        if (err) *err = "Не удалось записать project.json";
        return false;
    }
    return true;
}

bool ProjectFile::validate(std::string* err) const {
    // format — маркер «это наш проект». Если пользователь переименовал
    // project.json из чужого проекта, format будет другим.
    if (data.format != "bcp") {
        if (err) *err = "Формат не bcp";
        return false;
    }

    // formatVersion — целое. Если файл создан более новой версией —
    // отказываемся открывать: неизвестные поля могут быть критичны.
    if (data.formatVersion < 1 || data.formatVersion > 1) {
        if (err) *err = "Неподдерживаемая версия: "
                      + std::to_string(data.formatVersion);
        return false;
    }

    // Уникальность Topic::id. Без этого map.json не сможет однозначно
    // ссылаться на тему, а workspace.currentTopicId — восстанавливаться.
    std::set<std::string> ids;
    for (auto& t : data.topics) {
        if (t.id.empty()) {
            if (err) *err = "Тема без id";
            return false;
        }
        if (!ids.insert(t.id).second) {
            if (err) *err = "Дублирующийся id темы: " + t.id;
            return false;
        }
    }

    // Уникальность contextIds. VS Help 2.0 использует contextId для F1:
    // два одинаковых contextId сломают контекстный help.
    std::set<int> ctx;
    for (auto& t : data.topics) {
        for (int c : t.contextIds) {
            if (!ctx.insert(c).second) {
                if (err) *err = "Дублирующийся contextId: "
                              + std::to_string(c);
                return false;
            }
        }
    }

    // Не больше одной обложки. В EPUB обложка — единственная; если
    // разрешить несколько, экспорт станет неоднозначным.
    int covers = 0;
    for (auto& a : data.assets)
        if (a.role == "cover") ++covers;
    if (covers > 1) {
        if (err) *err = "Больше одной обложки";
        return false;
    }
    return true;
}