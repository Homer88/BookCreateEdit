#pragma once
#include "storage.h"
#include <filesystem>

// Реализация IStorage поверх обычной папки на диске.
//
// Это «базовая» реализация: проект bcp — это папка mybook.bcp/ с файлами
// внутри. Когда понадобится ZIP, появится ZipStorage : IStorage, и весь
// остальной код (ProjectFile, MapFile, WorkspaceFile) не изменится.
//
// Все пути (rel) — ОТНОСИТЕЛЬНЫЕ от корня проекта. Абсолютные пути не
// принимаются и не возвращаются: проект должен переноситься.
class FolderStorage : public IStorage {
public:
    // root — абсолютный путь к папке проекта. Существование не проверяется
    // в конструкторе: это делает createNew через mkdir().
    explicit FolderStorage(std::string root);

    bool exists(const std::string& rel) override;      // file exists
    bool dirExists(const std::string& rel) override;   // directory exists
    bool readAll(const std::string& rel, std::string& out) override;
    bool writeAll(const std::string& rel, const std::string& data) override;

    // Атомарная замена файла: пишет во временный .tmp, копирует старую
    // версию в .bak (best-effort), затем rename .tmp → цель.
    //
    // На POSIX rename() атомарен в пределах одной ФС: если процесс упадёт
    // посреди записи, читатель увидит либо старую, либо новую версию,
    // но НИКОГДА — полузаписанный файл.
    //
    // На Windows rename() не атомарен, если цель существует; поэтому
    // используется копирование + удаление (см. .cpp) — но семантика та же.
    bool replaceAtomically(const std::string& rel, const std::string& data) override;

    // Копия файла в rel + ".bak". Возвращает false, если исходного нет.
    // Используется, когда replaceAtomically() вызывать нежелательно
    // (например, для ручной ротации бэкапов в autosave).
    bool backup(const std::string& rel) override;

    // Рекурсивно создаёт папку (аналог mkdir -p). Возвращает true,
    // если папка в итоге существует, даже если создавать было нечего.
    bool mkdir(const std::string& rel) override;

    // Удаляет файл. Отсутствие файла — не ошибка (best-effort).
    bool remove(const std::string& rel) override;

    // Листинг файлов в папке (не рекурсивно). Возвращает только имена
    // файлов, без пути — чтобы можно было передавать их обратно в readAll()
    // с той же relDir.
    bool list(const std::string& relDir, std::vector<std::string>& out) override;

    // Абсолютный путь для отладки / для передачи в диалоги открытия.
    // НЕ использовать в бизнес-логике: это ломает переносимость проекта.
    std::string nativePath(const std::string& rel) const override;

private:
    // Склейка корня и относительного пути. Гарантирует, что результат
    // не выйдет за пределы m_root (защита от ".." в конфиге).
    std::filesystem::path abs(const std::string& rel) const;

    std::filesystem::path m_root;
};