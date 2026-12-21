// histogramwidget.h
#ifndef HISTOGRAMWIDGET_H
#define HISTOGRAMWIDGET_H

#include "imageprocessor.h"
#include <QWidget>

class HistogramWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HistogramWidget(QWidget *parent = nullptr);

    void setHistogramData(const ImageProcessor::HistogramResult &data);
    void setEmptyText(const QString &text);
    void setAxisTitle(const QString &title);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    ImageProcessor::HistogramResult m_data{};
    QString m_emptyText = QStringLiteral("尚無直方圖資料");
    QString m_axisTitle = QStringLiteral("灰階亮度 (0–255)");
};

#endif // HISTOGRAMWIDGET_H