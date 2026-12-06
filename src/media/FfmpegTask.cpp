#include "FfmpegTask.h"
#include "core/DownloadItem.h"

#include <QProcess>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QProcessEnvironment>
#include <cstdio>

#include <algorithm>

namespace {

void applyHeaders(QNetworkRequest &request, const QString &rawHeaders)
{
    if (rawHeaders.isEmpty())
        return;
    const QStringList lines = rawHeaders.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (QString line : lines) {
        const int colon = line.indexOf(QLatin1Char(':'));
        if (colon > 0)
            request.setRawHeader(line.left(colon).trimmed().toUtf8(),
                                 line.mid(colon + 1).trimmed().toUtf8());
    }
}

} // namespace

FfmpegTask::FfmpegTask(DownloadItem *item, const QStringList &inputUrls, bool dash,
                       QNetworkAccessManager *nam, bool preferLocal, QObject *parent)
    : QObject(parent)
    , m_item(item)
    , m_inputs(inputUrls)
    , m_dash(dash)
    , m_nam(nam)
    , m_preferLocal(preferLocal)
{
}

QString FfmpegTask::ffmpegBinary()
{
    QSettings s;
    const QString configured = s.value(QStringLiteral("ffmpegPath")).toString();
    if (!configured.isEmpty() && QFileInfo::exists(configured))
        return configured;

    QString found = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (!found.isEmpty())
        return found;

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + QStringLiteral("/ffmpeg.exe"),
        appDir + QStringLiteral("/ffmpeg"),
        appDir + QStringLiteral("/../bin/ffmpeg.exe"),
    };
    for (const QString &c : candidates) {
        if (QFileInfo::exists(c))
            return c;
    }
    return QString();
}

QString FfmpegTask::outputPath() const
{
    QString output = m_item->folder() + QStringLiteral("/") + m_item->fileName();
    if (QFileInfo(output).suffix().isEmpty())
        output += QStringLiteral(".mp4");
    return output;
}

void FfmpegTask::start()
{
    const QString ffmpeg = ffmpegBinary();
    if (ffmpeg.isEmpty()) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("ffmpeg not found"));
        emit failed(this, tr("ffmpeg not found"));
        return;
    }

    QDir().mkpath(QFileInfo(outputPath()).absolutePath());
    m_item->setState(DownloadItem::Downloading);
    if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
        fprintf(stderr, "FFMPEG start: nam=%p inputs=%d preferLocal=%d\n",
                (void*)m_nam, m_inputs.size(), m_preferLocal ? 1 : 0);
    if (m_preferLocal && m_inputs.size() > 1) {
        if (beginStaging())
            return;
    }
    runFfmpeg(m_inputs);
}

void FfmpegTask::runFfmpeg(const QStringList &inputs)
{
    const QString ffmpeg = ffmpegBinary();
    if (ffmpeg.isEmpty())
        return;

    const QString output = outputPath();
    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &FfmpegTask::onReadyReadStandardOutput);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &FfmpegTask::onFinished);

    QStringList args;
    args << QStringLiteral("-hide_banner")
         << QStringLiteral("-loglevel") << QStringLiteral("error")
         << QStringLiteral("-nostats")
         << QStringLiteral("-rw_timeout") << QStringLiteral("20000000")
         << QStringLiteral("-progress") << QStringLiteral("pipe:1");
    const bool remoteInputs = !inputs.isEmpty()
        && (inputs.first().startsWith(QLatin1String("http://"))
            || inputs.first().startsWith(QLatin1String("https://")));
    if (!m_item->headers().isEmpty() && remoteInputs)
        args << QStringLiteral("-headers") << m_item->headers();
    for (const QString &input : inputs)
        args << QStringLiteral("-i") << input;
    args << QStringLiteral("-c") << QStringLiteral("copy");
    const bool mp4Output = QFileInfo(output).suffix().compare(QLatin1String("mp4"), Qt::CaseInsensitive) == 0;
    if (mp4Output)
        args << QStringLiteral("-bsf:a") << QStringLiteral("aac_adtstoasc");
    args << QStringLiteral("-y") << output;
    if (m_dash)
        args << QStringLiteral("-f") << QStringLiteral("mp4");

    if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
        fprintf(stderr, "FFMPEG: %s | %s\n", qPrintable(ffmpeg),
                qPrintable(args.join(QLatin1Char(' '))));
    m_proc->start(ffmpeg, args);
}

void FfmpegTask::cancel()
{
    m_cancelled = true;
    if (m_proc && m_proc->state() != QProcess::NotRunning)
        m_proc->kill();
    cleanupStaged();
    m_item->setState(DownloadItem::Canceled);
}

void FfmpegTask::onReadyReadStandardOutput()
{
    if (!m_proc)
        return;
    const QString text = QString::fromUtf8(m_proc->readAllStandardOutput());
    static const QRegularExpression re(QStringLiteral("out_time_ms=(\\d+)"));
    const auto m = re.match(text);
    if (m.hasMatch()) {
        const qint64 ms = m.captured(1).toLongLong();
        const qint64 durationMs = m_item->durationSeconds() * 1000;
        if (durationMs > 0)
            m_item->setProgressPercent(double(ms) / double(durationMs) * 100.0);
        emit progress(this);
    }
}

bool FfmpegTask::beginStaging()
{
    if (!m_nam || m_inputs.size() <= 1)
        return false;
    const bool anyRemote = std::any_of(m_inputs.cbegin(), m_inputs.cend(),
                                       [](const QString &u) {
        return u.startsWith(QLatin1String("http://"))
               || u.startsWith(QLatin1String("https://"));
    });
    if (!anyRemote)
        return false;

    QStringList local;
    for (int i = 0; i < m_inputs.size(); ++i) {
        const QString staged = stageInput(m_inputs.at(i), i);
        if (staged.isEmpty())
            break;
        local.append(staged);
    }
    if (local.size() != m_inputs.size()) {
        cleanupStaged();
        return false;
    }
    m_stagedFiles = local;
    m_retriedLocal = true;
    if (QFileInfo::exists(outputPath()))
        QFile::remove(outputPath());
    runFfmpeg(local);
    return true;
}

QString FfmpegTask::stageInput(const QString &url, int index)
{
    const QString path = outputPath() + QStringLiteral(".in%1.part").arg(index);
    QDir().mkpath(QFileInfo(path).absolutePath());

#if defined(Q_OS_WIN)
    // Preferred on Windows: chunked .NET download via PowerShell. googlevideo
    // rejects some non-browser stacks and very large Range requests; small
    // ranges through Invoke-WebRequest's stack are accepted, so we page
    // through the stream in chunks.
    if (!qEnvironmentVariableIsSet("MVD_STAGE_QNAM") && !qEnvironmentVariableIsSet("MVD_STAGE_CURL")) {
        QString psFallback = QStandardPaths::findExecutable(QStringLiteral("pwsh"));
        if (psFallback.isEmpty())
            psFallback = QStandardPaths::findExecutable(QStringLiteral("powershell"));
        if (psFallback.isEmpty()) {
            const QStringList candidates = {
                QStringLiteral("C:/Program Files/PowerShell/7/pwsh.exe"),
                QStringLiteral("C:/Program Files/PowerShell/7-preview/pwsh.exe"),
                QStringLiteral("C:/Windows/System32/WindowsPowerShell/v1.0/powershell.exe")
            };
            for (const QString &c : candidates) {
                if (QFileInfo::exists(c)) { psFallback = c; break; }
            }
        }
        static const QRegularExpression clenRe(QStringLiteral("[?&]clen=(\\d+)"));
        const auto cm = clenRe.match(url);
        const qint64 total = cm.hasMatch() ? cm.captured(1).toLongLong() : 0;

        if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
            fprintf(stderr, "FFMPEG stage probe ps='%s' total=%lld\n",
                    qPrintable(psFallback), total);
        if (!psFallback.isEmpty() && total > 0) {
            QStringList headerList = m_item->headers().split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert(QStringLiteral("MVD_URL"), url);
            env.insert(QStringLiteral("MVD_OUT"), path);
            env.insert(QStringLiteral("MVD_TOTAL"), QString::number(total));
            env.insert(QStringLiteral("MVD_CHUNK"), QString::number(4 * 1024 * 1024));
            env.insert(QStringLiteral("MVD_HDRS"), headerList.join(QLatin1Char('\n')));

            const QString script = QStringLiteral(R"PS(
$u=$env:MVD_URL; $o=$env:MVD_OUT; $total=[long]$env:MVD_TOTAL; $chunk=[long]$env:MVD_CHUNK
$hs=@{}
($env:MVD_HDRS -split "`n") | Where-Object {$_} | ForEach-Object { $i=$_.IndexOf(':'); $hs[$_.Substring(0,$i).Trim()]=$_.Substring($i+1).Trim() }
$fs=[IO.File]::OpenWrite($o)
$s=0
while($s -lt $total){
  $e=[Math]::Min($s+$chunk-1, $total-1)
  $done=$false
  for($try=0; $try -lt 4 -and -not $done; $try++){
    try {
      $r=[Net.HttpWebRequest]::Create($u)
      foreach($k in $hs.Keys){ switch($k){ 'User-Agent'{$r.UserAgent=$hs[$k]} 'Referer'{$r.Referer=$hs[$k]} default{$r.Headers.Add($k,$hs[$k])} } }
      $r.AddRange($s,$e)
      $resp=$r.GetResponse(); $st=$resp.GetResponseStream(); $st.CopyTo($fs); $st.Dispose(); $resp.Close()
      $done=$true
    } catch { Start-Sleep -Milliseconds 500 }
  }
  if(-not $done){ throw "chunk $s failed" }
  $s=$e+1
}
$fs.Dispose()
)PS");

            QProcess proc;
            proc.setProcessEnvironment(env);
            proc.start(psFallback, {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
                                    QStringLiteral("-Command"), script});
            if (proc.waitForStarted(5000) && proc.waitForFinished(-1) && proc.exitCode() == 0
                && QFileInfo::exists(path) && QFileInfo(path).size() > 0)
                return path;
            const QByteArray err = proc.readAllStandardError();
            if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
                fprintf(stderr, "FFMPEG powershell stage failed code=%d size=%lld err=%s\n",
                        proc.exitCode(), QFileInfo(path).size(),
                        qPrintable(QString::fromUtf8(err).left(200)));
            if (QFileInfo::exists(path))
                QFile::remove(path);
        }
    }
#endif

    // Preferred elsewhere / fallback: curl pinned to IPv4.
    const QString curl = (qEnvironmentVariableIsSet("MVD_STAGE_QNAM")
                          || qEnvironmentVariableIsSet("MVD_STAGE_POWERSHELL"))
                             ? QString()
                             : QStandardPaths::findExecutable(QStringLiteral("curl"));
    if (!curl.isEmpty()) {
        QStringList args;
        args << QStringLiteral("-4") << QStringLiteral("-L") << QStringLiteral("--fail")
             << QStringLiteral("--silent") << QStringLiteral("--show-error")
             << QStringLiteral("--location-trusted");
        const QStringList lines = m_item->headers().split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            if (line.trimmed().isEmpty())
                continue;
            args << QStringLiteral("-H") << line.trimmed();
        }
        args << QStringLiteral("-H") << QStringLiteral("Range: bytes=0-")
             << QStringLiteral("-o") << path << url;

        QProcess curlProc;
        curlProc.start(curl, args);
        if (curlProc.waitForStarted(5000) && curlProc.waitForFinished(-1)) {
            const int code = curlProc.exitCode();
            const QByteArray err = curlProc.readAllStandardError();
            if (code == 0 && QFileInfo::exists(path) && QFileInfo(path).size() > 0)
                return path;
            if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
                fprintf(stderr, "FFMPEG curl stage failed code=%d err=%s\n", code,
                        qPrintable(QString::fromUtf8(err).left(200)));
        } else {
            curlProc.kill();
            if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
                fprintf(stderr, "FFMPEG curl did not run\n");
        }
        if (QFileInfo::exists(path))
            QFile::remove(path);
    }

    // Fallback: Qt network access (works where curl is unavailable).
    QNetworkRequest request{QUrl(url)};
    applyHeaders(request, m_item->headers());
    request.setRawHeader("Range", "bytes=0-");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(60000);

    QNetworkReply *reply = m_nam->get(request);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        reply->abort();
        reply->deleteLater();
        return QString();
    }

    QEventLoop loop;
    connect(reply, &QNetworkReply::readyRead, &loop, [this, reply, &file]() {
        if (file.isOpen())
            file.write(reply->readAll());
    });
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    file.close();
    const QString error = reply->error() == QNetworkReply::NoError
                          ? QString() : reply->errorString();
    reply->deleteLater();

    if (!error.isEmpty() || !QFileInfo::exists(path) || QFileInfo(path).size() == 0) {
        if (qEnvironmentVariableIsSet("MVD_DEBUG_FFMPEG"))
            fprintf(stderr, "FFMPEG stage failed url=%s err=%s size=%lld\n",
                    qPrintable(url.left(80)), qPrintable(error),
                    QFileInfo(path).size());
        QFile::remove(path);
        return QString();
    }
    return path;
}

void FfmpegTask::cleanupStaged()
{
    for (const QString &f : m_stagedFiles) {
        if (QFileInfo::exists(f))
            QFile::remove(f);
    }
    m_stagedFiles.clear();
}

void FfmpegTask::onFinished(int code, QProcess::ExitStatus status)
{
    if (m_cancelled)
        return;

    const QString stderrText = m_proc ? QString::fromUtf8(m_proc->readAllStandardError())
                                      : QString();

    // First failure: if inputs were remote, stage them locally and retry once.
    // This works around servers (e.g. googlevideo) that bind a stream token to
    // the issuing IPv4 address while ffmpeg's resolver prefers IPv6.
    if (!m_retriedLocal && beginStaging())
        return;

    cleanupStaged();

    if (status == QProcess::CrashExit) {
        fprintf(stderr, "FFMPEG crash stderr: %s\n", qPrintable(stderrText));
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(tr("ffmpeg crashed"));
        emit failed(this, tr("ffmpeg crashed"));
        return;
    }

    if (code != 0) {
        m_item->setState(DownloadItem::Error);
        m_item->setErrorMessage(stderrText.isEmpty()
                                     ? tr("ffmpeg failed (%1)").arg(code) : stderrText);
        emit failed(this, m_item->errorMessage());
        return;
    }

    // Record the produced file size for usage stats/details.
    const qint64 outSize = QFileInfo(outputPath()).size();
    if (outSize > 0) {
        m_item->setBytesTotal(outSize);
        m_item->setBytesReceived(outSize);
    }

    m_item->setState(DownloadItem::Finished);
    emit finished(this);
}
