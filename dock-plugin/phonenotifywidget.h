// SPDX-License-Identifier: GPL-3.0-or-later
// 任务栏托盘图标：iPhone 通知（纯绘制，不拦截鼠标事件——点击由 dock 容器处理）
#pragma once

#include <QWidget>

class PhoneNotifyWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PhoneNotifyWidget(QWidget *parent = nullptr);

    void setState(bool connected, int unread);
    bool connected() const { return m_connected; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private:
    bool m_connected = false;
    int m_unread = 0;
};
