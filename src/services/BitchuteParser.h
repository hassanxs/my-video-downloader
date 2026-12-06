#pragma once

#include "ServiceParser.h"

class QNetworkAccessManager;

// BitChute: reads the public embed page and extracts the MP4 stream URL.
class BitchuteParser : public ServiceParser
{
    Q_OBJECT
public:
    explicit BitchuteParser(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("bitchute"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished();

private:
    QNetworkAccessManager *m_nam = nullptr;
    QUrl m_source;
};
