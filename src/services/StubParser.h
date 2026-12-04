#pragma once

#include "ServiceParser.h"
#include <QStringList>

// Placeholder for services whose stream extraction is not implemented yet.
// Recognises the service host so the UI can report a clear "not implemented"
// message instead of attempting a raw download.
class StubParser : public ServiceParser
{
    Q_OBJECT
public:
    struct Config {
        QString serviceId;
        QStringList hosts;
    };

    StubParser(const Config &config, QObject *parent = nullptr)
        : ServiceParser(parent), m_config(config) {}

    QString serviceId() const override { return m_config.serviceId; }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private:
    Config m_config;
};
