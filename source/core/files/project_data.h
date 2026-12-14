#pragma once
#include <string>
#include <vector>
#include <map>
#include <nlohmann/json.hpp>

// ============================================================================
// Структуры данных проекта bcp v1.
//
// Все структуры сериализуются в JSON через ADL-функции to_json/from_json,
// определённые ниже. Это позволяет использовать nlohmann::json как
// прозрачный кодек: `json j = project; project = j.get<ProjectData>();`.
//
// СОГЛАШЕНИЯ:
//   * Пустые строки "" и пустые векторы [] — это валидные значения, они
//     означают «не задано», а не «ошибка». При чтении отсутствующее поле
//     тоже становится дефолтом — старые проекты открываются без миграции.
//   * Все пути (file, path, appIcon, licenseFile...) — ОТНОСИТЕЛЬНЫЕ от корня
//     проекта. Абсолютные пути запрещены: проект должен переноситься.
//   * Временные метки — ISO 8601 UTC: "2026-12-13T10:00:00Z".
//   * Идентификаторы (id) — 8 hex-символов, генерируются один раз и не
//     меняются. По ним ссылаются map.json, workspace.json, colorMarks.
// ============================================================================

// ---------------------------------------------------------------------------
// Автор/переводчик/иллюстратор/редактор книги.
// role — стандартные MARC-роли: "aut" (автор), "trl" (переводчик),
// "ill" (иллюстратор), "edt" (редактор), "aui" (автор вступления),
// "cmp" (составитель), "pbl" (издатель).
// ---------------------------------------------------------------------------
struct Creator {
    std::string name;   // "Иван Иванов"
    std::string role;   // "aut"
};

// ---------------------------------------------------------------------------
// Издание книги. Используется для переводных и переизданных книг.
// number — "1", "2" (номер издания), label — "исправленное и дополненное",
// date — дата этого издания (может отличаться от общей даты книги).
// ---------------------------------------------------------------------------
struct Edition {
    std::string number;
    std::string label;
    std::string date;
};

// ---------------------------------------------------------------------------
// Серия, к которой относится книга (цикл, многотомник).
// index — номер внутри серии (1, 2, 3...). 0 = не задан.
// ---------------------------------------------------------------------------
struct Series {
    std::string name;   // "Песнь Льда и Пламени"
    int         index = 0;
};

// ---------------------------------------------------------------------------
// Версия ДОКУМЕНТА (не формата bcp — версия формата в ProjectData::formatVersion).
// Позволяет пользователю вести "1.2.3" книги независимо от версии формата.
// label — произвольная метка: "beta", "rc1", "final".
// ---------------------------------------------------------------------------
struct DocVersion {
    int         major = 1;
    int         minor = 0;
    int         build = 0;
    std::string label;
};

// ---------------------------------------------------------------------------
// Сведения о программе, создавшей проект. Нужно для баг-репортов
// и для отладки несовместимостей между версиями.
// ---------------------------------------------------------------------------
struct Generator {
    std::string name;      // "BookCreateEdit"
    std::string version;   // "0.1.0"
};

// ---------------------------------------------------------------------------
// Описание шрифта. Используется в Defaults::fonts для body/code/note.
//
// unit: "pt" (типографский пункт, для PDF/DOCX/RTF) или "px" (для HTML/CHM).
//       При экспорте плагин конвертирует по необходимости.
// weight: "normal", "bold", "light", "600" и т.п. (CSS-значения).
// color/background/border — hex: "#RRGGBB".
//
// background/border/icon используются только для note-шрифта:
// для body и code они игнорируются и при сериализации не пишутся.
// ---------------------------------------------------------------------------
struct FontSpec {
    std::string family = "Georgia";   // имя семейства шрифтов
    double      size   = 12;          // размер в единицах unit
    std::string unit   = "pt";        // "pt" | "px"
    std::string weight = "normal";    // CSS font-weight
    bool        italic = false;
    std::string color  = "#000000";   // цвет текста

    // Только для note (см. ниже):
    std::string background;           // цвет фона плашки
    std::string border;               // цвет рамки
    std::string icon;                 // путь к иконке (assets/icons/...)
};

// ---------------------------------------------------------------------------
// Оформление ОДНОГО типа заметки (admonition). Стандартные типы:
// tip, note, warning, danger. Каждый тип может иметь свой фон/рамку/иконку.
// Общие параметры (family, size, weight) берутся из NoteFontSpec.
// ---------------------------------------------------------------------------
struct NoteTypeSpec {
    std::string background;
    std::string border;
    std::string icon;
};

// ---------------------------------------------------------------------------
// Шрифт и оформление «заметок» (admonitions). Наследует FontSpec
// (общие параметры текста) и добавляет карту types для разных типов заметок.
// ---------------------------------------------------------------------------
struct NoteFontSpec : FontSpec {
    std::map<std::string, NoteTypeSpec> types;
};

// ---------------------------------------------------------------------------
// Три роли шрифтов в книге: основной текст, код (моноширинный),
// заметки (callout-блоки).
// ---------------------------------------------------------------------------
struct FontsDefaults {
    FontSpec     body;   // основной текст
    FontSpec     code;   // <code>, <pre>
    NoteFontSpec note;   // tip/note/warning/danger
};

// ---------------------------------------------------------------------------
// Настройки автосохранения.
// copies — сколько версий хранить (ротация .bak или history/snapshots/).
// ---------------------------------------------------------------------------
struct AutosaveDefaults {
    bool enabled         = true;
    int  intervalSeconds = 120;   // период автосохранения
    int  copies          = 5;     // сколько копий хранить
};

// ---------------------------------------------------------------------------
// Базовые настройки проекта. Копируются из настроек программы при создании,
// после чего живут в проекте независимо. Применяются ко всему контенту,
// у которого нет явного переопределения.
//
// projectType: "general" (общий, можно делиться) или "local" (личный).
// encoding: кодировка выходных файлов (для legacy CHM — "windows-1251").
// ---------------------------------------------------------------------------
struct Defaults {
    FontsDefaults    fonts;
    AutosaveDefaults autosave;
    std::string      encoding    = "UTF-8";
    std::string      projectType = "general";
};

// ---------------------------------------------------------------------------
// Описание одной целевой сборки (build target). Список builds соответствует
// папкам source/format/: epub, pdf, mobi, fb2, fb3, docx, doc, rtf, html,
// txt, md, exe, elf, macho, helpandmain, visual.
//
// id     — уникальный в проекте (CHM, PDF, EPUB, ...).
// output — идентификатор writer-плагина ("chm", "epub", "helpandmain"...).
// ---------------------------------------------------------------------------
struct BuildSpec {
    std::string id;
    std::string name;
    std::string output;
};

// ---------------------------------------------------------------------------
// Тема — единица контента. Один XHTML-файл = одна тема.
//
// type: "normal" (обычная), "snippet" (переиспользуемый фрагмент,
//       не выводится отдельно), "hidden" (не показывается в навигации).
// builds: список build.id, в которые тема включается. Пусто = во все сборки.
// keywords: индексные ключевые слова (для CHM/VS Help index), НЕ теги книги.
// contextIds: числовые F1-контексты (Visual Studio Help 2.0).
// f1Keywords: строковые F1-ключи (Help Viewer, VS 2012+).
// variables: локальные переопределения project.variables для этой темы.
// anchor: стабильный якорь для внутренних ссылок (id="..." в XHTML).
// ---------------------------------------------------------------------------
struct Topic {
    std::string id;          // 8 hex, стабильный
    std::string file;        // "content/intro.xhtml" (относительно корня)
    std::string title;       // заголовок для TOC
    std::string type = "normal";
    std::string icon;        // путь к иконке для HTML-вывода (видна читателю)
    std::string anchor;      // id="intro" в XHTML для внутренних ссылок
    std::vector<std::string> builds;
    std::vector<std::string> keywords;
    std::vector<int>         contextIds;
    std::vector<std::string> f1Keywords;
    std::map<std::string, std::string> variables;
};

// ---------------------------------------------------------------------------
// Ресурс книги: картинка, шрифт, CSS, файл лицензии.
// role: "cover" (обложка, не больше одной), "illustration" (картинка в тексте),
//       "font", "stylesheet", "" (без роли).
// mime: "image/png", "font/ttf", "text/css" — для OPF-манифеста при экспорте.
// ---------------------------------------------------------------------------
struct Asset {
    std::string id;
    std::string path;   // "assets/images/cover.png"
    std::string mime;
    std::string role;
};

// ---------------------------------------------------------------------------
// Оформление книги: шаблоны, стили, направление письма.
// pageProgression: "ltr" (слева-направо) или "rtl" (арабский, иврит).
// ---------------------------------------------------------------------------
struct Presentation {
    std::string defaultTemplate;   // "templates/topic_default.xhtml"
    std::vector<std::string> styles; // "assets/css/book.css"
    std::string pageProgression = "ltr";
};

// ---------------------------------------------------------------------------
// Цветовой маркер темы (общий для всех читателей проекта).
// Например, "важная глава" — жёлтый. Виден в редакторе, экспортируется
// в форматы, которые поддерживают цветовую разметку.
// ---------------------------------------------------------------------------
struct ColorMark {
    std::string topicId;
    std::string color;    // "yellow", "#FFEB3B", ...
    std::string note;     // произвольный текст
};

// ---------------------------------------------------------------------------
// Настройки CHM (HTML Help Workshop).
// windowName — имя окна для [WINDOWS] секции в .hhp.
// ---------------------------------------------------------------------------
struct ChmHelp {
    std::string title;
    std::string defaultTopic;
    std::string windowName;
};

// ---------------------------------------------------------------------------
// Настройки Help & Manual (экспорт в .hmxp / .hmskin).
// ---------------------------------------------------------------------------
struct HelpAndManual {
    std::string projectFile;
    std::string skinFile;
};

// ---------------------------------------------------------------------------
// Настройки Visual Studio Help.
// generation: "help2" (HxS, VS 2002-2010) или "helpviewer" (mshc, VS 2012+).
// namespace/collection — атрибуция (к какой «книге справки» относится тема).
// attributes — фильтры Help Viewer (product, version).
// ---------------------------------------------------------------------------
struct VisualHelp {
    std::string generation = "helpviewer";
    std::string ns;             // namespace (видит читатель)
    std::string collection;
    std::string vendor;
    std::string locale;         // "ru-RU"
    std::string productVersion; // "1.2.3" — фильтр
    std::string defaultTopic;
    std::map<std::string, std::string> attributes;
    std::string contextWindow;  // "ms-help://..."
};

// ---------------------------------------------------------------------------
// Все help-системы проекта в одном месте. Каждая — независима.
// Плагин CHM читает только chm, H&M — только helpandmanual и т.д.
// ---------------------------------------------------------------------------
struct HelpSystem {
    ChmHelp         chm;
    HelpAndManual   helpandmanual;
    VisualHelp      visual;
};

// ---------------------------------------------------------------------------
// Настройки окна самочитаемого вьювера (exe/ELF/MACHO).
// titleTemplate может содержать {{VARIABLES}} из project.variables.
// ---------------------------------------------------------------------------
struct ViewerWindow {
    std::string titleTemplate;
    int         width  = 1024;
    int         height = 768;
    bool        resizable      = true;
    std::string startTopicId;    // с какой темы начинать
    bool        startFullscreen = false;
};

// ---------------------------------------------------------------------------
// Брендинг вьювера: иконка приложения, splash, "О программе", лицензия.
// ---------------------------------------------------------------------------
struct ViewerBranding {
    std::string appIcon;       // "assets/icons/app.ico"
    std::string splashImage;
    std::string aboutText;
    std::string licenseFile;   // "assets/license.txt"
};

// ---------------------------------------------------------------------------
// UI-элементы вьювера: что показывать и в каком порядке.
// toolbar — упорядоченный список кнопок: "back","forward","home","search",
// "print","zoom", ...
// ---------------------------------------------------------------------------
struct ViewerUi {
    bool        showToc       = true;
    bool        showSearch    = true;
    bool        showIndex     = true;
    bool        showBookmarks = true;
    std::vector<std::string> toolbar;
    std::string theme = "light";   // "light" | "dark"
};

// ---------------------------------------------------------------------------
// Функциональные флаги вьювера. password — если задан, читатель вводит
// пароль при запуске (простая защита от «просто открыть»).
// ---------------------------------------------------------------------------
struct ViewerFeatures {
    bool        fullTextSearch = true;
    bool        printAllowed   = true;
    bool        copyAllowed    = true;
    std::string password;
};

// ---------------------------------------------------------------------------
// Параметры встраивания книги в исполняемый файл.
// compression: "none" | "normal" | "max".
// singleFile: всё в одном файле (true) или рядом с .exe (false).
// ---------------------------------------------------------------------------
struct ViewerEmbed {
    std::string compression = "normal";
    bool        singleFile  = true;
};

// ---------------------------------------------------------------------------
// Все настройки самочитаемого вьювера в одном месте. Используется плагинами
// exe/ELF/MACHO; остальные плагины эту секцию игнорируют.
// ---------------------------------------------------------------------------
struct Viewer {
    ViewerWindow   window;
    ViewerBranding branding;
    ViewerUi       ui;
    ViewerFeatures features;
    ViewerEmbed    embed;
};

// ---------------------------------------------------------------------------
// Запись в истории публикаций: когда и во что собирали проект.
// Плагинам не нужно, но полезно для UI («когда я последний раз публиковал?»).
// ---------------------------------------------------------------------------
struct PublicationEntry {
    std::string build;   // "ELF", "EPUB", ...
    std::string date;    // ISO 8601
    std::string version;
    std::string note;
};

// ============================================================================
// Корневая структура project.json.
//
// Поля сгруппированы по смыслу:
//   * Идентификация: format, formatVersion, generator, identifier
//   * Метаданные книги: title..rights
//   * Настройки: defaults
//   * Сборки: builds
//   * Переменные: variables
//   * Контент: topics, assets, presentation, colorMarks
//   * Help-системы: helpSystem
//   * Вьювер: viewer
//   * История: publicationHistory
//
// Поля created/modified — служебные, обновляются при каждом save().
// ============================================================================
struct ProjectData {
    // --- Идентификация формата ---
    std::string format        = "bcp";   // маркер «это наш проект»
    int         formatVersion = 1;       // версия схемы bcp
    Generator   generator;               // кто создал
    std::string identifier;              // urn:uuid:..., стабильный

    // --- Основные метаданные книги ---
    std::string title = "Без названия";
    std::string subtitle;
    std::string originalTitle;           // название на языке оригинала
    std::string language = "ru";         // BCP 47
    std::string created;                 // ISO 8601, не меняется
    std::string modified;                // ISO 8601, обновляется

    DocVersion  version;                 // версия документа (не формата!)
    std::vector<Creator> creators;       // авторы, переводчики, ...

    std::string publisher;
    std::string publishPlace;
    std::string date;                    // дата издания
    Edition     edition;
    Series      series;
    std::string isbn;
    std::string description;
    std::vector<std::string> keywords;   // теги книги (не topic.keywords!)
    std::string license;                 // "CC-BY-4.0" и т.п.
    std::string rights;                  // свободный текст копирайта

    // --- Настройки проекта ---
    Defaults    defaults;

    // --- Целевые сборки (форматы, в которые можно публиковать) ---
    std::vector<BuildSpec> builds;

    // --- Глобальные переменные подстановки {{NAME}} ---
    std::map<std::string, std::string> variables;

    // --- Контент ---
    std::vector<Topic>     topics;       // реестр всех тем (и сниппетов)
    std::vector<Asset>     assets;       // ресурсы
    Presentation           presentation;
    std::vector<ColorMark> colorMarks;   // общие маркеры тем

    // --- Help-системы ---
    HelpSystem helpSystem;

    // --- Вьювер для самочитаемых форматов ---
    Viewer viewer;

    // --- История публикаций ---
    std::vector<PublicationEntry> publicationHistory;
};

// ============================================================================
// ADL-сериализация в nlohmann/json.
//
// Для каждой структуры — пара to_json/from_json. from_json использует
// j.value("field", default) — это позволяет открывать старые проекты без
// миграции: отсутствующее поле становится дефолтом из объявления структуры.
//
// to_json пишет ВСЕ поля явно, кроме опциональных в FontSpec
// (background/border/icon — только если непустые), чтобы JSON был
// минимальным, но полным.
// ============================================================================

inline void to_json(nlohmann::json& j, const Creator& c) {
    j = {{"name", c.name}, {"role", c.role}};
}
inline void from_json(const nlohmann::json& j, Creator& c) {
    c.name = j.value("name", "");
    c.role = j.value("role", "");
}

inline void to_json(nlohmann::json& j, const Edition& e) {
    j = {{"number", e.number}, {"label", e.label}, {"date", e.date}};
}
inline void from_json(const nlohmann::json& j, Edition& e) {
    e.number = j.value("number", "");
    e.label  = j.value("label", "");
    e.date   = j.value("date", "");
}

inline void to_json(nlohmann::json& j, const Series& s) {
    j = {{"name", s.name}, {"index", s.index}};
}
inline void from_json(const nlohmann::json& j, Series& s) {
    s.name  = j.value("name", "");
    s.index = j.value("index", 0);
}

inline void to_json(nlohmann::json& j, const DocVersion& v) {
    j = {{"major", v.major}, {"minor", v.minor},
         {"build", v.build}, {"label", v.label}};
}
inline void from_json(const nlohmann::json& j, DocVersion& v) {
    v.major = j.value("major", 1);
    v.minor = j.value("minor", 0);
    v.build = j.value("build", 0);
    v.label = j.value("label", "");
}

inline void to_json(nlohmann::json& j, const Generator& g) {
    j = {{"name", g.name}, {"version", g.version}};
}
inline void from_json(const nlohmann::json& j, Generator& g) {
    g.name    = j.value("name", "");
    g.version = j.value("version", "");
}

inline void to_json(nlohmann::json& j, const FontSpec& f) {
    j = {{"family", f.family}, {"size",   f.size},
         {"unit",   f.unit},   {"weight", f.weight},
         {"italic", f.italic}, {"color",  f.color}};
    // Опциональные поля — только для note. Пишем, если заданы,
    // чтобы не засорять JSON body/code пустыми ключами.
    if (!f.background.empty()) j["background"] = f.background;
    if (!f.border.empty())     j["border"]     = f.border;
    if (!f.icon.empty())       j["icon"]       = f.icon;
}
inline void from_json(const nlohmann::json& j, FontSpec& f) {
    f.family     = j.value("family", "Georgia");
    f.size       = j.value("size",   12.0);
    f.unit       = j.value("unit",   "pt");
    f.weight     = j.value("weight", "normal");
    f.italic     = j.value("italic", false);
    f.color      = j.value("color",  "#000000");
    f.background = j.value("background", "");
    f.border     = j.value("border",     "");
    f.icon       = j.value("icon",       "");
}

inline void to_json(nlohmann::json& j, const NoteTypeSpec& n) {
    j = {{"background", n.background},
         {"border",     n.border},
         {"icon",       n.icon}};
}
inline void from_json(const nlohmann::json& j, NoteTypeSpec& n) {
    n.background = j.value("background", "");
    n.border     = j.value("border",     "");
    n.icon       = j.value("icon",       "");
}

inline void to_json(nlohmann::json& j, const NoteFontSpec& n) {
    // Сериализуем базовый FontSpec, затем добавляем types
    to_json(j, static_cast<const FontSpec&>(n));
    j["types"] = n.types;
}
inline void from_json(const nlohmann::json& j, NoteFontSpec& n) {
    from_json(j, static_cast<FontSpec&>(n));
    if (j.contains("types") && j["types"].is_object())
        n.types = j["types"].get<std::map<std::string, NoteTypeSpec>>();
}

inline void to_json(nlohmann::json& j, const FontsDefaults& f) {
    j = {{"body", f.body}, {"code", f.code}, {"note", f.note}};
}
inline void from_json(const nlohmann::json& j, FontsDefaults& f) {
    f.body = j.value("body", FontSpec{});
    f.code = j.value("code", FontSpec{});
    f.note = j.value("note", NoteFontSpec{});
}

inline void to_json(nlohmann::json& j, const AutosaveDefaults& a) {
    j = {{"enabled", a.enabled},
         {"intervalSeconds", a.intervalSeconds},
         {"copies", a.copies}};
}
inline void from_json(const nlohmann::json& j, AutosaveDefaults& a) {
    a.enabled         = j.value("enabled", true);
    a.intervalSeconds = j.value("intervalSeconds", 120);
    a.copies          = j.value("copies", 5);
}

inline void to_json(nlohmann::json& j, const Defaults& d) {
    j = {{"fonts",       d.fonts},
         {"autosave",    d.autosave},
         {"encoding",    d.encoding},
         {"projectType", d.projectType}};
}
inline void from_json(const nlohmann::json& j, Defaults& d) {
    d.fonts       = j.value("fonts",       FontsDefaults{});
    d.autosave    = j.value("autosave",    AutosaveDefaults{});
    d.encoding    = j.value("encoding",    "UTF-8");
    d.projectType = j.value("projectType", "general");
}

inline void to_json(nlohmann::json& j, const BuildSpec& b) {
    j = {{"id", b.id}, {"name", b.name}, {"output", b.output}};
}
inline void from_json(const nlohmann::json& j, BuildSpec& b) {
    b.id     = j.value("id", "");
    b.name   = j.value("name", "");
    b.output = j.value("output", "");
}

inline void to_json(nlohmann::json& j, const Topic& t) {
    j = {{"id",          t.id},
         {"file",        t.file},
         {"title",       t.title},
         {"type",        t.type},
         {"icon",        t.icon},
         {"anchor",      t.anchor},
         {"builds",      t.builds},
         {"keywords",    t.keywords},
         {"variables",   t.variables},
         {"contextIds",  t.contextIds},
         {"f1Keywords",  t.f1Keywords}};
}
inline void from_json(const nlohmann::json& j, Topic& t) {
    t.id      = j.value("id", "");
    t.file    = j.value("file", "");
    t.title   = j.value("title", "");
    t.type    = j.value("type", "normal");
    t.icon    = j.value("icon", "");
    t.anchor  = j.value("anchor", "");
    t.builds     = j.value("builds",     std::vector<std::string>{});
    t.keywords   = j.value("keywords",   std::vector<std::string>{});
    t.f1Keywords = j.value("f1Keywords", std::vector<std::string>{});
    t.contextIds = j.value("contextIds", std::vector<int>{});
    if (j.contains("variables") && j["variables"].is_object())
        t.variables = j["variables"].get<std::map<std::string, std::string>>();
}

inline void to_json(nlohmann::json& j, const Asset& a) {
    j = {{"id", a.id}, {"path", a.path},
         {"mime", a.mime}, {"role", a.role}};
}
inline void from_json(const nlohmann::json& j, Asset& a) {
    a.id   = j.value("id", "");
    a.path = j.value("path", "");
    a.mime = j.value("mime", "");
    a.role = j.value("role", "");
}

inline void to_json(nlohmann::json& j, const Presentation& p) {
    j = {{"templates", {{"default", p.defaultTemplate}}},
         {"styles",          p.styles},
         {"pageProgression", p.pageProgression}};
}
inline void from_json(const nlohmann::json& j, Presentation& p) {
    if (j.contains("templates") && j["templates"].is_object())
        p.defaultTemplate = j["templates"].value("default", "");
    p.styles          = j.value("styles", std::vector<std::string>{});
    p.pageProgression = j.value("pageProgression", "ltr");
}

inline void to_json(nlohmann::json& j, const ColorMark& c) {
    j = {{"topicId", c.topicId},
         {"color",   c.color},
         {"note",    c.note}};
}
inline void from_json(const nlohmann::json& j, ColorMark& c) {
    c.topicId = j.value("topicId", "");
    c.color   = j.value("color", "");
    c.note    = j.value("note", "");
}

inline void to_json(nlohmann::json& j, const ChmHelp& c) {
    j = {{"title",        c.title},
         {"defaultTopic", c.defaultTopic},
         {"windowName",   c.windowName}};
}
inline void from_json(const nlohmann::json& j, ChmHelp& c) {
    c.title        = j.value("title", "");
    c.defaultTopic = j.value("defaultTopic", "");
    c.windowName   = j.value("windowName", "");
}

inline void to_json(nlohmann::json& j, const HelpAndManual& h) {
    j = {{"projectFile", h.projectFile},
         {"skinFile",    h.skinFile}};
}
inline void from_json(const nlohmann::json& j, HelpAndManual& h) {
    h.projectFile = j.value("projectFile", "");
    h.skinFile    = j.value("skinFile", "");
}

inline void to_json(nlohmann::json& j, const VisualHelp& v) {
    j = {{"generation",     v.generation},
         {"namespace",      v.ns},
         {"collection",     v.collection},
         {"vendor",         v.vendor},
         {"locale",         v.locale},
         {"productVersion", v.productVersion},
         {"defaultTopic",   v.defaultTopic},
         {"attributes",     v.attributes},
         {"contextWindow",  v.contextWindow}};
}
inline void from_json(const nlohmann::json& j, VisualHelp& v) {
    v.generation     = j.value("generation", "helpviewer");
    v.ns             = j.value("namespace", "");
    v.collection     = j.value("collection", "");
    v.vendor         = j.value("vendor", "");
    v.locale         = j.value("locale", "");
    v.productVersion = j.value("productVersion", "");
    v.defaultTopic   = j.value("defaultTopic", "");
    v.contextWindow  = j.value("contextWindow", "");
    if (j.contains("attributes") && j["attributes"].is_object())
        v.attributes = j["attributes"].get<std::map<std::string, std::string>>();
}

inline void to_json(nlohmann::json& j, const HelpSystem& h) {
    j = {{"chm",           h.chm},
         {"helpandmanual", h.helpandmanual},
         {"visual",        h.visual}};
}
inline void from_json(const nlohmann::json& j, HelpSystem& h) {
    h.chm           = j.value("chm",           ChmHelp{});
    h.helpandmanual = j.value("helpandmanual", HelpAndManual{});
    h.visual        = j.value("visual",        VisualHelp{});
}

inline void to_json(nlohmann::json& j, const ViewerWindow& w) {
    j = {{"titleTemplate",   w.titleTemplate},
         {"width",           w.width},
         {"height",          w.height},
         {"resizable",       w.resizable},
         {"startTopicId",    w.startTopicId},
         {"startFullscreen", w.startFullscreen}};
}
inline void from_json(const nlohmann::json& j, ViewerWindow& w) {
    w.titleTemplate   = j.value("titleTemplate", "");
    w.width           = j.value("width", 1024);
    w.height          = j.value("height", 768);
    w.resizable       = j.value("resizable", true);
    w.startTopicId    = j.value("startTopicId", "");
    w.startFullscreen = j.value("startFullscreen", false);
}

inline void to_json(nlohmann::json& j, const ViewerBranding& b) {
    j = {{"appIcon",     b.appIcon},
         {"splashImage", b.splashImage},
         {"aboutText",   b.aboutText},
         {"licenseFile", b.licenseFile}};
}
inline void from_json(const nlohmann::json& j, ViewerBranding& b) {
    b.appIcon     = j.value("appIcon", "");
    b.splashImage = j.value("splashImage", "");
    b.aboutText   = j.value("aboutText", "");
    b.licenseFile = j.value("licenseFile", "");
}

inline void to_json(nlohmann::json& j, const ViewerUi& u) {
    j = {{"showToc",       u.showToc},
         {"showSearch",    u.showSearch},
         {"showIndex",     u.showIndex},
         {"showBookmarks", u.showBookmarks},
         {"toolbar",       u.toolbar},
         {"theme",         u.theme}};
}
inline void from_json(const nlohmann::json& j, ViewerUi& u) {
    u.showToc       = j.value("showToc", true);
    u.showSearch    = j.value("showSearch", true);
    u.showIndex     = j.value("showIndex", true);
    u.showBookmarks = j.value("showBookmarks", true);
    u.toolbar       = j.value("toolbar", std::vector<std::string>{});
    u.theme         = j.value("theme", "light");
}

inline void to_json(nlohmann::json& j, const ViewerFeatures& f) {
    j = {{"fullTextSearch", f.fullTextSearch},
         {"printAllowed",   f.printAllowed},
         {"copyAllowed",    f.copyAllowed},
         {"password",       f.password}};
}
inline void from_json(const nlohmann::json& j, ViewerFeatures& f) {
    f.fullTextSearch = j.value("fullTextSearch", true);
    f.printAllowed   = j.value("printAllowed", true);
    f.copyAllowed    = j.value("copyAllowed", true);
    f.password       = j.value("password", "");
}

inline void to_json(nlohmann::json& j, const ViewerEmbed& e) {
    j = {{"compression", e.compression}, {"singleFile", e.singleFile}};
}
inline void from_json(const nlohmann::json& j, ViewerEmbed& e) {
    e.compression = j.value("compression", "normal");
    e.singleFile  = j.value("singleFile", true);
}

inline void to_json(nlohmann::json& j, const Viewer& v) {
    j = {{"window",   v.window},
         {"branding", v.branding},
         {"ui",       v.ui},
         {"features", v.features},
         {"embed",    v.embed}};
}
inline void from_json(const nlohmann::json& j, Viewer& v) {
    v.window   = j.value("window",   ViewerWindow{});
    v.branding = j.value("branding", ViewerBranding{});
    v.ui       = j.value("ui",       ViewerUi{});
    v.features = j.value("features", ViewerFeatures{});
    v.embed    = j.value("embed",    ViewerEmbed{});
}

inline void to_json(nlohmann::json& j, const PublicationEntry& p) {
    j = {{"build",   p.build},
         {"date",    p.date},
         {"version", p.version},
         {"note",    p.note}};
}
inline void from_json(const nlohmann::json& j, PublicationEntry& p) {
    p.build   = j.value("build", "");
    p.date    = j.value("date", "");
    p.version = j.value("version", "");
    p.note    = j.value("note", "");
}

inline void to_json(nlohmann::json& j, const ProjectData& p) {
    j = {
        {"format",        p.format},
        {"formatVersion", p.formatVersion},
        {"generator",     p.generator},
        {"identifier",    p.identifier},
        {"title",         p.title},
        {"subtitle",      p.subtitle},
        {"originalTitle", p.originalTitle},
        {"language",      p.language},
        {"created",       p.created},
        {"modified",      p.modified},
        {"version",       p.version},
        {"creators",      p.creators},
        {"publisher",     p.publisher},
        {"publishPlace",  p.publishPlace},
        {"date",          p.date},
        {"edition",       p.edition},
        {"series",        p.series},
        {"isbn",          p.isbn},
        {"description",   p.description},
        {"keywords",      p.keywords},
        {"license",       p.license},
        {"rights",        p.rights},
        {"defaults",      p.defaults},
        {"builds",        p.builds},
        {"variables",     p.variables},
        {"topics",        p.topics},
        {"assets",        p.assets},
        {"presentation",  p.presentation},
        {"colorMarks",    p.colorMarks},
        {"helpSystem",    p.helpSystem},
        {"viewer",        p.viewer},
        {"publicationHistory", p.publicationHistory}
    };
}
inline void from_json(const nlohmann::json& j, ProjectData& p) {
    p.format        = j.value("format", "bcp");
    p.formatVersion = j.value("formatVersion", 1);
    p.generator     = j.value("generator", Generator{});
    p.identifier    = j.value("identifier", "");
    p.title         = j.value("title", "Без названия");
    p.subtitle      = j.value("subtitle", "");
    p.originalTitle = j.value("originalTitle", "");
    p.language      = j.value("language", "ru");
    p.created       = j.value("created", "");
    p.modified      = j.value("modified", "");
    p.version       = j.value("version", DocVersion{});
    p.creators      = j.value("creators", std::vector<Creator>{});
    p.publisher     = j.value("publisher", "");
    p.publishPlace  = j.value("publishPlace", "");
    p.date          = j.value("date", "");
    p.edition       = j.value("edition", Edition{});
    p.series        = j.value("series", Series{});
    p.isbn          = j.value("isbn", "");
    p.description   = j.value("description", "");
    p.keywords      = j.value("keywords", std::vector<std::string>{});
    p.license       = j.value("license", "");
    p.rights        = j.value("rights", "");
    p.defaults      = j.value("defaults", Defaults{});
    p.builds        = j.value("builds", std::vector<BuildSpec>{});
    if (j.contains("variables") && j["variables"].is_object())
        p.variables = j["variables"].get<std::map<std::string, std::string>>();
    p.topics        = j.value("topics", std::vector<Topic>{});
    p.assets        = j.value("assets", std::vector<Asset>{});
    p.presentation  = j.value("presentation", Presentation{});
    p.colorMarks    = j.value("colorMarks", std::vector<ColorMark>{});
    p.helpSystem    = j.value("helpSystem", HelpSystem{});
    p.viewer        = j.value("viewer", Viewer{});
    p.publicationHistory = j.value("publicationHistory",
                                   std::vector<PublicationEntry>{});
}