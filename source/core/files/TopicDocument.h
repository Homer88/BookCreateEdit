// topic_document.h
class TopicDocument {
public:
    // Загрузка/сохранение через IStorage (XHTML на диске — единственный источник)
    bool Load(IStorage& storage, const wxString& relPath, wxString* err);
    bool Save(IStorage& storage, wxString* err);

    // --- Источник правды: XHTML ---
    const wxString& GetXhtml() const { return m_xhtml; }
    void SetXhtml(const wxString& x) { m_xhtml = x; MarkDirty(); }

    // --- Валидация и утилиты ---
    bool ValidateXhtml(wxString* err) const;         // well-formed? xmlns?
    wxArrayString ExtractAnchors() const;            // id="..." для ссылок
    wxArrayString ExtractImageRefs() const;          // <img src="..."> → для проверки assets
    bool HasUnsavedChanges() const { return m_dirty; }
    void MarkDirty()  { m_dirty = true; }
    void MarkClean()  { m_dirty = false; }

    // Метаданные (связаны с записью в project.topics[])
    wxString id, title, anchor;

private:
    wxString m_xhtml;      // канон
    wxString m_relPath;
    bool     m_dirty = false;
};