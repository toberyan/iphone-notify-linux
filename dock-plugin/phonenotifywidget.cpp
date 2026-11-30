// SPDX-License-Identifier: GPL-3.0-or-later
#include "phonenotifywidget.h"

#include <dde-dock/constants.h>

#include <QPainter>
#include <QPainterPath>

// 与参考实现一致：容器把 itemWidget 固定成 16x16，16x16 方框正好居中在任务栏
// 图标中线上。下面的图形按 16x16 图纸绘制，机身 4..12 x 1.5..14.5，几何中心
// 就是 (8,8)，不需要额外的墨迹补偿。
static constexpr qreal kAlignNudge = 0.0;

PhoneNotifyWidget::PhoneNotifyWidget(QWidget *parent)
    : QWidget(parent)
{
}

QSize PhoneNotifyWidget::sizeHint() const
{
    return Dock::TRAY_PLUGIN_ITEM_FIXED_SIZE;
}

void PhoneNotifyWidget::setState(bool connected, int unread)
{
    if (m_connected == connected && m_unread == unread)
        return;
    m_connected = connected;
    m_unread = unread;
    update();
}

void PhoneNotifyWidget::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    const Dock::Position position = qApp->property(PROP_POSITION).value<Dock::Position>();
    if (position == Dock::Bottom || position == Dock::Top) {
        setMaximumWidth(height());
        setMaximumHeight(QWIDGETSIZE_MAX);
    } else {
        setMaximumHeight(width());
        setMaximumWidth(QWIDGETSIZE_MAX);
    }
}

void PhoneNotifyWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal scale = qMin<qreal>(16.0, qMin(width(), height())) / 16.0;
    p.translate(QRectF(rect()).center() + QPointF(0.0, kAlignNudge));
    p.scale(scale, scale);
    p.translate(-8.0, -8.0);

    QColor color = palette().color(QPalette::Active, QPalette::WindowText);
    if (!m_connected)
        color.setAlpha(80);   // 未连接：整体压暗，等同“不可用”

    const QPen pen(color, 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    // 手机机身 + 听筒 + 底部指示条
    const QRectF body(4.0, 1.5, 8.0, 13.0);
    p.drawRoundedRect(body, 1.6, 1.6);
    p.drawLine(QPointF(6.6, 3.2), QPointF(9.4, 3.2));
    p.drawLine(QPointF(7.2, 13.2), QPointF(8.8, 13.2));

    if (!m_connected) {
        // 未连接：一道斜杠表示功能不可用
        QPen slash(color, 1.3, Qt::SolidLine, Qt::RoundCap);
        p.setPen(slash);
        p.drawLine(QPointF(2.6, 2.6), QPointF(13.4, 13.4));
        return;
    }

    // 已连接：未读角标（实心圆 + 背景色描边，避免和机身糊在一起）
    if (m_unread > 0) {
        QColor badge = palette().color(QPalette::Active, QPalette::Highlight);
        if (!badge.isValid())
            badge = QColor(0x2b, 0x8c, 0xff);
        p.setPen(Qt::NoPen);
        p.setBrush(badge);
        p.drawEllipse(QPointF(12.3, 3.7), 2.2, 2.2);
        p.setBrush(Qt::NoBrush);
    }
}
