#include "data/CacheManager.h"
#include <QDir>
#include <QFile>
#include <QSaveFile>

CacheManager::CacheManager()
{
    QDir dir("cache");
    if (!dir.exists())
        dir.mkpath(".");
}

QString CacheManager::getCachePath(const QString& datasetId) const
{
    return "cache/" + datasetId + ".bin";
}

bool CacheManager::saveToCache(const QString& datasetId, const QByteArray& data)
{
    QSaveFile file(getCachePath(datasetId));
    if (!file.open(QIODevice::WriteOnly))
        return false;

    file.write(data);
    return file.commit();
}

QByteArray CacheManager::loadFromCache(const QString& datasetId)
{
    QFile file(getCachePath(datasetId));
    if (!file.open(QIODevice::ReadOnly))
        return {};

    return file.readAll();
}

bool CacheManager::cacheExists(const QString& datasetId) const
{
    return QFile::exists(getCachePath(datasetId));
}

void CacheManager::clearCache(const QString& datasetId)
{
    QFile::remove(getCachePath(datasetId));
}
