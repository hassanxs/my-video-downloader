#pragma once

#include "ServiceParser.h"

class QNetworkAccessManager;

// RaiPlay: reads the embedded player JSON for content_url / mediapolis and
// follows the relinker redirect to the actual stream.
class RaiParser : public ServiceParser
{
    Q_OBJECT
public:
    explicit RaiParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("rai"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
    QString m_title;
};
