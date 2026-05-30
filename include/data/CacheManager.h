#pragma once

#include <QString>
#include <QByteArray>

// Stores raw CSV bytes on disk keyed by dataset id.
class CacheManager
{
public:
    CacheManager();

    bool       saveToCache(const QString& datasetId, const QByteArray& data);
    QByteArray loadFromCache(const QString& datasetId);
    bool       cacheExists(const QString& datasetId) const;
    void       clearCache(const QString& datasetId);

private:
    QString getCachePath(const QString& datasetId) const;
};
