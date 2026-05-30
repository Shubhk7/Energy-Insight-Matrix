#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class AIManager : public QObject
{
    Q_OBJECT

public:
    explicit AIManager(QObject* parent = nullptr);

    void setApiKey(const QString& key);
    void setOllamaUrl(const QString& url);
    void setOnlineMode(bool online);
    bool isOnline() const;

    // Analysis prompt → emits responseReady
    void generateInsight(const QString& prompt,
                         const QString& modelId = {});

    // Conversational chat → emits chatResponseReady
    void chat(const QString& userMessage,
              const QString& datasetContext = {},
              const QString& modelId = {});

signals:
    void responseReady(QString response);
    void chatResponseReady(QString response);
    void statusChanged(QString status);
    void errorOccurred(QString error);

private:
    QNetworkAccessManager* m_network;
    QString m_apiKey;
    QString m_ollamaUrl;
    QString m_modelId;
    bool    m_useOnline;

    void callGemini(const QString& prompt, const QString& modelId, bool isChat);
    void callOllama(const QString& prompt, const QString& modelId, bool isChat);
};
