#include "heightchart.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

HeightChart::HeightChart(QWidget *parent) : QWidget(parent) {
    setMinimumHeight(200);
    setStyleSheet("background-color: #252526; border: 1px solid #3c3c3c;");
}

void HeightChart::addPoint(double altitude, bool isError) {
    m_data.append({altitude, isError});
    if (m_data.size() > MAX_POINTS) {
        m_data.removeFirst();
    }
    update();
}

void HeightChart::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (m_data.isEmpty()) {
        painter.setPen(Qt::gray);
        painter.drawText(rect(), Qt::AlignCenter, "Ожидание данных...");
        return;
    }

    // Отступы для осей
    int marginLeft = 60;
    int marginRight = 20;
    int marginTop = 30;
    int marginBottom = 30;
    QRect plotArea = rect().adjusted(marginLeft, marginTop, -marginRight, -marginBottom);

    // Заголовок по центру
    painter.setPen(Qt::white);
    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, 0, width(), marginTop), Qt::AlignCenter, "Высота полёта (м)");
    font.setBold(false);
    painter.setFont(font);

    // Сетка
    painter.setPen(QPen(QColor("#3c3c3c"), 1, Qt::DashLine));
    for (int i = 0; i <= 4; ++i) {
        int y = plotArea.top() + (plotArea.height() / 4) * i;
        painter.drawLine(plotArea.left(), y, plotArea.right(), y);
    }

    // Минимум/максимум
    double minVal = 999999.0, maxVal = -999999.0;
    for (const auto &dp : m_data) {
        minVal = std::min(minVal, dp.alt);
        maxVal = std::max(maxVal, dp.alt);
    }
    double range = maxVal - minVal;
    if (range < 5.0) range = 5.0;
    minVal -= range * 0.1;
    maxVal += range * 0.1;

    // Ось Y
    painter.setPen(Qt::gray);
    for (int i = 0; i <= 4; ++i) {
        double val = minVal + (maxVal - minVal) * (1.0 - (double)i / 4.0);
        int y = plotArea.top() + (plotArea.height() / 4) * i;
        painter.drawText(QRect(0, y - 10, marginLeft - 5, 20), Qt::AlignRight | Qt::AlignVCenter, QString::number(val, 'f', 0));
    }

    // Линия графика
    QPainterPath path;
    bool first = true;
    for (int i = 0; i < m_data.size(); ++i) {
        if (m_data[i].isError) continue;

        double xRatio = (double)i / (MAX_POINTS - 1);
        double yRatio = (m_data[i].alt - minVal) / (maxVal - minVal);

        double px = plotArea.left() + xRatio * plotArea.width();
        double py = plotArea.bottom() - yRatio * plotArea.height();

        if (first) { path.moveTo(px, py); first = false; }
        else { path.lineTo(px, py); }
    }
    painter.setPen(QPen(QColor("#4ec9b0"), 2));
    painter.drawPath(path);

    // Красные крестики
    painter.setPen(QPen(Qt::red, 2));
    for (int i = 0; i < m_data.size(); ++i) {
        if (!m_data[i].isError) continue;

        double xRatio = (double)i / (MAX_POINTS - 1);
        double yRatio = (m_data[i].alt - minVal) / (maxVal - minVal);

        double px = plotArea.left() + xRatio * plotArea.width();
        double py = plotArea.bottom() - yRatio * plotArea.height();

        painter.drawLine(px - 3, py - 3, px + 3, py + 3);
        painter.drawLine(px - 3, py + 3, px + 3, py - 3);
    }
}
