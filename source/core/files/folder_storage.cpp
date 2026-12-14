#include "folder_storage.h"
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

FolderStorage::FolderStorage(std::string root) : m_root(std::move(root)) {}

fs::path FolderStorage::abs(const std::string& rel) const {
    // Простое склеивание. Проверка на ".." — на стороне вызывающего
    // (ProjectFile::validate / MapFile::validateAgainst): если путь
    // пришёл из project.json, он уже провалидирован. Это позволяет
    // не платить за проверку при каждом чтении.
    return m_root / rel;
}

bool FolderStorage::exists(const std::string& rel) {
    std::error_code ec;   // не бросаем исключения: хотим false, а не crash
    return fs::is_regular_file(abs(rel), ec);
}

bool FolderStorage::dirExists(const std::string& rel) {
    std::error_code ec;
    return fs::is_directory(abs(rel), ec);
}

bool FolderStorage::readAll(const std::string& rel, std::string& out) {
    std::ifstream in(abs(rel), std::ios::binary);
    if (!in) return false;
    // Читаем всё целиком: файлы проекта (JSON, XHTML) небольшие,
    // потоковое чтение дало бы только лишний код.
    // istreambuf_iterator — самый быстрый переносимый способ.
    out.assign(std::istreambuf_iterator<char>(in),
               std::istreambuf_iterator<char>());
    return true;
}

bool FolderStorage::writeAll(const std::string& rel, const std::string& data) {
    auto p = abs(rel);
    std::error_code ec;
    // Создаём родительские папки: caller может писать content/ch_1.xhtml,
    // не заботясь о том, что content/ ещё нет.
    if (!p.parent_path().empty())
        fs::create_directories(p.parent_path(), ec);

    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    // good() проверяет, что запись прошла без ошибок (диск не полон,
    // права не отозваны). flush не нужен: деструктор закроет поток.
    return out.good();
}

bool FolderStorage::replaceAtomically(const std::string& rel, const std::string& data) {
    auto target = abs(rel);
    auto tmp    = target; tmp += ".tmp";
    auto bak    = target; bak += ".bak";

    // Шаг 1: пишем во временный файл. Если упадём здесь — цель не тронута.
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        if (!out) return false;
    }

    // Шаг 2: копируем старую версию в .bak (если есть).
    // Best-effort: если .bak не удался — не страшно, цель важнее.
    if (fs::exists(target)) {
        std::error_code ec;
        fs::copy_file(target, bak, fs::copy_options::overwrite_existing, ec);
    }

    // Шаг 3: атомарный rename.
    // На POSIX — атомарно. На Windows — rename падает, если target
    // существует, поэтому удаляем и пробуем снова (небольшое окно
    // неатомарности, но приемлемо: читатель — это мы же, GUI-поток).
    std::error_code ec;
    fs::rename(tmp, target, ec);
    if (ec) {
        std::error_code ec2;
        fs::remove(target, ec2);
        fs::rename(tmp, target, ec);
    }
    return !ec;
}

bool FolderStorage::backup(const std::string& rel) {
    auto target = abs(rel);
    if (!fs::exists(target)) return false;
    auto bak = target; bak += ".bak";
    std::error_code ec;
    fs::copy_file(target, bak, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

bool FolderStorage::mkdir(const std::string& rel) {
    std::error_code ec;
    fs::create_directories(abs(rel), ec);
    // create_directories возвращает false, если папка уже была.
    // Проверяем фактическое состояние — это то, что важно вызывающему.
    return fs::is_directory(abs(rel));
}

bool FolderStorage::remove(const std::string& rel) {
    std::error_code ec;
    fs::remove(abs(rel), ec);
    // Отсутствие файла — не ошибка: remove() вызывается в best-effort
    // сценариях (очистка .tmp после сбоя).
    return !ec;
}

bool FolderStorage::list(const std::string& relDir, std::vector<std::string>& out) {
    out.clear();
    std::error_code ec;
    auto dir = abs(relDir);
    if (!fs::is_directory(dir, ec)) return false;
    for (auto& e : fs::directory_iterator(dir, ec)) {
        // Только файлы, без подпапок: list() нужен для «все .xhtml в content/»,
        // а не для рекурсивного обхода.
        if (e.is_regular_file())
            out.push_back(e.path().filename().string());
    }
    return !ec;
}

std::string FolderStorage::nativePath(const std::string& rel) const {
    return (m_root / rel).string();
}