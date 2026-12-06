#pragma once

#include "ServiceParser.h"

class QNetworkAccessManager;

// Rumble: reads the public embed page and extracts the MP4 stream URL.
class RumbleParser : public ServiceParser
{
    Q_OBJECT
public:
    explicit RumbleParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("rumble"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
};
