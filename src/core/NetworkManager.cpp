#include "core/NetworkManager.h"
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>

NetworkManager::NetworkManager(QObject* parent)
    : QObject(parent)
{
    m_manager = new QNetworkAccessManager(this);
}

void NetworkManager::get(const QString& url, const QString& fallbackUrl)
{
    doGet(url, fallbackUrl);
}

void NetworkManager::doGet(const QString& url, const QString& fallbackUrl)
{
    qDebug() << "NetworkManager: GET" << url;

    QNetworkRequest request{ QUrl(url) };
    request.setRawHeader("User-Agent", "GlobalEnergyDashboard/1.0");

    QNetworkReply* reply = m_manager->get(request);

    connect(reply, &QNetworkReply::downloadProgress,
            this,  &NetworkManager::downloadProgress);

    connect(reply, &QNetworkReply::finished, [=]()
    {
        if (reply->error() == QNetworkReply::NoError)
        {
            QByteArray data = reply->readAll();
            qDebug() << "NetworkManager: received" << data.size() << "bytes from" << url;
            emit requestFinished(data, url);
        }
        else
        {
            qWarning() << "NetworkManager: error from" << url << "→" << reply->errorString();

            if (!fallbackUrl.isEmpty() && fallbackUrl != url)
            {
                qDebug() << "NetworkManager: retrying with fallback" << fallbackUrl;
                doGet(fallbackUrl, {});
            }
            else
            {
                emit requestFailed(reply->errorString());
            }
        }
        reply->deleteLater();
    });
}
