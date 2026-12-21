#ifndef BACKGROUNDDIALOG_H
#define BACKGROUNDDIALOG_H

#include "settingsdialog.h"

#include <QColor>
#include <QDialog>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QImage>
#include <QMimeData>
#include <QSize>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class BackgroundDialog;
}
QT_END_NAMESPACE

/**
 * @brief 新增背景設定對話框（搭配 backgrounddialog.ui）
 *
 * 支援三種建立背景方式：
 * 1. 常用背景預設（相機 3:2、手機照片 4:3、影片 16:9 / 9:16、A4 等）
 * 2. 自訂大小或比例（直接輸入寬高像素，或輸入寬高比與基準寬度）
 * 3. 選擇圖片檔案作為背景（支援按鈕瀏覽與拖曳圖片至視窗）
 */
class BackgroundDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BackgroundDialog(SettingsDialog::Language language, QWidget *parent = nullptr);
    ~BackgroundDialog();

    QSize backgroundSize() const;
    QColor backgroundColor() const;
    QImage backgroundImage() const;
    bool isImageBackground() const;

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onPresetChanged(int index);
    void onCustomModeToggled();
    void onCustomRatioOrBaseChanged();
    void onColorChoiceChanged(int index);
    void onPickCustomColor();
    void onBrowseImage();
    void onAcceptClicked();

private:
    void applyLanguage();
    void setupConnections();
    void updateComputedRatioSize();
    void updateColorPreview();
    bool loadBackgroundImageFromPath(const QString &filePath);
    QString extractImagePathFromMimeData(const QMimeData *mimeData) const;
    QString localizedText(const QString &zh, const QString &en) const;

    Ui::BackgroundDialog *ui;
    SettingsDialog::Language m_language;

    QColor m_selectedColor = Qt::white;
    QImage m_loadedImage;
    QString m_loadedImagePath;

    QSize m_resultSize;
    QColor m_resultColor = Qt::white;
    QImage m_resultImage;
    bool m_resultIsImage = false;
};

#endif // BACKGROUNDDIALOG_H