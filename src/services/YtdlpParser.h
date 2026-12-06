#pragma once

#include "ServiceParser.h"
#include <QString>
#include <QProcess>

class QNetworkAccessManager;
class QProcess;
class Settings;
class YtdlpProvisioner;

// Optional fallback resolver backed by a pinned static yt-dlp build. Added to
// the registry last so our own MIT parsers keep priority; also used when a
// dedicated parser fails (if enabled in Settings).
class YtdlpParser : public ServiceParser
{
    Q_OBJECT
public:
    YtdlpParser(Settings *settings, YtdlpProvisioner *provisioner,
                QNetworkAccessManager *nam, QObject *parent = nullptr);

    QString serviceId() const override { return QStringLiteral("yt-dlp"); }
    bool canHandle(const QUrl &url) const override;
    void resolve(const QUrl &url) override;

private slots:
    void onFinished(int exitCode, QProcess::ExitStatus status);

private:
    Settings *m_settings = nullptr;
    YtdlpProvisioner *m_provisioner = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QProcess *m_proc = nullptr;
    QUrl m_source;
};
