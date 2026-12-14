#include "backgrounddialog.h"
#include "ui_backgrounddialog.h"

#include <QColorDialog>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QUrl>
#include <QtGlobal>

namespace {
struct BackgroundPreset
{
    const char *zhName;
    const char *enName;
    int width;
    int height;
};

constexpr BackgroundPreset kPresets[] = {
    { "相機 3:2 (1800 x 1200)",         "Camera 3:2 (1800 x 1200)",         1800, 1200 },
    { "手機照片 4:3 (1600 x 1200)",     "Phone Photo 4:3 (1600 x 1200)",     1600, 1200 },
    { "手機直式 3:4 (1200 x 1600)",     "Phone Portrait 3:4 (1200 x 1600)",  1200, 1600 },
    { "影片橫式 16:9 (1920 x 1080)",    "Video 16:9 Full HD (1920 x 1080)",  1920, 1080 },
    { "影片直式 9:16 (1080 x 1920)",    "Video Portrait 9:16 (1080 x 1920)", 1080, 1920 },
    { "正方形 1:1 (1200 x 1200)",       "Square 1:1 (1200 x 1200)",         1200, 1200 },
    { "A4 直式 300 DPI (2480 x 3508)",  "A4 Portrait 300 DPI (2480 x 3508)", 2480, 3508 },
    { "A4 橫式 300 DPI (3508 x 2480)",  "A4 Landscape 300 DPI (3508 x 2480)",3508, 2480 },
    { "A4 直式 150 DPI (1240 x 1754)",  "A4 Portrait 150 DPI (1240 x 1754)", 1240, 1754 },
    };
} // namespace

BackgroundDialog::BackgroundDialog(SettingsDialog::Language language, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::BackgroundDialog)
    , m_language(language)
{
    ui->setupUi(this);
    setAcceptDrops(true);

    applyLanguage();
    setupConnections();

    onPresetChanged(0);
    onCustomModeToggled();
    updateComputedRatioSize();
    updateColorPreview();
}

BackgroundDialog::~BackgroundDialog()
{
    delete ui;
}

QSize BackgroundDialog::backgroundSize() const
{
    return m_resultSize;
}

QColor BackgroundDialog::backgroundColor() const
{
    return m_resultColor;
}

QImage BackgroundDialog::backgroundImage() const
{
    return m_resultImage;
}

bool BackgroundDialog::isImageBackground() const
{
    return m_resultIsImage;
}

QString BackgroundDialog::localizedText(const QString &zh, const QString &en) const
{
    return (m_language == SettingsDialog::Language::TraditionalChinese) ? zh : en;
}

void BackgroundDialog::applyLanguage()
{
    setWindowTitle(localizedText(QStringLiteral("新增背景"), QStringLiteral("Add Background")));

    ui->tabWidget->setTabText(0, localizedText(QStringLiteral("常用背景"), QStringLiteral("Presets")));
    ui->tabWidget->setTabText(1, localizedText(QStringLiteral("自訂大小／比例"), QStringLiteral("Custom Size / Ratio")));
    ui->tabWidget->setTabText(2, localizedText(QStringLiteral("圖片檔案"), QStringLiteral("Image File")));

    // 常用背景分頁
    ui->presetPromptLabel->setText(localizedText(
        QStringLiteral("選擇常用尺寸／比例預設："),
        QStringLiteral("Select a common preset:")));
    ui->presetCombo->clear();
    for (const BackgroundPreset &preset : kPresets) {
        ui->presetCombo->addItem(localizedText(QString::fromUtf8(preset.zhName), QString::fromUtf8(preset.enName)));
    }

    // 自訂大小／比例分頁
    ui->customSizeRadio->setText(localizedText(
        QStringLiteral("自訂像素大小（寬 x 高）"),
        QStringLiteral("Custom Pixel Size (W x H)")));
    ui->widthTitleLabel->setText(localizedText(QStringLiteral("寬度："), QStringLiteral("Width:")));
    ui->heightTitleLabel->setText(localizedText(QStringLiteral("高度："), QStringLiteral("Height:")));
    ui->customRatioRadio->setText(localizedText(
        QStringLiteral("自訂比例（依比例與基準寬度換算）"),
        QStringLiteral("Custom Aspect Ratio (Ratio + Base Width)")));
    ui->ratioTitleLabel->setText(localizedText(QStringLiteral("比例："), QStringLiteral("Ratio:")));
    ui->ratioBaseTitleLabel->setText(localizedText(QStringLiteral("基準寬："), QStringLiteral("Base W:")));

    // 圖片檔案分頁
    ui->imageDropPreviewLabel->setText(localizedText(
        QStringLiteral("將圖片拖曳至此視窗\n或點擊下方按鈕選擇圖片檔案"),
        QStringLiteral("Drag & drop an image onto this window\nor click Browse below")));
    ui->browseImageButton->setText(localizedText(
        QStringLiteral("選擇圖片檔案..."),
        QStringLiteral("Browse Image...")));
    ui->imagePathInfoLabel->setText(localizedText(
        QStringLiteral("尚未選擇圖片"),
        QStringLiteral("No image selected")));

    // 畫布底色與底部按鈕
    ui->colorGroupBox->setTitle(localizedText(
        QStringLiteral("畫布底色（非圖片背景適用）"),
        QStringLiteral("Canvas Fill Color (for Preset / Custom)")));
    ui->colorCombo->clear();
    ui->colorCombo->addItem(localizedText(QStringLiteral("白色 (#FFFFFF)"), QStringLiteral("White (#FFFFFF)")), QColor(Qt::white));
    ui->colorCombo->addItem(localizedText(QStringLiteral("透明 (Transparent)"), QStringLiteral("Transparent")), QColor(Qt::transparent));
    ui->colorCombo->addItem(localizedText(QStringLiteral("黑色 (#000000)"), QStringLiteral("Black (#000000)")), QColor(Qt::black));
    ui->colorCombo->addItem(localizedText(QStringLiteral("自訂顏色..."), QStringLiteral("Custom Color...")), QColor());

    ui->customColorButton->setText(localizedText(QStringLiteral("選色"), QStringLiteral("Pick")));
    ui->cancelButton->setText(localizedText(QStringLiteral("取消"), QStringLiteral("Cancel")));
    ui->okButton->setText(localizedText(QStringLiteral("套用背景"), QStringLiteral("Apply Background")));
}

void BackgroundDialog::setupConnections()
{
    connect(ui->presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BackgroundDialog::onPresetChanged);
    connect(ui->customSizeRadio, &QRadioButton::toggled, this, &BackgroundDialog::onCustomModeToggled);
    connect(ui->customRatioRadio, &QRadioButton::toggled, this, &BackgroundDialog::onCustomModeToggled);
    connect(ui->ratioWSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &BackgroundDialog::onCustomRatioOrBaseChanged);
    connect(ui->ratioHSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &BackgroundDialog::onCustomRatioOrBaseChanged);
    connect(ui->ratioBaseWidthSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &BackgroundDialog::onCustomRatioOrBaseChanged);
    connect(ui->colorCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BackgroundDialog::onColorChoiceChanged);
    connect(ui->customColorButton, &QPushButton::clicked, this, &BackgroundDialog::onPickCustomColor);
    connect(ui->browseImageButton, &QPushButton::clicked, this, &BackgroundDialog::onBrowseImage);
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->okButton, &QPushButton::clicked, this, &BackgroundDialog::onAcceptClicked);
}

void BackgroundDialog::onPresetChanged(int index)
{
    const int count = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
    if (index < 0 || index >= count) {
        return;
    }
    const BackgroundPreset &preset = kPresets[index];
    ui->presetInfoLabel->setText(
        localizedText(
            QStringLiteral("套用尺寸：%1 x %2 像素"),
            QStringLiteral("Dimensions: %1 x %2 px"))
            .arg(preset.width)
            .arg(preset.height));
}

void BackgroundDialog::onCustomModeToggled()
{
    const bool useSize = ui->customSizeRadio->isChecked();
    ui->widthSpin->setEnabled(useSize);
    ui->heightSpin->setEnabled(useSize);
    ui->ratioWSpin->setEnabled(!useSize);
    ui->ratioHSpin->setEnabled(!useSize);
    ui->ratioBaseWidthSpin->setEnabled(!useSize);
}

void BackgroundDialog::onCustomRatioOrBaseChanged()
{
    updateComputedRatioSize();
}

void BackgroundDialog::updateComputedRatioSize()
{
    const double rw = qMax(0.1, ui->ratioWSpin->value());
    const double rh = qMax(0.1, ui->ratioHSpin->value());
    const int w = ui->ratioBaseWidthSpin->value();
    const int h = qMax(1, qRound(static_cast<double>(w) * rh / rw));

    ui->ratioComputedLabel->setText(
        localizedText(
            QStringLiteral("換算畫布尺寸：%1 x %2 像素"),
            QStringLiteral("Computed Canvas Size: %1 x %2 px"))
            .arg(w)
            .arg(h));
}

void BackgroundDialog::onColorChoiceChanged(int index)
{
    const bool isCustom = (index == 3);
    ui->customColorButton->setEnabled(isCustom);
    if (!isCustom) {
        m_selectedColor = ui->colorCombo->currentData().value<QColor>();
    }
    updateColorPreview();
}

void BackgroundDialog::onPickCustomColor()
{
    const QColor initial = (m_selectedColor.alpha() == 0) ? QColor(Qt::white) : m_selectedColor;
    const QColor picked = QColorDialog::getColor(
        initial,
        this,
        localizedText(QStringLiteral("選擇背景顏色"), QStringLiteral("Select Background Color")),
        QColorDialog::ShowAlphaChannel);
    if (picked.isValid()) {
        m_selectedColor = picked;
        updateColorPreview();
    }
}

void BackgroundDialog::updateColorPreview()
{
    if (m_selectedColor.alpha() == 0) {
        ui->colorSwatchLabel->setStyleSheet(QStringLiteral(
            "background-color: transparent; border: 1px dashed #9e9ea8; border-radius: 4px;"));
    } else {
        ui->colorSwatchLabel->setStyleSheet(
            QStringLiteral("background-color: %1; border: 1px solid #9e9ea8; border-radius: 4px;")
                .arg(m_selectedColor.name(QColor::HexArgb)));
    }
}

void BackgroundDialog::onBrowseImage()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        localizedText(QStringLiteral("選擇背景圖片"), QStringLiteral("Select Background Image")),
        QDir::homePath(),
        localizedText(
            QStringLiteral("影像檔案 (*.png *.jpg *.jpeg *.bmp *.tif *.tiff);;所有檔案 (*.*)"),
            QStringLiteral("Image Files (*.png *.jpg *.jpeg *.bmp *.tif *.tiff);;All Files (*.*)")));
    if (!filePath.isEmpty()) {
        loadBackgroundImageFromPath(filePath);
    }
}

bool BackgroundDialog::loadBackgroundImageFromPath(const QString &filePath)
{
    QImage img(filePath);
    if (img.isNull()) {
        QMessageBox::warning(
            this,
            localizedText(QStringLiteral("載入失敗"), QStringLiteral("Load Failed")),
            localizedText(QStringLiteral("無法載入圖片檔案：\n%1"), QStringLiteral("Failed to load image:\n%1")).arg(filePath));
        return false;
    }

    m_loadedImage = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    m_loadedImagePath = filePath;

    const QPixmap preview = QPixmap::fromImage(m_loadedImage).scaled(
        340, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    ui->imageDropPreviewLabel->setText(QString());
    ui->imageDropPreviewLabel->setPixmap(preview);

    const QFileInfo info(filePath);
    ui->imagePathInfoLabel->setText(
        QStringLiteral("%1 (%2 x %3 px)")
            .arg(info.fileName())
            .arg(m_loadedImage.width())
            .arg(m_loadedImage.height()));

    ui->tabWidget->setCurrentIndex(2);
    return true;
}

QString BackgroundDialog::extractImagePathFromMimeData(const QMimeData *mimeData) const
{
    if (!mimeData || !mimeData->hasUrls()) {
        return QString();
    }

    const QList<QByteArray> supportedFormats = QImageReader::supportedImageFormats();
    for (const QUrl &url : mimeData->urls()) {
        if (!url.isLocalFile()) {
            continue;
        }
        const QString localPath = url.toLocalFile();
        const QFileInfo info(localPath);
        if (!info.isFile()) {
            continue;
        }
        const QByteArray suffix = info.suffix().toLower().toUtf8();
        if (!suffix.isEmpty() && supportedFormats.contains(suffix)) {
            return localPath;
        }
    }
    return QString();
}

void BackgroundDialog::dragEnterEvent(QDragEnterEvent *event)
{
    if (!extractImagePathFromMimeData(event->mimeData()).isEmpty()) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void BackgroundDialog::dragMoveEvent(QDragMoveEvent *event)
{
    if (!extractImagePathFromMimeData(event->mimeData()).isEmpty()) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void BackgroundDialog::dropEvent(QDropEvent *event)
{
    const QString path = extractImagePathFromMimeData(event->mimeData());
    if (!path.isEmpty()) {
        loadBackgroundImageFromPath(path);
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void BackgroundDialog::onAcceptClicked()
{
    const int tab = ui->tabWidget->currentIndex();
    if (tab == 0) {
        const int idx = ui->presetCombo->currentIndex();
        const int count = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
        if (idx < 0 || idx >= count) {
            return;
        }
        m_resultSize = QSize(kPresets[idx].width, kPresets[idx].height);
        m_resultColor = m_selectedColor;
        m_resultImage = QImage();
        m_resultIsImage = false;
        accept();
    } else if (tab == 1) {
        if (ui->customSizeRadio->isChecked()) {
            m_resultSize = QSize(ui->widthSpin->value(), ui->heightSpin->value());
        } else {
            const double rw = qMax(0.1, ui->ratioWSpin->value());
            const double rh = qMax(0.1, ui->ratioHSpin->value());
            const int w = ui->ratioBaseWidthSpin->value();
            const int h = qMax(1, qRound(static_cast<double>(w) * rh / rw));
            m_resultSize = QSize(w, h);
        }
        m_resultColor = m_selectedColor;
        m_resultImage = QImage();
        m_resultIsImage = false;
        accept();
    } else {
        if (m_loadedImage.isNull()) {
            QMessageBox::information(
                this,
                localizedText(QStringLiteral("尚未選擇圖片"), QStringLiteral("No Image Selected")),
                localizedText(
                    QStringLiteral("請先選擇或拖曳一張圖片檔案作為背景。"),
                    QStringLiteral("Please browse or drag & drop an image file first.")));
            return;
        }
        m_resultSize = m_loadedImage.size();
        m_resultColor = Qt::transparent;
        m_resultImage = m_loadedImage;
        m_resultIsImage = true;
        accept();
    }
}