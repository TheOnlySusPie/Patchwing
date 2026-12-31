// SPDX-License-Identifier: GPL-3.0-or-later
#include "NewsService.h"

#include "ConfigManager.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>
#include <QXmlStreamReader>

NewsService::NewsService(ConfigManager *config, QObject *parent)
    : QAbstractListModel(parent)
    , m_config(config)
{
}

int NewsService::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant NewsService::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const NewsItem &item = m_items.at(index.row());
    switch (role) {
    case TitleRole:    return item.title;
    case LinkRole:     return item.link;
    case DateTextRole: return item.pubDateText;
    case SummaryRole:  return item.summary;
    case BodyRole:     return item.body;
    case UnreadRole:   return item.unread;
    default:           return {};
    }
}

QHash<int, QByteArray> NewsService::roleNames() const
{
    return {
        {TitleRole, "title"},
        {LinkRole, "link"},
        {DateTextRole, "dateText"},
        {SummaryRole, "summary"},
        {BodyRole, "body"},
        {UnreadRole, "unread"},
    };
}

QString NewsService::stripHtml(const QString &html)
{
    QString out = html;
    out.replace(QRegularExpression(QStringLiteral("<br\\s*/?>"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("\n"));
    out.replace(QRegularExpression(QStringLiteral("</p>"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("\n\n"));
    out.replace(QRegularExpression(QStringLiteral("<[^>]+>")), QString());
    out.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    out.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    out.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    out.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    out.replace(QStringLiteral("&#39;"), QStringLiteral("'"));
    out.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
    out.replace(QRegularExpression(QStringLiteral("\n{3,}")), QStringLiteral("\n\n"));
    return out.trimmed();
}

void NewsService::refresh()
{
    if (m_loading) {
        return;
    }
    m_loading = true;
    m_hasError = false;
    m_errorMessage.clear();
    emit stateChanged();

    QNetworkRequest req(QUrl(QStringLiteral("https://archlinux.org/feeds/news/")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Patchwing/0.1.0"));
    if (m_config && m_config->newsTimeout() > 0) {
        req.setTransferTimeout(m_config->newsTimeout() * 1000);
    }

    QNetworkReply *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        m_loading = false;
        if (reply->error() != QNetworkReply::NoError) {
            m_hasError = true;
            m_errorMessage = QStringLiteral("Couldn't fetch Arch Linux news: %1").arg(reply->errorString());
        } else {
            parseRss(reply->readAll());
        }
        reply->deleteLater();
        emit stateChanged();
    });
}

void NewsService::parseRss(const QByteArray &data)
{
    QXmlStreamReader xml(data);
    QVector<NewsItem> parsed;
    const int limit = m_config ? qMax(1, m_config->newsNum()) : 5;
    const QDate lastRun = m_config ? m_config->lastUpdateRunDate() : QDate();

    while (!xml.atEnd() && !xml.hasError()) {
        if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QStringLiteral("item")) {
            NewsItem item;
            while (!(xml.readNext() == QXmlStreamReader::EndElement && xml.name() == QStringLiteral("item"))) {
                if (xml.tokenType() != QXmlStreamReader::StartElement) {
                    continue;
                }
                const auto name = xml.name();
                if (name == QStringLiteral("title")) {
                    item.title = xml.readElementText().trimmed();
                } else if (name == QStringLiteral("link")) {
                    item.link = xml.readElementText().trimmed();
                } else if (name == QStringLiteral("pubDate")) {
                    const QString raw = xml.readElementText().trimmed();
                    const QDateTime dt = QDateTime::fromString(raw, Qt::RFC2822Date);
                    if (dt.isValid()) {
                        item.pubDate = dt.date();
                        item.pubDateText = dt.date().toString(QStringLiteral("MMM d, yyyy"));
                    } else {
                        item.pubDateText = raw;
                    }
                } else if (name == QStringLiteral("description")) {
                    const QString clean = stripHtml(xml.readElementText());
                    item.body = clean;
                    const QString singleLine = clean.simplified();
                    item.summary = (singleLine.size() > 180)
                        ? singleLine.left(177).trimmed() + QStringLiteral("…")
                        : singleLine;
                }
            }

            if (lastRun.isValid() && item.pubDate.isValid()) {
                item.unread = item.pubDate >= lastRun;
            } else {
                item.unread = item.pubDate.isValid() && item.pubDate.daysTo(QDate::currentDate()) <= 30;
            }

            parsed.append(item);
            if (parsed.size() >= limit) {
                break;
            }
        }
    }

    if (xml.hasError()) {
        m_hasError = true;
        m_errorMessage = QStringLiteral("Couldn't parse news feed.");
        return;
    }

    beginResetModel();
    m_items = std::move(parsed);
    endResetModel();
    recomputeUnread();
}

void NewsService::recomputeUnread()
{
    int count = 0;
    for (const auto &item : m_items) {
        if (item.unread) ++count;
    }
    m_unreadCount = count;
}

void NewsService::markAllRead()
{
    if (m_items.isEmpty()) {
        return;
    }
    for (auto &item : m_items) {
        item.unread = false;
    }
    m_unreadCount = 0;
    emit dataChanged(index(0), index(m_items.size() - 1), {UnreadRole});
    emit stateChanged();
}

void NewsService::markRead(int row)
{
    if (row < 0 || row >= m_items.size() || !m_items[row].unread) {
        return;
    }
    m_items[row].unread = false;
    recomputeUnread();
    emit dataChanged(index(row), index(row), {UnreadRole});
    emit stateChanged();
}
