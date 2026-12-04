#pragma once

#include "ServiceParser.h"
#include <QNetworkAccessManager>
#include <QStringList>
#include <QJsonObject>

// SoundCloud: discovers the public web client_id, resolves the track and
// returns the HLS stream URL (needs the media pipeline to download).
class SoundCloudParser : public ServiceParser
{
    Q_OBJECT
public:
    SoundCloudParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("soundcloud"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onClientIdPageFinished();
    void onClientIdBundleFinished();
    void onResolveReplyFinished();
    void onStreamReplyFinished();

private:
    void issueResolve();

    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
    QString m_clientId;
    QStringList m_bundles;
    int m_bundleIndex = 0;
    QJsonObject m_track;
};
