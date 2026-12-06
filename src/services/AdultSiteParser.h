#pragma once

#include "ServiceParser.h"
#include <QStringList>

class QNetworkAccessManager;

// Clean-room parser for adult platforms that expose their MP4 URL inside the
// public video page (html5player.* / JSON vars). Requests go through the app's
// network manager, so the user-configured HTTP/SOCKS proxy applies.
class AdultSiteParser : public ServiceParser
{
    Q_OBJECT
public:
    struct Config {
        QString serviceId;
        QStringList hosts;
    };

    explicit AdultSiteParser(const Config &config, QNetworkAccessManager *nam,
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
