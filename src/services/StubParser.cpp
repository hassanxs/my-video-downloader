#include "StubParser.h"

bool StubParser::canHandle(const QUrl &url) const
{
    const QString host = url.host();
    for (const QString &h : m_config.hosts) {
        if (host == h || host.endsWith(QLatin1Char('.') + h))
            return true;
    }
    return false;
}

void StubParser::resolve(const QUrl &url)
{
    emit failed(serviceId(), url,
                tr("%1: parser not implemented yet").arg(serviceId()));
}
