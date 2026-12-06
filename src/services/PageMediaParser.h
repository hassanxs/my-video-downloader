#pragma once

#include "ServiceParser.h"
#include <QStringList>

class QNetworkAccessManager;

// Generic public-page media resolver for sites that embed their stream URL in
// the page (og:video, JSON fields). Requests go through the app proxy settings.
class PageMediaParser : public ServiceParser
{
    Q_OBJECT
public:
    struct Config {
        QString serviceId;
        QStringList hosts;
        QString pathFilter; // optional; e.g. "/watch/"
    };

    explicit PageMediaParser(const Config &config, QNetworkAccessManager *nam,
                             QObject *parent = nullptr);

    QString serviceId() const override { return m_config.serviceId; }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    Config m_config;
    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
};
