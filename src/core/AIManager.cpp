#include "core/AIManager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>

AIManager::AIManager(QObject* parent)
    : QObject(parent)
    , m_useOnline(true)
    , m_ollamaUrl("http://localhost:11434")
    , m_modelId("gemini-1.5-flash-latest")
{
    m_network = new QNetworkAccessManager(this);
}

void AIManager::setApiKey(const QString& key)    { m_apiKey = key; }
void AIManager::setOllamaUrl(const QString& url) { m_ollamaUrl = url; }

void AIManager::setOnlineMode(bool online)
{
    m_useOnline = online;
    emit statusChanged(online ? "Online (Gemini)" : "Local (Ollama)");
}

bool AIManager::isOnline() const { return m_useOnline; }

// ─────────────────────────────────────────────────────────────────────────────
// Resolve Gemini endpoint from model ID
//   "gemini-1.5-flash"        → gemini-1.5-flash-latest
//   "gemini-1.5-pro"          → gemini-1.5-pro-latest
//   "gemini-2.0-flash"        → gemini-2.0-flash
//   anything else             → gemini-1.5-flash-latest
// ─────────────────────────────────────────────────────────────────────────────
static QString resolveGeminiModel(const QString& modelId)
{
    if (modelId == "gemini-2.0-flash")  return "gemini-2.0-flash";
    if (modelId == "gemini-1.5-pro")    return "gemini-1.5-pro-latest";
    return "gemini-1.5-flash-latest";   // default / "gemini-1.5-flash"
}

static QString resolveOllamaModel(const QString& modelId)
{
    // Strip "ollama:" prefix, add ":latest" if no tag given
    QString m = modelId.startsWith("ollama:") ? modelId.mid(7) : modelId;
    if (!m.contains(':')) m += ":latest";
    return m;
}

// ─────────────────────────────────────────────────────────────────────────────
// generateInsight — used by DetailView Analyse button
// ─────────────────────────────────────────────────────────────────────────────
void AIManager::generateInsight(const QString& prompt, const QString& modelId)
{
    m_modelId = modelId.isEmpty() ? m_modelId : modelId;
    if (m_useOnline && !m_apiKey.isEmpty())
        callGemini(prompt, m_modelId, false);
    else
        callOllama(prompt, m_modelId, false);
}

// ─────────────────────────────────────────────────────────────────────────────
// chat — used by ChatPanel
// ─────────────────────────────────────────────────────────────────────────────
void AIManager::chat(const QString& userMessage,
                     const QString& datasetContext,
                     const QString& modelId)
{
    QString resolvedModel = modelId.isEmpty() ? m_modelId : modelId;
    bool isOllama = resolvedModel.startsWith("ollama:");

    QString prompt;
    if (!datasetContext.isEmpty()) {
        prompt =
            "You are an expert energy analyst embedded in the Energy Insight Matrix dashboard.\n"
            "The user has the following dataset loaded:\n\n"
            + datasetContext +
            "\n\nUser question: " + userMessage +
            "\n\nProvide a concise, data-specific answer (2-4 sentences unless a list is needed). "
            "Use specific numbers from the data where possible.";
    } else {
        prompt =
            "You are an energy data AI assistant in the Energy Insight Matrix dashboard.\n"
            "No dataset is currently loaded.\n\n"
            "User: " + userMessage +
            "\n\nAnswer helpfully and concisely.";
    }

    if (!isOllama && m_useOnline && !m_apiKey.isEmpty())
        callGemini(prompt, resolvedModel, true);
    else
        callOllama(prompt, resolvedModel, true);
}

// ─────────────────────────────────────────────────────────────────────────────
// callGemini
// ─────────────────────────────────────────────────────────────────────────────
void AIManager::callGemini(const QString& prompt,
                            const QString& modelId,
                            bool isChat)
{
    QString model = resolveGeminiModel(modelId);
    QString endpoint =
        "https://generativelanguage.googleapis.com/v1beta/models/"
        + model + ":generateContent?key=" + m_apiKey;

    QNetworkRequest request{ QUrl(endpoint) };
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject part;   part["text"] = prompt;
    QJsonObject content; content["parts"] = QJsonArray{ part };
    QJsonObject body;    body["contents"] = QJsonArray{ content };

    // Safety / generation config
    QJsonObject genConfig;
    genConfig["temperature"] = 0.7;
    genConfig["maxOutputTokens"] = 1024;
    body["generationConfig"] = genConfig;

    QNetworkReply* reply = m_network->post(request, QJsonDocument(body).toJson());

    connect(reply, &QNetworkReply::finished, [=]()
    {
        if (reply->error() != QNetworkReply::NoError)
        {
            qWarning() << "AIManager: Gemini HTTP error:" << reply->errorString();
            // Fallback to Ollama on any network error
            emit statusChanged("Gemini failed, trying local…");
            callOllama(prompt, "ollama:llama3", isChat);
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        QJsonObject obj = doc.object();

        if (obj.contains("error")) {
            QString errMsg = obj["error"].toObject()["message"].toString();
            qWarning() << "AIManager: Gemini API error:" << errMsg;
            emit statusChanged("Gemini error, trying local…");
            callOllama(prompt, "ollama:llama3", isChat);
            reply->deleteLater();
            return;
        }

        QString response =
            obj["candidates"].toArray().at(0)
            .toObject()["content"]
            .toObject()["parts"].toArray().at(0)
            .toObject()["text"].toString().trimmed();

        if (response.isEmpty()) {
            emit errorOccurred("Gemini returned an empty response.");
        } else {
            emit statusChanged("Gemini (" + model + ")");
            if (isChat) emit chatResponseReady(response);
            else        emit responseReady(response);
        }
        reply->deleteLater();
    });
}

// ─────────────────────────────────────────────────────────────────────────────
// callOllama
// ─────────────────────────────────────────────────────────────────────────────
void AIManager::callOllama(const QString& prompt,
                            const QString& modelId,
                            bool isChat)
{
    QString model = resolveOllamaModel(modelId);

    QNetworkRequest request{ QUrl(m_ollamaUrl + "/api/generate") };
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject body;
    body["model"]  = model;
    body["prompt"] = prompt;
    body["stream"] = false;

    QJsonObject options;
    options["num_predict"] = 512;
    body["options"] = options;

    QNetworkReply* reply = m_network->post(request, QJsonDocument(body).toJson());

    connect(reply, &QNetworkReply::finished, [=]()
    {
        if (reply->error() != QNetworkReply::NoError)
        {
            qWarning() << "AIManager: Ollama error:" << reply->errorString();
            emit statusChanged("Unavailable");
            emit errorOccurred("AI unavailable: " + reply->errorString()
                + "\n\nCheck that Ollama is running and the model '"
                + model + "' is installed (run: ollama pull " + model + ")");
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        QString response = QJsonDocument::fromJson(data).object()["response"]
                           .toString().trimmed();

        if (response.isEmpty()) {
            emit errorOccurred("Ollama returned an empty response for model: " + model);
        } else {
            emit statusChanged("Local (" + model + ")");
            if (isChat) emit chatResponseReady(response);
            else        emit responseReady(response);
        }
        reply->deleteLater();
    });
}
