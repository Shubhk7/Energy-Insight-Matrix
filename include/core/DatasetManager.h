#pragma once

#include "data/DataModels.h"
#include <QString>
#include <QList>

// Loads and provides access to dataset metadata from index.json.
// No network I/O — pure registry / metadata management.
class DatasetManager
{
public:
    DatasetManager() = default;

    // Reads index.json, populates internal list.
    bool loadIndex(const QString& path);

    // Lookup by id.
    Dataset getById(const QString& id) const;

    // All known datasets.
    QList<Dataset> allDatasets() const;

    // Datasets filtered by category ("primary" | "secondary").
    QList<Dataset> byCategory(const QString& category) const;

    // Base URL for building full download URLs.
    QString getBaseUrl() const;

    // Primary + fallback base URLs.
    QString primaryUrl()  const;
    QString fallbackUrl() const;

    // Convenience: full download URL for a dataset.
    QString buildUrl(const Dataset& d) const;

private:
    QList<Dataset> m_datasets;
    QString        m_primaryUrl;
    QString        m_fallbackUrl;
};
