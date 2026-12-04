#pragma once

#include "ServiceParser.h"
#include <QNetworkAccessManager>

// TikTok: oEmbed metadata + best-effort video URL.
class TikTokParser : public ServiceParser
{
    Q_OBJECT
public:
    TikTokParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("tiktok"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onOEmbedFinished();
    void onPlayFinished();

private:
    static QString extractVideoId(const QUrl &url);

    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
    QString m_videoId;
    QString m_title;
    QString m_author;
    QString m_thumbnail;
};
