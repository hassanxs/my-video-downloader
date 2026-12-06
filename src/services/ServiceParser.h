#pragma once

#include <QObject>
#include <QUrl>
#include <QString>

// Base class for per-service media resolvers.
class ServiceParser : public QObject
{
    Q_OBJECT
public:
    explicit ServiceParser(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~ServiceParser() = default;

    virtual QString serviceId() const = 0;
    virtual bool canHandle(const QUrl &url) const = 0;
    virtual void resolve(const QUrl &url) = 0;

signals:
    void resolved(const QString &serviceId, const QUrl &source, const QString &title,
                  const QString &author, const QString &thumbnail, const QString &directUrl,
                  const QString &mimeType, const QString &quality, const QString &container,
                  const QString &headers = QString(), const QString &audioUrl = QString());
    void failed(const QString &serviceId, const QUrl &source, const QString &error);
};
