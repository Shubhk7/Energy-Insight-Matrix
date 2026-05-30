#include "utils/Config.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QDebug>

bool Config::load(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        qWarning() << "Config: cannot open" << path;
        return false;
    }

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << "Config: JSON parse error:" << err.errorString();
        return false;
    }

    QJsonObject root = doc.object();

    // ── app ──────────────────────────────────────────────────────────────────
    QJsonObject appObj = root["app"].toObject();
    m_data.appName        = appObj["name"].toString("Global Energy Dashboard");
    m_data.defaultDataset = appObj["default_dataset"].toString("energy_by_source");

    // ── api ──────────────────────────────────────────────────────────────────
    QJsonObject apiObj = root["api"].toObject();
    m_data.usePrimary = apiObj["use_primary"].toBool(true);
    m_data.timeoutMs  = apiObj["timeout_ms"].toInt(10000);

    // ── ai ───────────────────────────────────────────────────────────────────
    QJsonObject aiObj = root["ai"].toObject();
    m_data.aiEnabled    = aiObj["enabled"].toBool(true);
    m_data.aiUseOnline  = aiObj["use_online"].toBool(true);
    m_data.geminiApiKey = aiObj["gemini_api_key"].toString();
    m_data.fallbackModel = aiObj["fallback_model"].toString("llama3");
    m_data.ollamaUrl    = aiObj["ollama_url"].toString("http://localhost:11434");

    // ── ui ───────────────────────────────────────────────────────────────────
    QJsonObject uiObj = root["ui"].toObject();
    m_data.darkMode  = uiObj["dark_mode"].toBool(true);
    m_data.fullscreen = uiObj["fullscreen"].toBool(true);

    // ── cache ────────────────────────────────────────────────────────────────
    QJsonObject cacheObj = root["cache"].toObject();
    m_data.cacheEnabled = cacheObj["enabled"].toBool(true);
    m_data.cacheDir     = cacheObj["directory"].toString("cache/");

    qDebug() << "Config loaded: AI key present =" << !m_data.geminiApiKey.isEmpty();
    return true;
}
