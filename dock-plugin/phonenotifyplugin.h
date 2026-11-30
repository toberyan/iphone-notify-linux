// SPDX-License-Identifier: GPL-3.0-or-later
// dde 任务栏插件：iPhone 通知入口
// 状态来源 ~/.local/state/phone-notify/status.json（由 phone-notify-collect 每 2s 写）
// 未连接 iPhone 时图标压暗，点击命令自身会再校验一次连接状态后直接退出。
#pragma once

#include <dde-dock/pluginsiteminterface_v2.h>

#include <QObject>

class QLabel;
class QTimer;
class PhoneNotifyWidget;

class PhoneNotifyPlugin : public QObject, public PluginsItemInterfaceV2
{
    Q_OBJECT
    Q_INTERFACES(PluginsItemInterfaceV2)
    Q_PLUGIN_METADATA(IID ModuleInterface_iid_V2 FILE "phone-notify.json")

public:
    explicit PhoneNotifyPlugin(QObject *parent = nullptr);

    Dock::PluginFlags flags() const override
    {
        return Dock::Type_Tray | Dock::Attribute_CanDrag | Dock::Attribute_CanInsert;
    }

    const QString pluginName() const override;
    const QString pluginDisplayName() const override;
    void init(PluginProxyInterface *proxyInter) override;
    QWidget *itemWidget(const QString &itemKey) override;
    QWidget *itemTipsWidget(const QString &itemKey) override;
    const QString itemCommand(const QString &itemKey) override;
    const QString itemContextMenu(const QString &itemKey) override;
    void invokedMenuItem(const QString &itemKey, const QString &menuId, const bool checked) override;
    int itemSortKey(const QString &itemKey) override;
    void setSortKey(const QString &itemKey, const int order) override;
    void refreshIcon(const QString &itemKey) override;

public Q_SLOTS:
    void syncFromSystem();

private:
    void refreshUi();
    static QString stateFile();
    static QString toggleScript();

    PluginProxyInterface *m_proxyInter = nullptr;
    PhoneNotifyWidget *m_widget = nullptr;
    QLabel *m_tips = nullptr;
    QTimer *m_timer = nullptr;
    bool m_connected = false;
    int m_unread = 0;
    int m_battery = -1;   // -1 表示没取到电量
    int m_sortKey = 90;
};
