#include "comparewidget.h"

#include <QLinearGradient>
#include <QPainter>

#include <algorithm>

CompareWidget::CompareWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(170);
    setMinimumWidth(260);
}

void CompareWidget::setData(const QVector<QPair<QString, int>> &items, int selected, int total)
{
    m_items = items;
    m_selected = selected;
    m_total = std::max(1, total);
    update();
}

void CompareWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const int w = width(), h = height();

    QFont tf("Consolas", 9);
    tf.setStyleHint(QFont::Monospace);
    tf.setBold(true);
    p.setFont(tf);
    p.setPen(QColor(222, 176, 64));
    p.drawText(QRectF(4, 0, w - 8, 20), Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("PAGE FAULTS BY ALGORITHM (lower is better)"));

    if (m_items.isEmpty()) return;

    int best = m_items[0].second;
    for (const auto &it : m_items) best = std::min(best, it.second);

    const double top = 24;
    const double rowH = (h - top - 4) / m_items.size();
    const double labelW = 62, valW = 44;
    const double barMax = w - labelW - valW - 10;

    QFont rf("Consolas", 9);
    rf.setStyleHint(QFont::Monospace);
    for (int i = 0; i < m_items.size(); ++i) {
        const double y = top + i * rowH;
        const bool sel = (i == m_selected);
        const int faults = m_items[i].second;

        p.setFont(rf);
        p.setPen(sel ? QColor(61, 220, 151) : QColor(200, 210, 200));
        p.drawText(QRectF(4, y, labelW, rowH), Qt::AlignLeft | Qt::AlignVCenter, m_items[i].first);

        QRectF track(labelW, y + rowH * 0.2, barMax, rowH * 0.6);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 14));
        p.drawRoundedRect(track, 4, 4);

        QRectF bar = track;
        bar.setWidth(std::max(3.0, barMax * double(faults) / m_total));
        QLinearGradient g(bar.topLeft(), bar.topRight());
        if (sel) { g.setColorAt(0, QColor(30, 150, 100)); g.setColorAt(1, QColor(61, 220, 151)); }
        else     { g.setColorAt(0, QColor(150, 110, 30)); g.setColorAt(1, QColor(222, 176, 64)); }
        p.setBrush(g);
        p.drawRoundedRect(bar, 4, 4);

        p.setPen(faults == best ? QColor(255, 235, 150) : QColor(200, 210, 200));
        p.drawText(QRectF(w - valW, y, valW, rowH), Qt::AlignRight | Qt::AlignVCenter,
                   QStringLiteral("%1%2").arg(faults).arg(faults == best ? QStringLiteral(" *") : QString()));
    }
}
