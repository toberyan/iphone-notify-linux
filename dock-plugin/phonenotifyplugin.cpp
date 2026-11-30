// SPDX-License-Identifier: GPL-3.0-or-later
#include "phonenotifyplugin.h"

#include "phonenotifywidget.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QLabel>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>

static const char *kItemKey = "phone-notify-item";
static const char *kMenuOpen = "open-panel";
static const char *kMenuCollect = "restart-collect";

PhoneNotifyPlugin::PhoneNotifyPlugin(QObject *parent)
    : QObject(parent)
{
}

const QString PhoneNotifyPlugin::pluginName() const
{
    return QStringLiteral("phone-notify");
}

const QString PhoneNotifyPlugin::pluginDisplayName() const
{
    return QStringLiteral("iPhone 通知");
}

QString PhoneNotifyPlugin::stateFile()
{
    return QDir::homePath() + QStringLiteral("/.local/state/phone-notify/status.json");
}

QString PhoneNotifyPlugin::toggleScript()
{
    return QDir::homePath() + QStringLiteral("/.local/bin/phone-notify-toggle.sh");
}

void PhoneNotifyPlugin::init(PluginProxyInterface *proxyInter)
{
    if (m_widget)
        return;
    m_proxyInter = proxyInter;

    m_widget = new PhoneNotifyWidget;
    m_tips = new QLabel;
    m_tips->setObjectName(QStringLiteral("phone-notify"));
    m_tips->setAlignment(Qt::AlignCenter);
    m_tips->setWordWrap(true);

    m_timer = new QTimer(this);
    m_timer->setInterval(2000);
    connect(m_timer, &QTimer::timeout, this, &PhoneNotifyPlugin::syncFromSystem);
    m_timer->start();

    syncFromSystem();
    proxyInter->itemAdded(this, QString::fromLatin1(kItemKey));
}

void PhoneNotifyPlugin::syncFromSystem()
{
    QFile f(stateFile());
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        m_connected = o.value(QStringLiteral("connected")).toBool(false);
        m_unread = o.value(QStringLiteral("unread")).toInt(0);
        const QJsonValue batt = o.value(QStringLiteral("battery"));
        m_battery = batt.isDouble() ? batt.toInt(-1) : -1;
    } else {
        m_connected = false;
        m_unread = 0;
        m_battery = -1;
    }
    refreshUi();
}

void PhoneNotifyPlugin::refreshUi()
{
    if (!m_widget)
        return;
    m_widget->setState(m_connected, m_unread);
    if (m_tips) {
        const QString batt = (m_battery >= 0)
            ? QStringLiteral(" · 电量 %1%").arg(m_battery)
            : QString();
        if (!m_connected) {
            m_tips->setText(QStringLiteral("iPhone 未连接\n蓝牙连接后可用"));
        } else if (m_unread > 0) {
            m_tips->setText(QStringLiteral("iPhone 已连接%1\n%2 条新通知（点击查看）")
                                .arg(batt).arg(m_unread));
        } else {
            m_tips->setText(QStringLiteral("iPhone 已连接%1（点击查看通知）").arg(batt));
        }
    }
}

QWidget *PhoneNotifyPlugin::itemWidget(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    return m_widget;
}

QWidget *PhoneNotifyPlugin::itemTipsWidget(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    return m_tips;
}

const QString PhoneNotifyPlugin::itemCommand(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    // 脚本自身会再读一次 status.json：未连接时直接退出，点击无动作
    return toggleScript();
}

const QString PhoneNotifyPlugin::itemContextMenu(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    QVariantList items;
    auto add = [&items](const char *id, const QString &text) {
        QMap<QString, QVariant> item;
        item[QStringLiteral("itemId")] = QString::fromLatin1(id);
        item[QStringLiteral("itemText")] = text;
        item[QStringLiteral("isActive")] = false;
        items.push_back(item);
    };
    add(kMenuOpen, m_connected ? QStringLiteral("打开通知面板")
                               : QStringLiteral("打开通知面板（未连接）"));
    add(kMenuCollect, QStringLiteral("重启通知收集器"));

    QVariantMap menu;
    menu[QStringLiteral("items")] = items;
    menu[QStringLiteral("checkableMenu")] = false;
    menu[QStringLiteral("singleCheck")] = false;
    return QString::fromUtf8(QJsonDocument::fromVariant(menu).toJson());
}

void PhoneNotifyPlugin::invokedMenuItem(const QString &itemKey, const QString &menuId, const bool checked)
{
    Q_UNUSED(itemKey);
    Q_UNUSED(checked);
    if (menuId == QLatin1String(kMenuOpen)) {
        QProcess::startDetached(toggleScript(), QStringList());
    } else if (menuId == QLatin1String(kMenuCollect)) {
        QProcess::startDetached(QStringLiteral("systemctl"),
                                {QStringLiteral("--user"), QStringLiteral("restart"),
                                 QStringLiteral("phone-notify-collect.service")});
    }
}

int PhoneNotifyPlugin::itemSortKey(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    return m_sortKey;
}

void PhoneNotifyPlugin::setSortKey(const QString &itemKey, const int order)
{
    Q_UNUSED(itemKey);
    m_sortKey = order;
}

void PhoneNotifyPlugin::refreshIcon(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    syncFromSystem();
}
