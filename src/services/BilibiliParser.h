#pragma once

#include "ServiceParser.h"
#include <QNetworkAccessManager>

// Bilibili: view API -> cid, then playurl API -> direct durl (or DASH).
class BilibiliParser : public ServiceParser
{
    Q_OBJECT
public:
    BilibiliParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("bilibili"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onViewFinished();
    void onPlayUrlFinished();

private:
    static QString extractBvId(const QUrl &url);

    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
    QString m_bvid;
    qint64 m_cid = 0;
};
