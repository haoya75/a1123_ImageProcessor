// histogramwidget.cpp
#include "histogramwidget.h"

#include <QPaintEvent>
#include <QPainter>
#include <algorithm>
#include <array>

HistogramWidget::HistogramWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(540, 300);
}

void HistogramWidget::setHistogramData(const ImageProcessor::HistogramResult &data)
{
    m_data = data;
    update();
}

void HistogramWidget::setEmptyText(const QString &text)
{
    m_emptyText = text;
    update();
}

void HistogramWidget::setAxisTitle(const QString &title)
{
    m_axisTitle = title;
    update();
}

void HistogramWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.fillRect(rect(), QColor(30, 30, 32)); // 搭配主程式深色背景 #1e1e20

    constexpr int leftMargin = 58;
    constexpr int rightMargin = 22;
    constexpr int topMargin = 20;
    constexpr int bottomMargin = 42;

    const QRect plotRect(
        leftMargin,
        topMargin,
        width() - leftMargin - rightMargin,
        height() - topMargin - bottomMargin);

    if (plotRect.width() <= 0 || plotRect.height() <= 0) {
        return;
    }

    painter.setPen(QColor(80, 80, 86));
    painter.drawRect(plotRect);

    if (m_data.isEmpty() || m_data.maxCount == 0) {
        painter.setPen(QColor(150, 150, 156));
        painter.drawText(plotRect, Qt::AlignCenter, m_emptyText);
        return;
    }

    // 繪製水平格線與 Y 軸刻度
    constexpr int yTicks = 4;
    QFont tickFont = painter.font();
    tickFont.setPointSize(8);
    painter.setFont(tickFont);

    for (int i = 0; i <= yTicks; ++i) {
        const double ratio = static_cast<double>(i) / yTicks;
        const int y = plotRect.bottom() - static_cast<int>(ratio * plotRect.height());
        const int tickValue = static_cast<int>(ratio * m_data.maxCount);

        painter.setPen(QColor(52, 52, 58));
        painter.drawLine(plotRect.left() + 1, y, plotRect.right() - 1, y);

        painter.setPen(QColor(200, 200, 206));
        painter.drawText(QRect(4, y - 8, leftMargin - 10, 16),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(tickValue));
    }

    // 繪製 256 個灰階長條（使用你專案選取框同款藍色 #2f80ed）
    const double binWidth = static_cast<double>(plotRect.width()) / 256.0;
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(47, 128, 237));

    for (int i = 0; i < 256; ++i) {
        const int count = m_data.bins[i];
        if (count <= 0) {
            continue;
        }
        const double barHeight = (static_cast<double>(count) / m_data.maxCount) * plotRect.height();
        const int x = plotRect.left() + static_cast<int>(i * binWidth);
        const int w = std::max(1, static_cast<int>((i + 1) * binWidth) - static_cast<int>(i * binWidth));
        const int h = std::max(1, static_cast<int>(barHeight));
        const int y = plotRect.bottom() - h + 1;

        painter.drawRect(x, y, w, h);
    }

    // 繪製 X 軸刻度（0, 64, 128, 192, 255）
    constexpr std::array<int, 5> xTicks{0, 64, 128, 192, 255};
    painter.setPen(QColor(200, 200, 206));
    for (const int tick : xTicks) {
        const int x = plotRect.left() + static_cast<int>((tick / 255.0) * plotRect.width());
        painter.drawLine(x, plotRect.bottom(), x, plotRect.bottom() + 4);
        painter.drawText(QRect(x - 18, plotRect.bottom() + 6, 36, 16),
                         Qt::AlignCenter,
                         QString::number(tick));
    }

    painter.drawText(QRect(plotRect.left(), height() - 18, plotRect.width(), 16),
                     Qt::AlignCenter,
                     m_axisTitle);
}