#pragma once

#include "ServiceParser.h"

class QNetworkAccessManager;

// X / Twitter videos via the public syndication endpoint, with a page-scrape
// fallback. Proxy-aware through the app network manager.
class TwitterParser : public ServiceParser
{
    Q_OBJECT
public:
    explicit TwitterParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("twitter"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    static QString extractTweetId(const QUrl &url);
    void fetchPage();
    void emitFromVariants(const QString &title, const QString &author,
                           const QString &thumb, const QVariantList &variants);

    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
    QString m_tweetId;
    bool m_pageFallback = false;
};
