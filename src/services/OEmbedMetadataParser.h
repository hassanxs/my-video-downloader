#pragma once

#include "ServiceParser.h"
#include <QNetworkAccessManager>
#include <QStringList>

// Generic oEmbed-based metadata resolver. Downloads directly when the oEmbed
// response is a photo (e.g. Flickr); otherwise reports that stream extraction is
// not implemented for that service.
class OEmbedMetadataParser : public ServiceParser
{
    Q_OBJECT
public:
    struct Config {
        QString serviceId;
        QStringList hosts;
        QString endpoint; // may contain {url}
    };

    OEmbedMetadataParser(const Config &config, QNetworkAccessManager *nam, QObject *parent = nullptr);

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
