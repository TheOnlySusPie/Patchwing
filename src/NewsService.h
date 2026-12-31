// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QAbstractListModel>
#include <QDate>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QVector>

class ConfigManager;

struct NewsItem {
    QString title;
    QString link;
    QString pubDateText;
    QDate pubDate;
    QString summary;
    QString body;
    bool unread = false;
};

class NewsService : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool hasError READ hasError NOTIFY stateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)
    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY stateChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY stateChanged)

public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        LinkRole,
        DateTextRole,
        SummaryRole,
        BodyRole,
        UnreadRole,
    };

    explicit NewsService(ConfigManager *config, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool loading() const { return m_loading; }
    bool hasError() const { return m_hasError; }
    QString errorMessage() const { return m_errorMessage; }
    int unreadCount() const { return m_unreadCount; }
    int totalCount() const { return m_items.size(); }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void markAllRead();
    Q_INVOKABLE void markRead(int index);

signals:
    void stateChanged();

private:
    void parseRss(const QByteArray &data);
    void recomputeUnread();
    static QString stripHtml(const QString &html);

    ConfigManager *m_config = nullptr;
    QNetworkAccessManager m_nam;
    QVector<NewsItem> m_items;
    bool m_loading = false;
    bool m_hasError = false;
    QString m_errorMessage;
    int m_unreadCount = 0;
};
