// histogramdialog.cpp
#include "histogramdialog.h"
#include "histogramwidget.h"

#include <QLabel>
#include <QVBoxLayout>

HistogramDialog::HistogramDialog(SettingsDialog::Language language, QWidget *parent)
    : QDialog(parent)
    , m_language(language)
{
    setStyleSheet(QStringLiteral(
        "QDialog { background-color: #252526; color: #e0e0e0; }"
        "QLabel { color: #d4d4d8; font-size: 12px; }"));
    resize(620, 390);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    m_infoLabel = new QLabel(this);
    m_histogramWidget = new HistogramWidget(this);

    layout->addWidget(m_infoLabel);
    layout->addWidget(m_histogramWidget, 1);

    setLanguage(language);
}

QString HistogramDialog::localizedText(const QString &zh, const QString &en) const
{
    return (m_language == SettingsDialog::Language::TraditionalChinese) ? zh : en;
}

void HistogramDialog::setLanguage(SettingsDialog::Language language)
{
    m_language = language;
    setWindowTitle(localizedText(QStringLiteral("灰階直方圖"), QStringLiteral("Grayscale Histogram")));
    m_histogramWidget->setEmptyText(
        localizedText(QStringLiteral("尚無直方圖資料"), QStringLiteral("No histogram data")));
    m_histogramWidget->setAxisTitle(
        localizedText(QStringLiteral("灰階亮度 (0–255)"), QStringLiteral("Grayscale Intensity (0–255)")));
    updateData(m_lastData);
}

void HistogramDialog::updateData(const ImageProcessor::HistogramResult &data)
{
    m_lastData = data;
    if (data.isEmpty()) {
        m_infoLabel->setText(localizedText(QStringLiteral("尚未載入影像"), QStringLiteral("No image loaded")));
    } else {
        m_infoLabel->setText(
            localizedText(
                QStringLiteral("尺寸：%1 × %2 ｜ 總像素數：%3 ｜ 最高柱像素數：%4"),
                QStringLiteral("Size: %1 × %2 | Total Pixels: %3 | Max Bin Count: %4"))
                .arg(data.width)
                .arg(data.height)
                .arg(data.totalPixels)
                .arg(data.maxCount));
    }
    m_histogramWidget->setHistogramData(data);
}