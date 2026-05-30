#include "core/DatasetManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

bool DatasetManager::loadIndex(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        qWarning() << "DatasetManager: cannot open" << path;
        return false;
    }

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << "DatasetManager: JSON parse error:" << err.errorString();
        return false;
    }

    QJsonObject root = doc.object();

    QJsonObject baseUrls = root["base_urls"].toObject();
    m_primaryUrl  = baseUrls["primary"].toString();
    m_fallbackUrl = baseUrls["fallback"].toString();

    m_datasets.clear();

    for (const QJsonValue& val : root["datasets"].toArray())
    {
        QJsonObject obj = val.toObject();

        Dataset d;
        d.id       = obj["id"].toString();
        d.name     = obj["name"].toString();
        d.category = obj["category"].toString();
        d.group    = obj["group"].toString();
        d.path     = obj["path"].toString();
        d.source   = obj["source"].toString();

        d.format    = obj["format"].toString("long");
        d.metricKey = obj["metric_key"].toString();

        if (d.format == "wide_merged") {
            QJsonObject pathsObj = obj["paths"].toObject();
            for (const QString& k : pathsObj.keys())
                d.paths[k] = pathsObj[k].toString();
            for (const QJsonValue& mk : obj["metric_keys"].toArray())
                d.metricKeys.append(mk.toString());
        }

        if (d.format == "wide_fuel_year") {
            QJsonObject fkm = obj["fuel_key_map"].toObject();
            for (const QString& k : fkm.keys())
                d.fuelKeyMap[k] = fkm[k].toString();
        }

        QJsonObject meta = obj["meta"].toObject();
        d.description = meta["description"].toString();
        d.units       = meta["units"].toString();

        QJsonObject timeRange = meta["time_range"].toObject();
        d.timeStart = timeRange["start"].toInt();
        d.timeEnd   = timeRange["end"].toInt();

        QJsonObject cols = meta["columns"].toObject();
        for (const QString& key : cols.keys())
            d.columns[key] = cols[key].toString();

        QJsonObject vis = obj["visualization"].toObject();
        d.defaultChart = vis["default_chart"].toString("line");
        d.xAxis        = vis["x_axis"].toString("year");
        d.yAxis        = vis["y_axis"].toString();
        d.stacked      = vis["stacked"].toBool(false);

        if (!d.id.isEmpty())
            m_datasets.append(d);
    }

    qDebug() << "DatasetManager: loaded" << m_datasets.size() << "datasets from" << path;
    return !m_datasets.isEmpty();
}

Dataset DatasetManager::getById(const QString& id) const
{
    for (const Dataset& d : m_datasets)
        if (d.id == id)
            return d;

    return {};
}

QList<Dataset> DatasetManager::allDatasets() const
{
    return m_datasets;
}

QList<Dataset> DatasetManager::byCategory(const QString& category) const
{
    QList<Dataset> result;
    for (const Dataset& d : m_datasets)
        if (d.category == category)
            result.append(d);
    return result;
}

QString DatasetManager::getBaseUrl() const
{
    return m_primaryUrl;
}

QString DatasetManager::primaryUrl() const
{
    return m_primaryUrl;
}

QString DatasetManager::fallbackUrl() const
{
    return m_fallbackUrl;
}

QString DatasetManager::buildUrl(const Dataset& d) const
{
    return m_primaryUrl + d.path;
}
