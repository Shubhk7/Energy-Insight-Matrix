#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

// Async HTTP GET wrapper.
// Emits requestFinished(data) on success, requestFailed(error) on failure.
// Supports automatic retry with fallback URL.
class NetworkManager : public QObject
{
    Q_OBJECT

public:
    explicit NetworkManager(QObject* parent = nullptr);

    // Start a GET request. Falls back to fallbackUrl on error if provided.
    void get(const QString& url, const QString& fallbackUrl = {});

signals:
    void requestFinished(QByteArray data, QString url);
    void requestFailed(QString error);
    void downloadProgress(qint64 received, qint64 total);

private:
    QNetworkAccessManager* m_manager;

    void doGet(const QString& url, const QString& fallbackUrl);
};
