#pragma once

#include <QObject>
#include <QList>
#include <QUrl>

class ServiceParser;

// Registry of service parsers. Owns the parsers and forwards their signals.
class ParserRegistry : public QObject
{
    Q_OBJECT
public:
    explicit ParserRegistry(QObject *parent = nullptr) : QObject(parent) {}

    void addParser(ServiceParser *parser);
    ServiceParser *findHandler(const QUrl &url) const;
    QList<ServiceParser*> parsers() const { return m_parsers; }

signals:
    void resolved(const QString &serviceId, const QUrl &source, const QString &title,
                  const QString &author, const QString &thumbnail, const QString &directUrl,
                  const QString &mimeType, const QString &quality, const QString &container,
                  const QString &headers = QString(), const QString &audioUrl = QString());
    void failed(const QString &serviceId, const QUrl &source, const QString &error);

private:
    QList<ServiceParser*> m_parsers;
};
