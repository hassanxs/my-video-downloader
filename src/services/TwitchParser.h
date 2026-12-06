#pragma once

#include "ServiceParser.h"

class QNetworkAccessManager;

// Twitch VODs and live streams: public GraphQL access token -> usher HLS.
class TwitchParser : public ServiceParser
{
    Q_OBJECT
public:
    explicit TwitchParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("twitch"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    void fetchToken(bool isVod, const QString &id);
    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
    bool m_isVod = true;
    QString m_videoId;
};
