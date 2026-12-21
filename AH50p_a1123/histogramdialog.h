// histogramdialog.h
#ifndef HISTOGRAMDIALOG_H
#define HISTOGRAMDIALOG_H

#include "imageprocessor.h"
#include "settingsdialog.h"
#include <QDialog>

class HistogramWidget;
class QLabel;

class HistogramDialog : public QDialog
{
    Q_OBJECT

public:
    explicit HistogramDialog(SettingsDialog::Language language, QWidget *parent = nullptr);

    void updateData(const ImageProcessor::HistogramResult &data);
    void setLanguage(SettingsDialog::Language language);

private:
    QString localizedText(const QString &zh, const QString &en) const;

    SettingsDialog::Language m_language;
    ImageProcessor::HistogramResult m_lastData{};
    HistogramWidget *m_histogramWidget = nullptr;
    QLabel *m_infoLabel = nullptr;
};

#endif // HISTOGRAMDIALOG_H