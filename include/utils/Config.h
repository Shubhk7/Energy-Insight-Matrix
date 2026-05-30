#pragma once

#include <QString>

// Loads application settings from config.json.
struct AppConfig
{
    // app
    QString appName;
    QString defaultDataset;

    // api
    bool    usePrimary   = true;
    int     timeoutMs    = 10000;

    // ai
    bool    aiEnabled    = true;
    bool    aiUseOnline  = true;
    QString geminiApiKey;
    QString fallbackModel;
    QString ollamaUrl;

    // ui
    bool    darkMode     = true;
    bool    fullscreen   = true;

    // cache
    bool    cacheEnabled = true;
    QString cacheDir;
};

class Config
{
public:
    Config() = default;

    bool load(const QString& path);

    const AppConfig& data() const { return m_data; }

    // Convenience accessors
    QString geminiApiKey()  const { return m_data.geminiApiKey; }
    QString ollamaUrl()     const { return m_data.ollamaUrl; }
    bool    isDarkMode()    const { return m_data.darkMode; }
    bool    isFullscreen()  const { return m_data.fullscreen; }
    bool    aiEnabled()     const { return m_data.aiEnabled; }
    QString defaultDataset() const { return m_data.defaultDataset; }

private:
    AppConfig m_data;
};
