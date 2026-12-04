#include "ParserRegistry.h"
#include "ServiceParser.h"

void ParserRegistry::addParser(ServiceParser *parser)
{
    if (!parser) return;
    m_parsers.append(parser);
    connect(parser, &ServiceParser::resolved, this, &ParserRegistry::resolved);
    connect(parser, &ServiceParser::failed, this, &ParserRegistry::failed);
}

ServiceParser *ParserRegistry::findHandler(const QUrl &url) const
{
    for (ServiceParser *p : m_parsers) {
        if (p->canHandle(url))
            return p;
    }
    return nullptr;
}
