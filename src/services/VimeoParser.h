#pragma once

#include "ServiceParser.h"
#include <QNetworkAccessManager>

// Resolves Vimeo videos to a direct progressive MP4 via the public player
// config endpoint: https://player.vimeo.com/video/<id>/config
class VimeoParser : public ServiceParser
{
    Q_OBJECT
public:
    VimeoParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("vimeo"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    static QString extractVideoId(const QUrl &url);

    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
};
