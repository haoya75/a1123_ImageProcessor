#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAbstractAnimation>
#include <QApplication>
#include <QColor>
#include <QDir>
#include <QEasingCurve>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QImageReader>
#include <QInputDialog>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMargins>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSignalBlocker>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QWheelEvent>
#include <QtGlobal>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 明確啟用視窗拖放接收，確保外部檔案拖入時會觸發 dragEnterEvent / dropEvent
    setAcceptDrops(true);

    // 安裝事件過濾器，分別監聽工作區尺寸、滾輪縮放及右側導覽縮圖的滑鼠操作
    ui->imageScrollArea->installEventFilter(this);
    ui->imageScrollArea->viewport()->installEventFilter(this);
    ui->navigatorPreviewLabel->installEventFilter(this);
    ui->navigatorPreviewLabel->setMouseTracking(true);

    setupTooltipStyle();
    setupFallbackIcons();
    setupSettingsCornerButton();
    setupDropOverlay();
    setupSidebarAnimation();
    setupSidebarModes();
    setupConnections();
    loadSavedLanguage();
    resetZoom();
    updateActionStates();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupTooltipStyle()
{
    // 設定全域提示框顏色，避免深色主題下提示文字與背景顏色相近而無法辨識
    const QString tooltipQss = QStringLiteral(
        "QToolTip {"
        "    background-color: #2d2d30;"
        "    color: #ffffff;"
        "    border: 1px solid #6c6c72;"
        "    border-radius: 4px;"
        "    padding: 4px 8px;"
        "}"
        );
    qApp->setStyleSheet(qApp->styleSheet() + QStringLiteral("\n") + tooltipQss);
}

void MainWindow::setupConnections()
{
    // 功能表與工具列 Action 連接
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::onOpenImage);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::onSaveImage);
    connect(ui->actionSaveAs, &QAction::triggered, this, &MainWindow::onSaveImageAs);
    connect(ui->actionReset, &QAction::triggered, this, &MainWindow::onResetImage);
    connect(ui->actionUndo, &QAction::triggered, this, &MainWindow::onUndo);
    connect(ui->actionRedo, &QAction::triggered, this, &MainWindow::onRedo);
    connect(ui->actionSettings, &QAction::triggered, this, &MainWindow::onOpenSettings);

    // 縮放滑桿、重製縮放比按鈕、右側側欄開關按鈕連接
    connect(ui->zoomSlider, &QSlider::valueChanged, this, &MainWindow::onZoomSliderChanged);
    connect(ui->resetZoomButton, &QPushButton::clicked, this, &MainWindow::onResetZoom);
    connect(ui->sidebarToggleButton, &QPushButton::clicked, this, &MainWindow::onToggleSidebar);

    // 側欄模式切換與「新增圖層」按鈕連接
    connect(m_sidebarModeGroup, &QButtonGroup::idClicked, this, &MainWindow::onSidebarModeChanged);
    connect(ui->addLayerButton, &QPushButton::clicked, this, &MainWindow::onAddLayerClicked);

    // 主工作區捲軸位置變動時同步重繪右側預覽紅框
    connect(ui->imageScrollArea->horizontalScrollBar(), &QScrollBar::valueChanged, this, [this]() {
        scheduleNavigatorUpdate(!m_isDraggingNavigator);
    });
    connect(ui->imageScrollArea->verticalScrollBar(), &QScrollBar::valueChanged, this, [this]() {
        scheduleNavigatorUpdate(!m_isDraggingNavigator);
    });

    // 圖片縮放或視窗變動導致捲軸範圍改變時，重新對齊紅框比例
    connect(ui->imageScrollArea->horizontalScrollBar(), &QScrollBar::rangeChanged, this, [this]() {
        scheduleNavigatorUpdate(true);
    });
    connect(ui->imageScrollArea->verticalScrollBar(), &QScrollBar::rangeChanged, this, [this]() {
        scheduleNavigatorUpdate(true);
    });

    // 註：actionExit 已於 mainwindow.ui 的 <connections> 中直接連接至 MainWindow::close()
}

void MainWindow::setupFallbackIcons()
{
    if (ui->actionOpen->icon().isNull()) {
        ui->actionOpen->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
    }
    if (ui->actionSave->icon().isNull()) {
        ui->actionSave->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
    }
    if (ui->actionSaveAs->icon().isNull()) {
        ui->actionSaveAs->setIcon(style()->standardIcon(QStyle::SP_DriveFDIcon));
    }
    if (ui->actionExit->icon().isNull()) {
        ui->actionExit->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));
    }
    if (ui->actionUndo->icon().isNull()) {
        ui->actionUndo->setIcon(style()->standardIcon(QStyle::SP_ArrowBack));
    }
    if (ui->actionRedo->icon().isNull()) {
        ui->actionRedo->setIcon(style()->standardIcon(QStyle::SP_ArrowForward));
    }
    if (ui->actionReset->icon().isNull()) {
        ui->actionReset->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    }
    if (ui->actionSettings->icon().isNull()) {
        ui->actionSettings->setIcon(createGearIcon());
    }
}

QIcon MainWindow::createGearIcon() const
{
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(QPalette::WindowText));
    painter.translate(16.0, 16.0);

    for (int i = 0; i < 8; ++i) {
        painter.drawRoundedRect(QRectF(-2.6, -13.5, 5.2, 6.0), 1.2, 1.2);
        painter.rotate(45.0);
    }

    painter.drawEllipse(QPointF(0.0, 0.0), 9.2, 9.2);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawEllipse(QPointF(0.0, 0.0), 4.2, 4.2);

    return QIcon(pixmap);
}

QIcon MainWindow::createPencilIcon() const
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(QColor(255, 255, 255));
    pen.setWidthF(1.8);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    // 繪製白色斜向畫筆外框與筆尖
    painter.save();
    painter.translate(12.0, 12.0);
    painter.rotate(-45.0);
    painter.drawRoundedRect(QRectF(-2.4, -7.5, 4.8, 12.0), 1.0, 1.0);
    QPolygonF tip;
    tip << QPointF(-2.4, 4.5) << QPointF(2.4, 4.5) << QPointF(0.0, 8.8);
    painter.drawPolygon(tip);
    painter.drawLine(QPointF(-2.4, -4.0), QPointF(2.4, -4.0));
    painter.restore();

    return QIcon(pixmap);
}

QIcon MainWindow::createTrashIcon() const
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(QColor(255, 69, 58));
    pen.setWidthF(1.8);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    // 垃圾桶上蓋提把與橫桿
    painter.drawLine(QPointF(9.0, 4.5), QPointF(15.0, 4.5));
    painter.drawLine(QPointF(5.0, 7.0), QPointF(19.0, 7.0));

    // 垃圾桶桶身
    QPolygonF body;
    body << QPointF(6.5, 7.0)
         << QPointF(17.5, 7.0)
         << QPointF(16.2, 19.5)
         << QPointF(7.8, 19.5);
    painter.drawPolygon(body);

    // 桶身垂直紋路
    painter.drawLine(QPointF(10.2, 10.2), QPointF(10.5, 16.5));
    painter.drawLine(QPointF(13.8, 10.2), QPointF(13.5, 16.5));

    return QIcon(pixmap);
}

void MainWindow::setupSettingsCornerButton()
{
    addAction(ui->actionSettings);

    // 以容器搭配右側 12px 邊距，讓設定齒輪往左移動並與視窗右緣保留空間
    auto *cornerContainer = new QWidget(ui->menubar);
    auto *cornerLayout = new QHBoxLayout(cornerContainer);
    cornerLayout->setContentsMargins(0, 0, 12, 0);
    cornerLayout->setSpacing(0);

    m_settingsButton = new QToolButton(cornerContainer);
    m_settingsButton->setDefaultAction(ui->actionSettings);
    m_settingsButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_settingsButton->setAutoRaise(true);
    m_settingsButton->setIconSize(QSize(16, 16));
    m_settingsButton->setFixedWidth(28);

    cornerLayout->addWidget(m_settingsButton);
    ui->menubar->setCornerWidget(cornerContainer, Qt::TopRightCorner);
}

void MainWindow::setupDropOverlay()
{
    // 建立覆蓋於 imageScrollArea 上的灰色系醒目遮罩
    m_dropOverlayLabel = new QLabel(ui->imageScrollArea);
    m_dropOverlayLabel->setAlignment(Qt::AlignCenter);
    m_dropOverlayLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_dropOverlayLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "    background-color: rgba(65, 65, 70, 210);"
        "    border: 3px dashed #d0d0d5;"
        "    border-radius: 8px;"
        "    color: #ffffff;"
        "    font-size: 24px;"
        "    font-weight: bold;"
        "    letter-spacing: 2px;"
        "}"
        ));
    m_dropOverlayLabel->hide();
}

void MainWindow::setupSidebarAnimation()
{
    ui->rightSidebarWidget->setFixedWidth(0);
    ui->rightSidebarWidget->setVisible(false);
    ui->sidebarToggleButton->setText(QStringLiteral("<"));

    m_sidebarAnimation = new QVariantAnimation(this);
    m_sidebarAnimation->setDuration(220);
    m_sidebarAnimation->setEasingCurve(QEasingCurve::InOutCubic);

    connect(m_sidebarAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        ui->rightSidebarWidget->setFixedWidth(value.toInt());
    });

    connect(m_sidebarAnimation, &QVariantAnimation::finished, this, [this]() {
        if (m_isSidebarOpen) {
            ui->sidebarToggleButton->setText(QStringLiteral(">"));
            ui->sidebarToggleButton->setToolTip(localizedText(QStringLiteral("關閉側欄"), QStringLiteral("Close Sidebar")));
        } else {
            ui->rightSidebarWidget->setVisible(false);
            ui->sidebarToggleButton->setText(QStringLiteral("<"));
            ui->sidebarToggleButton->setToolTip(localizedText(QStringLiteral("開啟側欄"), QStringLiteral("Open Sidebar")));
        }

        if (!m_currentPixmap.isNull()) {
            m_baseScale = calculateFitScale();
            updateImageDisplay(true);
        }
    });
}

void MainWindow::setupSidebarModes()
{
    m_sidebarModeGroup = new QButtonGroup(this);
    m_sidebarModeGroup->setExclusive(true);
    m_sidebarModeGroup->addButton(ui->layerModeButton, 0);
    m_sidebarModeGroup->addButton(ui->otherModeButton, 1);

    ui->layerModeButton->setChecked(true);
    ui->sidebarStackedWidget->setCurrentIndex(0);
    rebuildLayerListUI();
}

void MainWindow::loadSavedLanguage()
{
    QSettings settings(QStringLiteral("AH50p"), QStringLiteral("AH50p_a1123"));
    const int saved = settings.value(QStringLiteral("language"), 0).toInt();
    const auto language = (saved == 1)
                              ? SettingsDialog::Language::English
                              : SettingsDialog::Language::TraditionalChinese;
    applyLanguage(language);
}

void MainWindow::applyLanguage(SettingsDialog::Language language)
{
    m_currentLanguage = language;

    QSettings settings(QStringLiteral("AH50p"), QStringLiteral("AH50p_a1123"));
    settings.setValue(QStringLiteral("language"), static_cast<int>(language));

    // MenuBar
    ui->menuFile->setTitle(localizedText(QStringLiteral("檔案(&F)"), QStringLiteral("&File")));
    ui->menuEdit->setTitle(localizedText(QStringLiteral("編輯(&E)"), QStringLiteral("&Edit")));
    ui->menuImage->setTitle(localizedText(QStringLiteral("影像(&I)"), QStringLiteral("&Image")));

    // Actions
    ui->actionOpen->setText(localizedText(QStringLiteral("開啟(&O)..."), QStringLiteral("&Open...")));
    ui->actionOpen->setStatusTip(localizedText(QStringLiteral("開啟影像檔案"), QStringLiteral("Open an image file")));

    ui->actionSave->setText(localizedText(QStringLiteral("儲存(&S)"), QStringLiteral("&Save")));
    ui->actionSave->setStatusTip(localizedText(QStringLiteral("儲存目前影像"), QStringLiteral("Save current image")));

    ui->actionSaveAs->setText(localizedText(QStringLiteral("另存新檔(&A)..."), QStringLiteral("Save &As...")));
    ui->actionSaveAs->setStatusTip(localizedText(QStringLiteral("另存影像檔案"), QStringLiteral("Save image as a new file")));

    ui->actionExit->setText(localizedText(QStringLiteral("結束(&X)"), QStringLiteral("E&xit")));
    ui->actionExit->setStatusTip(localizedText(QStringLiteral("關閉應用程式"), QStringLiteral("Exit the application")));

    ui->actionUndo->setText(localizedText(QStringLiteral("復原(&U)"), QStringLiteral("&Undo")));
    ui->actionUndo->setStatusTip(localizedText(QStringLiteral("復原上一步操作"), QStringLiteral("Undo last action")));

    ui->actionRedo->setText(localizedText(QStringLiteral("重做(&R)"), QStringLiteral("&Redo")));
    ui->actionRedo->setStatusTip(localizedText(QStringLiteral("重做操作"), QStringLiteral("Redo last undone action")));

    ui->actionReset->setText(localizedText(QStringLiteral("還原影像(&R)"), QStringLiteral("&Reset Image")));
    ui->actionReset->setStatusTip(localizedText(QStringLiteral("還原為原始影像"), QStringLiteral("Restore original image")));

    ui->actionSettings->setText(localizedText(QStringLiteral("設定"), QStringLiteral("Settings")));
    ui->actionSettings->setToolTip(localizedText(QStringLiteral("設定"), QStringLiteral("Settings")));
    ui->actionSettings->setStatusTip(localizedText(QStringLiteral("開啟應用程式設定視窗"), QStringLiteral("Open application settings")));

    // ToolBar
    ui->mainToolBar->setWindowTitle(localizedText(QStringLiteral("主工具列"), QStringLiteral("Main Toolbar")));

    // 主要工作區標題與拖曳遮罩文字
    ui->mainWorkspaceTitleLabel->setText(localizedText(QStringLiteral("主要工作區"), QStringLiteral("Main Workspace")));
    if (m_dropOverlayLabel) {
        m_dropOverlayLabel->setText(localizedText(QStringLiteral("拖曳加入圖片"), QStringLiteral("Drop Image Here")));
    }

    // 縮放控制列
    ui->zoomTitleLabel->setText(localizedText(QStringLiteral("縮放："), QStringLiteral("Zoom:")));
    ui->zoomSlider->setToolTip(localizedText(
        QStringLiteral("調整影像縮放比例 (10% - 400%)"),
        QStringLiteral("Adjust image zoom level (10% - 400%)")));
    ui->resetZoomButton->setText(localizedText(QStringLiteral("重製縮放比"), QStringLiteral("Reset Zoom")));
    ui->resetZoomButton->setToolTip(localizedText(
        QStringLiteral("將縮放比例重置為 100%"),
        QStringLiteral("Reset zoom level to 100%")));

    // 側欄與圖層模式介面
    ui->sidebarTitleLabel->setText(localizedText(QStringLiteral("工具側欄"), QStringLiteral("Tool Sidebar")));
    ui->layerModeButton->setText(localizedText(QStringLiteral("圖層"), QStringLiteral("Layers")));
    ui->otherModeButton->setText(localizedText(QStringLiteral("其他"), QStringLiteral("Other")));
    ui->existingLayersTitleLabel->setText(localizedText(QStringLiteral("現有圖層"), QStringLiteral("Current Layers")));
    ui->addLayerButton->setText(localizedText(QStringLiteral("新增圖層"), QStringLiteral("Add Layer")));
    ui->sidebarPlaceholderLabel->setText(localizedText(
        QStringLiteral("此處可放置影像調整參數或 AI 功能面板。"),
        QStringLiteral("Place image adjustment controls or AI tools here.")));
    ui->sidebarToggleButton->setToolTip(
        m_isSidebarOpen
            ? localizedText(QStringLiteral("關閉側欄"), QStringLiteral("Close Sidebar"))
            : localizedText(QStringLiteral("開啟側欄"), QStringLiteral("Open Sidebar")));

    renumberDefaultLayerNames();
    rebuildLayerListUI();

    if (m_currentPixmap.isNull()) {
        ui->imageLabel->setText(localizedText(
            QStringLiteral("影像工作區（請透過 檔案 -> 開啟 或直接拖曳圖片至此）"),
            QStringLiteral("Image Workspace (Open via File -> Open or drag & drop an image here)")));
        ui->navigatorPreviewLabel->setPixmap(QPixmap());
        ui->navigatorPreviewLabel->setText(localizedText(
            QStringLiteral("尚無影像"),
            QStringLiteral("No Image")));
    }

    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    const QString appTitle = localizedText(
        QStringLiteral("AI 輔助影像工作區"),
        QStringLiteral("AI-Assisted Image Workspace"));

    if (m_currentFilePath.isEmpty()) {
        setWindowTitle(appTitle);
    } else {
        setWindowTitle(QStringLiteral("%1 - %2").arg(QFileInfo(m_currentFilePath).fileName(), appTitle));
    }
}

QString MainWindow::localizedText(const QString &zh, const QString &en) const
{
    return (m_currentLanguage == SettingsDialog::Language::TraditionalChinese) ? zh : en;
}

QString MainWindow::extractImagePathFromMimeData(const QMimeData *mimeData) const
{
    if (!mimeData || !mimeData->hasUrls()) {
        return QString();
    }

    // 取得 Qt 目前支援的所有影像副檔名（png, jpg, jpeg, bmp, tif, webp 等）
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

void MainWindow::setDropHighlightActive(bool active)
{
    // 1. 切換外層 mainWorkspaceFrame 的動態屬性並重新套用樣式表，讓圓角外框同步亮起
    ui->mainWorkspaceFrame->setProperty("dragActive", active);
    ui->mainWorkspaceFrame->style()->unpolish(ui->mainWorkspaceFrame);
    ui->mainWorkspaceFrame->style()->polish(ui->mainWorkspaceFrame);
    ui->mainWorkspaceFrame->update();

    // 2. 顯示或隱藏覆蓋於影像工作區上方的「拖曳加入圖片」醒目遮罩
    if (!m_dropOverlayLabel) {
        return;
    }

    if (active) {
        m_dropOverlayLabel->setGeometry(ui->imageScrollArea->rect());
        m_dropOverlayLabel->raise();
        m_dropOverlayLabel->show();
    } else {
        m_dropOverlayLabel->hide();
    }
}

bool MainWindow::addImageLayerFromPath(const QString &filePath)
{
    if (filePath.isEmpty()) {
        return false;
    }

    QImage loadedImage(filePath);
    if (loadedImage.isNull()) {
        QMessageBox::warning(
            this,
            localizedText(QStringLiteral("載入失敗"), QStringLiteral("Load Failed")),
            localizedText(
                QStringLiteral("無法載入影像檔案：\n%1"),
                QStringLiteral("Failed to load image file:\n%1")).arg(filePath)
            );
        return false;
    }

    if (!m_layers.isEmpty()) {
        pushUndoSnapshot();
    } else {
        m_canvasBackgroundColor = Qt::transparent;
        m_undoStack.clear();
    }
    m_redoStack.clear();

    const bool hadImageBefore = !m_currentImage.isNull();
    if (!hadImageBefore) {
        m_originalImage = loadedImage;
        m_currentFilePath = filePath;
        updateWindowTitle();
    }

    const int nextNum = nextDefaultLayerNumber();
    LayerItem newLayer;
    newLayer.name = formatDefaultLayerName(nextNum);
    newLayer.image = loadedImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    newLayer.visible = true;
    newLayer.opacity = 1.0;
    newLayer.isBackground = false;
    newLayer.isCustomName = false;
    m_layers.append(newLayer);

    m_activeLayerIndex = m_layers.size() - 1;
    renumberDefaultLayerNames();

    composeAndRefresh();
    rebuildLayerListUI();

    // 僅以拖曳或開啟檔案加入的圖片大小重新計算顯示比例與縮放
    m_baseScale = calculateFitScale();
    if (!hadImageBefore) {
        resetZoom();
    }
    updateImageDisplay(true);
    updateActionStates();

    const QFileInfo info(filePath);
    ui->statusbar->showMessage(
        localizedText(
            QStringLiteral("已新增圖片圖層「%1」（%2, %3 x %4）"),
            QStringLiteral("Added image layer \"%1\" (%2, %3 x %4)"))
            .arg(m_layers.last().name, info.fileName())
            .arg(loadedImage.width())
            .arg(loadedImage.height()),
        5000
        );
    return true;
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    // 僅在偵測到支援的本機圖片檔案時接受拖曳並啟動醒目效果；非圖片檔案直接忽略
    if (!extractImagePathFromMimeData(event->mimeData()).isEmpty()) {
        event->acceptProposedAction();
        setDropHighlightActive(true);
    } else {
        event->ignore();
    }
}

void MainWindow::dragMoveEvent(QDragMoveEvent *event)
{
    if (!extractImagePathFromMimeData(event->mimeData()).isEmpty()) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    setDropHighlightActive(false);
    event->accept();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    setDropHighlightActive(false);

    const QString imagePath = extractImagePathFromMimeData(event->mimeData());
    if (!imagePath.isEmpty()) {
        // 拖曳檔案與開啟檔案按鈕效果一致，皆新增圖片圖層
        addImageLayerFromPath(imagePath);
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void MainWindow::onOpenSettings()
{
    SettingsDialog dialog(m_currentLanguage, this);
    if (dialog.exec() == QDialog::Accepted) {
        applyLanguage(dialog.selectedLanguage());
        ui->statusbar->showMessage(
            localizedText(QStringLiteral("已套用設定"), QStringLiteral("Settings applied")),
            3000);
    }
}

void MainWindow::onSidebarModeChanged(int modeIndex)
{
    if (modeIndex >= 0 && modeIndex < ui->sidebarStackedWidget->count()) {
        ui->sidebarStackedWidget->setCurrentIndex(modeIndex);
    }
}

void MainWindow::onAddLayerClicked()
{
    const int nextNum = nextDefaultLayerNumber();
    const QString defaultName = formatDefaultLayerName(nextNum);

    bool ok = false;
    const QString inputName = QInputDialog::getText(
        this,
        localizedText(QStringLiteral("新增圖層"), QStringLiteral("Add Layer")),
        localizedText(QStringLiteral("請輸入圖層名稱："), QStringLiteral("Enter layer name:")),
        QLineEdit::Normal,
        defaultName,
        &ok
        );

    if (!ok) {
        return;
    }

    const QString trimmed = inputName.trimmed();
    const QString finalName = trimmed.isEmpty() ? defaultName : trimmed;
    const bool isCustom = (finalName != defaultName);

    if (!m_layers.isEmpty()) {
        pushUndoSnapshot();
    } else {
        m_canvasBackgroundColor = Qt::transparent;
        m_undoStack.clear();
    }
    m_redoStack.clear();

    // 按鈕新增的透明圖層不附帶固定像素尺寸，避免影響圖片大小、縮放與顯示比例
    LayerItem newLayer;
    newLayer.name = finalName;
    newLayer.image = QImage();
    newLayer.visible = true;
    newLayer.opacity = 1.0;
    newLayer.isBackground = false;
    newLayer.isCustomName = isCustom;
    m_layers.append(newLayer);

    m_activeLayerIndex = m_layers.size() - 1;
    renumberDefaultLayerNames();
    rebuildLayerListUI();
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已新增圖層：%1"), QStringLiteral("Added layer: %1"))
            .arg(m_layers.last().name),
        3000);
}

void MainWindow::onRenameLayerClicked(const QUuid &layerId)
{
    const int index = findLayerIndexById(layerId);
    if (index < 0 || index >= m_layers.size()) {
        return;
    }

    const QString currentName = m_layers.at(index).name;
    bool ok = false;
    const QString newName = QInputDialog::getText(
        this,
        localizedText(QStringLiteral("修改圖層名稱"), QStringLiteral("Rename Layer")),
        localizedText(QStringLiteral("請輸入新的圖層名稱："), QStringLiteral("Enter new layer name:")),
        QLineEdit::Normal,
        currentName,
        &ok
        );

    if (!ok) {
        return;
    }

    const QString trimmed = newName.trimmed();
    if (trimmed.isEmpty() || trimmed == currentName) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_layers[index].name = trimmed;
    m_layers[index].isCustomName = true;
    rebuildLayerListUI();
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已將圖層重新命名為：%1"), QStringLiteral("Renamed layer to: %1"))
            .arg(trimmed),
        3000);
}

void MainWindow::onDeleteLayerClicked(const QUuid &layerId)
{
    const int index = findLayerIndexById(layerId);
    if (index < 0 || index >= m_layers.size()) {
        return;
    }

    const QString targetName = m_layers.at(index).name;
    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        localizedText(QStringLiteral("確認移除圖層"), QStringLiteral("Confirm Layer Removal")),
        localizedText(
            QStringLiteral("確定要移除圖層「%1」嗎？"),
            QStringLiteral("Are you sure you want to remove layer \"%1\"?")).arg(targetName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (reply != QMessageBox::Yes) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_layers.removeAt(index);
    if (m_layers.isEmpty()) {
        m_activeLayerIndex = -1;
    } else if (m_activeLayerIndex >= m_layers.size()) {
        m_activeLayerIndex = m_layers.size() - 1;
    } else if (m_activeLayerIndex > index) {
        --m_activeLayerIndex;
    }

    renumberDefaultLayerNames();
    composeAndRefresh();
    rebuildLayerListUI();

    if (m_currentPixmap.isNull()) {
        ui->imageLabel->setPixmap(QPixmap());
        ui->imageLabel->setText(localizedText(
            QStringLiteral("影像工作區（請透過 檔案 -> 開啟 或直接拖曳圖片至此）"),
            QStringLiteral("Image Workspace (Open via File -> Open or drag & drop an image here)")));
        m_displayedImageSize = QSize();
        updateNavigatorPreview(true);
    } else {
        m_baseScale = calculateFitScale();
        updateImageDisplay(true);
    }
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已移除圖層：%1"), QStringLiteral("Removed layer: %1"))
            .arg(targetName),
        3000);
}

void MainWindow::onLayerSelected(const QUuid &layerId)
{
    const int index = findLayerIndexById(layerId);
    if (index < 0 || index == m_activeLayerIndex) {
        return;
    }

    m_activeLayerIndex = index;
    rebuildLayerListUI();
}

QString MainWindow::formatDefaultLayerName(int number) const
{
    return localizedText(QStringLiteral("圖層%1"), QStringLiteral("Layer %1")).arg(number);
}

int MainWindow::nextDefaultLayerNumber() const
{
    int count = 0;
    for (const LayerItem &layer : std::as_const(m_layers)) {
        if (!layer.isBackground) {
            ++count;
        }
    }
    return count + 1;
}

void MainWindow::renumberDefaultLayerNames()
{
    int number = 1;
    for (LayerItem &layer : m_layers) {
        if (layer.isBackground) {
            if (!layer.isCustomName) {
                layer.name = localizedText(QStringLiteral("背景"), QStringLiteral("Background"));
            }
            continue;
        }

        if (!layer.isCustomName) {
            layer.name = formatDefaultLayerName(number);
        }
        ++number;
    }
}

void MainWindow::composeAndRefresh()
{
    if (m_layers.isEmpty()) {
        m_currentImage = QImage();
        m_currentPixmap = QPixmap();
        refreshNavigatorSourcePixmap();
        return;
    }

    // 取所有非空白圖層中的最大聯集尺寸，空白透明圖層不影響圖片大小
    QSize canvasSize;
    for (const LayerItem &layer : std::as_const(m_layers)) {
        if (!layer.image.isNull()) {
            canvasSize = canvasSize.isValid()
            ? canvasSize.expandedTo(layer.image.size())
            : layer.image.size();
        }
    }

    if (!canvasSize.isValid() || canvasSize.isEmpty()) {
        m_currentImage = QImage();
        m_currentPixmap = QPixmap();
        refreshNavigatorSourcePixmap();
        return;
    }

    QImage composed(canvasSize, QImage::Format_ARGB32_Premultiplied);
    composed.fill(m_canvasBackgroundColor);

    QPainter painter(&composed);
    // 由低到高依序繪製每個可見圖層
    for (const LayerItem &layer : std::as_const(m_layers)) {
        if (!layer.visible || layer.image.isNull() || layer.opacity <= 0.0) {
            continue;
        }
        painter.setOpacity(qBound(0.0, layer.opacity, 1.0));
        painter.drawImage(0, 0, layer.image);
    }
    painter.end();

    m_currentImage = composed;
    m_currentPixmap = QPixmap::fromImage(m_currentImage);
    refreshNavigatorSourcePixmap();
}

void MainWindow::rebuildLayerListUI()
{
    if (!ui || !ui->layerListLayout) {
        return;
    }

    // 清除除了末端垂直 Spacer 以外的所有舊圖層項目
    for (int i = ui->layerListLayout->count() - 1; i >= 0; --i) {
        QLayoutItem *item = ui->layerListLayout->itemAt(i);
        if (!item) {
            continue;
        }
        if (QWidget *w = item->widget()) {
            ui->layerListLayout->takeAt(i);
            w->deleteLater();
        }
    }

    const int insertPos = qMax(0, ui->layerListLayout->count() - 1);

    if (m_layers.isEmpty()) {
        auto *emptyLabel = new QLabel(
            localizedText(QStringLiteral("尚無圖層"), QStringLiteral("No Layers")),
            ui->layerScrollContents);
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet(QStringLiteral("color: #777777; font-size: 12px; padding: 12px 4px; background: transparent;"));
        ui->layerListLayout->insertWidget(insertPos, emptyLabel);
        return;
    }

    const QIcon pencilIcon = createPencilIcon();
    const QIcon trashIcon = createTrashIcon();

    // 依高到低由上至下排列（最高層顯示在最上方，底層/背景在最下方）
    for (int i = m_layers.size() - 1; i >= 0; --i) {
        const LayerItem &layer = m_layers.at(i);
        const bool isActive = (i == m_activeLayerIndex);

        auto *rowFrame = new QFrame(ui->layerScrollContents);
        rowFrame->setFrameShape(QFrame::NoFrame);
        rowFrame->setStyleSheet(isActive
                                    ? QStringLiteral(
                                          "QFrame {"
                                          "    background-color: #4a4a50;"
                                          "    border: 1px solid #85858f;"
                                          "    border-radius: 5px;"
                                          "}")
                                    : QStringLiteral(
                                          "QFrame {"
                                          "    background-color: #2d2d30;"
                                          "    border: 1px solid #3c3c3c;"
                                          "    border-radius: 5px;"
                                          "}"
                                          "QFrame:hover {"
                                          "    background-color: #3a3a3d;"
                                          "}"));

        auto *rowLayout = new QHBoxLayout(rowFrame);
        rowLayout->setContentsMargins(6, 3, 4, 3);
        rowLayout->setSpacing(2);

        auto *selectBtn = new QPushButton(layer.name, rowFrame);
        selectBtn->setFlat(true);
        selectBtn->setCursor(Qt::PointingHandCursor);
        selectBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        selectBtn->setStyleSheet(isActive
                                     ? QStringLiteral("QPushButton { text-align: left; color: #ffffff; font-weight: bold; border: none; background: transparent; padding: 3px 2px; }")
                                     : QStringLiteral("QPushButton { text-align: left; color: #d4d4d4; border: none; background: transparent; padding: 3px 2px; }"));

        auto *renameBtn = new QToolButton(rowFrame);
        renameBtn->setIcon(pencilIcon);
        renameBtn->setIconSize(QSize(14, 14));
        renameBtn->setFixedSize(22, 22);
        renameBtn->setAutoRaise(true);
        renameBtn->setCursor(Qt::PointingHandCursor);
        renameBtn->setToolTip(localizedText(QStringLiteral("修改圖層名稱"), QStringLiteral("Rename Layer")));
        renameBtn->setStyleSheet(QStringLiteral(
            "QToolButton { border: none; border-radius: 4px; background: transparent; }"
            "QToolButton:hover { background-color: rgba(255, 255, 255, 35); }"));

        auto *deleteBtn = new QToolButton(rowFrame);
        deleteBtn->setIcon(trashIcon);
        deleteBtn->setIconSize(QSize(14, 14));
        deleteBtn->setFixedSize(22, 22);
        deleteBtn->setAutoRaise(true);
        deleteBtn->setCursor(Qt::PointingHandCursor);
        deleteBtn->setToolTip(localizedText(QStringLiteral("移除圖層"), QStringLiteral("Remove Layer")));
        deleteBtn->setStyleSheet(QStringLiteral(
            "QToolButton { border: none; border-radius: 4px; background: transparent; }"
            "QToolButton:hover { background-color: rgba(255, 69, 58, 45); }"));

        const QUuid layerId = layer.id;
        connect(selectBtn, &QPushButton::clicked, this, [this, layerId]() {
            onLayerSelected(layerId);
        });
        connect(renameBtn, &QToolButton::clicked, this, [this, layerId]() {
            onRenameLayerClicked(layerId);
        });
        connect(deleteBtn, &QToolButton::clicked, this, [this, layerId]() {
            onDeleteLayerClicked(layerId);
        });

        rowLayout->addWidget(selectBtn);
        rowLayout->addWidget(renameBtn);
        rowLayout->addWidget(deleteBtn);

        ui->layerListLayout->insertWidget(ui->layerListLayout->count() - 1, rowFrame);
    }
}

void MainWindow::pushUndoSnapshot()
{
    CanvasSnapshot snapshot;
    snapshot.layers = m_layers;
    snapshot.activeLayerIndex = m_activeLayerIndex;
    snapshot.backgroundColor = m_canvasBackgroundColor;
    m_undoStack.push(snapshot);
}

void MainWindow::restoreSnapshot(const CanvasSnapshot &snapshot)
{
    m_layers = snapshot.layers;
    m_activeLayerIndex = snapshot.activeLayerIndex;
    m_canvasBackgroundColor = snapshot.backgroundColor;

    renumberDefaultLayerNames();
    composeAndRefresh();
    rebuildLayerListUI();

    if (m_currentPixmap.isNull()) {
        ui->imageLabel->setPixmap(QPixmap());
        ui->imageLabel->setText(localizedText(
            QStringLiteral("影像工作區（請透過 檔案 -> 開啟 或直接拖曳圖片至此）"),
            QStringLiteral("Image Workspace (Open via File -> Open or drag & drop an image here)")));
        m_displayedImageSize = QSize();
        updateNavigatorPreview(true);
    } else {
        m_baseScale = calculateFitScale();
        updateImageDisplay(true);
    }
    updateActionStates();
}

int MainWindow::findLayerIndexById(const QUuid &layerId) const
{
    for (int i = 0; i < m_layers.size(); ++i) {
        if (m_layers.at(i).id == layerId) {
            return i;
        }
    }
    return -1;
}

int MainWindow::targetSidebarWidth() const
{
    const int fifthWidth = ui->centralwidget->width() / 5;
    const int railWidth = ui->sidebarToggleRail->width();
    return qMax(0, fifthWidth - railWidth);
}

double MainWindow::calculateFitScale() const
{
    if (m_currentPixmap.isNull() || m_currentPixmap.width() <= 0 || m_currentPixmap.height() <= 0) {
        return 1.0;
    }

    const QSize areaSize = ui->imageScrollArea->contentsRect().size();
    const QMargins margins = ui->workspaceLayout->contentsMargins();

    const int availableWidth = qMax(1, areaSize.width() - margins.left() - margins.right() - 4);
    const int availableHeight = qMax(1, areaSize.height() - margins.top() - margins.bottom() - 4);

    const double scaleX = static_cast<double>(availableWidth) / m_currentPixmap.width();
    const double scaleY = static_cast<double>(availableHeight) / m_currentPixmap.height();
    return qMin(scaleX, scaleY);
}

bool MainWindow::canScrollWorkspace() const
{
    return ui->imageScrollArea->horizontalScrollBar()->maximum() > 0 ||
           ui->imageScrollArea->verticalScrollBar()->maximum() > 0;
}

void MainWindow::onToggleSidebar()
{
    m_isSidebarOpen = !m_isSidebarOpen;

    const int currentWidth = ui->rightSidebarWidget->isVisible()
                                 ? ui->rightSidebarWidget->width()
                                 : 0;
    const int endWidth = m_isSidebarOpen ? targetSidebarWidth() : 0;

    if (m_isSidebarOpen) {
        ui->rightSidebarWidget->setFixedWidth(currentWidth);
        ui->rightSidebarWidget->setVisible(true);
    }

    m_sidebarAnimation->stop();
    m_sidebarAnimation->setStartValue(currentWidth);
    m_sidebarAnimation->setEndValue(endWidth);
    m_sidebarAnimation->start();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    if (m_isSidebarOpen && m_sidebarAnimation &&
        m_sidebarAnimation->state() != QAbstractAnimation::Running) {
        ui->rightSidebarWidget->setFixedWidth(targetSidebarWidth());
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // 【攔截 1】影像工作區尺寸變動：同步調整拖曳遮罩大小並動態重算 100% 最佳比例
    if (watched == ui->imageScrollArea && event->type() == QEvent::Resize) {
        if (m_dropOverlayLabel) {
            m_dropOverlayLabel->setGeometry(ui->imageScrollArea->rect());
        }
        if (!m_currentPixmap.isNull()) {
            m_baseScale = calculateFitScale();
            const bool isAnimating = m_sidebarAnimation &&
                                     m_sidebarAnimation->state() == QAbstractAnimation::Running;
            updateImageDisplay(!isAnimating);
        }
        return false;
    }

    // 【攔截 2】右側導覽預覽縮圖的尺寸變更與滑鼠點擊／拖曳紅框互動
    if (watched == ui->navigatorPreviewLabel) {
        if (event->type() == QEvent::Resize) {
            if (!m_currentPixmap.isNull()) {
                const bool isAnimating = m_sidebarAnimation &&
                                         m_sidebarAnimation->state() == QAbstractAnimation::Running;
                scheduleNavigatorUpdate(!isAnimating);
            }
            return false;
        }

        if (event->type() == QEvent::Leave) {
            if (!m_isDraggingNavigator) {
                ui->navigatorPreviewLabel->unsetCursor();
            }
            return false;
        }

        if (event->type() == QEvent::MouseButtonPress ||
            event->type() == QEvent::MouseMove ||
            event->type() == QEvent::MouseButtonRelease) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const QPointF localPos = mouseEvent->position();
#else
            const QPointF localPos = mouseEvent->localPos();
#endif
            const QPointF canvasPos = localPos - QPointF(ui->navigatorPreviewLabel->contentsRect().topLeft());

            if (event->type() == QEvent::MouseButtonPress && mouseEvent->button() == Qt::LeftButton) {
                if (!m_navigatorSourcePixmap.isNull() && m_navScale > 0.0 && canScrollWorkspace()) {
                    QScrollBar *hBar = ui->imageScrollArea->horizontalScrollBar();
                    QScrollBar *vBar = ui->imageScrollArea->verticalScrollBar();

                    if (!m_navMappedViewportRect.adjusted(-4.0, -4.0, 4.0, 4.0).contains(canvasPos)) {
                        const double contentX = m_navUnionRect.left() + (canvasPos.x() - m_navOrigin.x()) / m_navScale;
                        const double contentY = m_navUnionRect.top() + (canvasPos.y() - m_navOrigin.y()) / m_navScale;

                        const int targetH = hBar->value() + qRound(contentX - m_navViewportContentRect.center().x());
                        const int targetV = vBar->value() + qRound(contentY - m_navViewportContentRect.center().y());
                        hBar->setValue(targetH);
                        vBar->setValue(targetV);
                    }

                    m_isDraggingNavigator = true;
                    m_navDragStartPos = canvasPos;
                    m_navDragStartScroll = QPoint(hBar->value(), vBar->value());
                    m_navDragScale = m_navScale;
                    ui->navigatorPreviewLabel->setCursor(Qt::ClosedHandCursor);
                    mouseEvent->accept();
                    return true;
                }
            } else if (event->type() == QEvent::MouseMove) {
                if (m_isDraggingNavigator && (mouseEvent->buttons() & Qt::LeftButton)) {
                    if (m_navDragScale > 0.0) {
                        const QPointF deltaCanvas = canvasPos - m_navDragStartPos;
                        QScrollBar *hBar = ui->imageScrollArea->horizontalScrollBar();
                        QScrollBar *vBar = ui->imageScrollArea->verticalScrollBar();

                        hBar->setValue(m_navDragStartScroll.x() + qRound(deltaCanvas.x() / m_navDragScale));
                        vBar->setValue(m_navDragStartScroll.y() + qRound(deltaCanvas.y() / m_navDragScale));
                    }
                    mouseEvent->accept();
                    return true;
                }
                updateNavigatorCursor(canvasPos);
                return false;
            } else if (event->type() == QEvent::MouseButtonRelease && mouseEvent->button() == Qt::LeftButton) {
                if (m_isDraggingNavigator) {
                    m_isDraggingNavigator = false;
                    updateNavigatorCursor(canvasPos);
                    updateNavigatorPreview(true);
                    mouseEvent->accept();
                    return true;
                }
            }
        }
    }

    // 【攔截 3】在影像工作區按住 Ctrl + 滑鼠滾輪進行縮放
    if (watched == ui->imageScrollArea->viewport() && event->type() == QEvent::Wheel) {
        auto *wheelEvent = static_cast<QWheelEvent *>(event);
        if (wheelEvent->modifiers().testFlag(Qt::ControlModifier)) {
            if (!m_currentPixmap.isNull()) {
                const int angleY = wheelEvent->angleDelta().y();
                if (angleY != 0) {
                    int steps = angleY / 120;
                    if (steps == 0) {
                        steps = (angleY > 0) ? 1 : -1;
                    }
                    const int newValue = ui->zoomSlider->value() + steps * ui->zoomSlider->singleStep();
                    ui->zoomSlider->setValue(newValue);
                }
            }
            wheelEvent->accept();
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::onOpenImage()
{
    const QString startDir = m_currentFilePath.isEmpty()
    ? QDir::homePath()
    : QFileInfo(m_currentFilePath).absolutePath();

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        localizedText(QStringLiteral("開啟影像"), QStringLiteral("Open Image")),
        startDir,
        localizedText(
            QStringLiteral("影像檔案 (*.png *.jpg *.jpeg *.bmp *.tif *.tiff);;所有檔案 (*.*)"),
            QStringLiteral("Image Files (*.png *.jpg *.jpeg *.bmp *.tif *.tiff);;All Files (*.*)"))
        );

    if (!filePath.isEmpty()) {
        // 開啟檔案按鈕與拖曳檔案效果一致，皆新增圖片圖層
        addImageLayerFromPath(filePath);
    }
}

void MainWindow::onSaveImage()
{
    if (m_currentImage.isNull()) {
        return;
    }

    if (m_currentFilePath.isEmpty()) {
        onSaveImageAs();
        return;
    }

    saveImageToPath(m_currentFilePath);
}

void MainWindow::onSaveImageAs()
{
    if (m_currentImage.isNull()) {
        return;
    }

    const QString defaultPath = m_currentFilePath.isEmpty()
                                    ? QDir::homePath() + "/untitled.png"
                                    : m_currentFilePath;

    const QString filePath = QFileDialog::getSaveFileName(
        this,
        localizedText(QStringLiteral("另存影像"), QStringLiteral("Save Image As")),
        defaultPath,
        QStringLiteral("PNG Image (*.png);;JPEG Image (*.jpg *.jpeg);;BMP Image (*.bmp)")
        );

    if (filePath.isEmpty()) {
        return;
    }

    if (saveImageToPath(filePath)) {
        m_currentFilePath = filePath;
        updateWindowTitle();
    }
}

bool MainWindow::saveImageToPath(const QString &filePath)
{
    if (!m_currentImage.save(filePath)) {
        QMessageBox::warning(
            this,
            localizedText(QStringLiteral("儲存失敗"), QStringLiteral("Save Failed")),
            localizedText(
                QStringLiteral("無法儲存影像至：\n%1"),
                QStringLiteral("Failed to save image to:\n%1")).arg(filePath)
            );
        return false;
    }

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已儲存：%1"), QStringLiteral("Saved: %1"))
            .arg(QFileInfo(filePath).fileName()),
        5000
        );
    return true;
}

void MainWindow::onResetImage()
{
    if (m_originalImage.isNull()) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_layers.clear();
    LayerItem firstLayer;
    firstLayer.name = formatDefaultLayerName(1);
    firstLayer.image = m_originalImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    firstLayer.visible = true;
    firstLayer.opacity = 1.0;
    firstLayer.isBackground = false;
    firstLayer.isCustomName = false;
    m_layers.append(firstLayer);

    m_activeLayerIndex = 0;
    m_canvasBackgroundColor = Qt::transparent;

    composeAndRefresh();
    rebuildLayerListUI();
    m_baseScale = calculateFitScale();
    resetZoom();
    updateImageDisplay(true);
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(
            QStringLiteral("已還原為原始影像與最佳顯示比例 (100%)"),
            QStringLiteral("Restored original image and fit zoom (100%)")),
        3000
        );
}

void MainWindow::onUndo()
{
    if (m_undoStack.isEmpty()) {
        return;
    }

    CanvasSnapshot currentSnapshot;
    currentSnapshot.layers = m_layers;
    currentSnapshot.activeLayerIndex = m_activeLayerIndex;
    currentSnapshot.backgroundColor = m_canvasBackgroundColor;
    m_redoStack.push(currentSnapshot);

    restoreSnapshot(m_undoStack.pop());
    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已復原操作"), QStringLiteral("Undone")),
        3000
        );
}

void MainWindow::onRedo()
{
    if (m_redoStack.isEmpty()) {
        return;
    }

    CanvasSnapshot currentSnapshot;
    currentSnapshot.layers = m_layers;
    currentSnapshot.activeLayerIndex = m_activeLayerIndex;
    currentSnapshot.backgroundColor = m_canvasBackgroundColor;
    m_undoStack.push(currentSnapshot);

    restoreSnapshot(m_redoStack.pop());
    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已重做操作"), QStringLiteral("Redone")),
        3000
        );
}

void MainWindow::onZoomSliderChanged(int value)
{
    m_zoomFactor = value / 100.0;
    ui->zoomPercentLabel->setText(QStringLiteral("%1%").arg(value));
    updateImageDisplay(true);
}

void MainWindow::onResetZoom()
{
    if (m_currentPixmap.isNull()) {
        return;
    }

    m_baseScale = calculateFitScale();
    resetZoom();
    updateImageDisplay(true);
    ui->statusbar->showMessage(
        localizedText(QStringLiteral("縮放比例已重置為 100%"), QStringLiteral("Zoom reset to 100%")),
        3000
        );
}

void MainWindow::applyProcessedImage(const QImage &newImage)
{
    if (newImage.isNull()) {
        return;
    }

    if (!m_layers.isEmpty()) {
        pushUndoSnapshot();
    }
    m_redoStack.clear();

    const QImage converted = newImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (m_layers.isEmpty()) {
        LayerItem firstLayer;
        firstLayer.name = formatDefaultLayerName(1);
        firstLayer.image = converted;
        firstLayer.visible = true;
        firstLayer.opacity = 1.0;
        firstLayer.isBackground = false;
        firstLayer.isCustomName = false;
        m_layers.append(firstLayer);
        m_activeLayerIndex = 0;
    } else {
        const int targetIndex = (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size())
        ? m_activeLayerIndex
        : (m_layers.size() - 1);
        m_layers[targetIndex].image = converted;
    }

    composeAndRefresh();
    rebuildLayerListUI();
    m_baseScale = calculateFitScale();

    updateImageDisplay(true);
    updateActionStates();
}

void MainWindow::resetZoom()
{
    m_zoomFactor = 1.0;
    const QSignalBlocker blocker(ui->zoomSlider);
    ui->zoomSlider->setValue(100);
    ui->zoomPercentLabel->setText(QStringLiteral("100%"));
}

void MainWindow::updateImageDisplay(bool smooth)
{
    if (m_currentPixmap.isNull()) {
        return;
    }

    ui->imageLabel->setText(QString());

    const double effectiveScale = m_baseScale * m_zoomFactor;
    const int targetWidth = qMax(1, qRound(m_currentPixmap.width() * effectiveScale));
    const int targetHeight = qMax(1, qRound(m_currentPixmap.height() * effectiveScale));

    const QPixmap scaledPixmap = m_currentPixmap.scaled(
        targetWidth,
        targetHeight,
        Qt::KeepAspectRatio,
        smooth ? Qt::SmoothTransformation : Qt::FastTransformation
        );
    m_displayedImageSize = scaledPixmap.size();
    ui->imageLabel->setPixmap(scaledPixmap);

    scheduleNavigatorUpdate(smooth);
}

void MainWindow::refreshNavigatorSourcePixmap()
{
    if (m_currentPixmap.isNull()) {
        m_navigatorSourcePixmap = QPixmap();
        return;
    }

    if (m_currentPixmap.width() > 512 || m_currentPixmap.height() > 512) {
        m_navigatorSourcePixmap = m_currentPixmap.scaled(
            512,
            512,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
    } else {
        m_navigatorSourcePixmap = m_currentPixmap;
    }
}

void MainWindow::scheduleNavigatorUpdate(bool smooth)
{
    m_navigatorSmoothPending = m_navigatorSmoothPending || smooth;
    if (m_navigatorUpdatePending) {
        return;
    }

    m_navigatorUpdatePending = true;
    QTimer::singleShot(0, this, [this]() {
        m_navigatorUpdatePending = false;
        const bool useSmooth = m_navigatorSmoothPending;
        m_navigatorSmoothPending = false;
        updateNavigatorPreview(useSmooth);
    });
}

void MainWindow::updateNavigatorCursor(const QPointF &canvasPos)
{
    if (m_navigatorSourcePixmap.isNull() || m_navScale <= 0.0 || !canScrollWorkspace()) {
        ui->navigatorPreviewLabel->unsetCursor();
        return;
    }

    if (m_navMappedViewportRect.adjusted(-4.0, -4.0, 4.0, 4.0).contains(canvasPos)) {
        ui->navigatorPreviewLabel->setCursor(Qt::OpenHandCursor);
    } else {
        ui->navigatorPreviewLabel->setCursor(Qt::PointingHandCursor);
    }
}

void MainWindow::updateNavigatorPreview(bool smooth)
{
    if (m_navigatorSourcePixmap.isNull() || m_displayedImageSize.isEmpty()) {
        m_navScale = 0.0;
        m_navMappedViewportRect = QRectF();
        m_isDraggingNavigator = false;
        ui->navigatorPreviewLabel->unsetCursor();
        ui->navigatorPreviewLabel->setPixmap(QPixmap());
        ui->navigatorPreviewLabel->setText(localizedText(
            QStringLiteral("尚無影像"),
            QStringLiteral("No Image")));
        return;
    }

    if (!ui->rightSidebarWidget->isVisible()) {
        return;
    }

    const QSize canvasSize = ui->navigatorPreviewLabel->contentsRect().size();
    if (canvasSize.width() <= 16 || canvasSize.height() <= 16) {
        return;
    }

    QWidget *viewport = ui->imageScrollArea->viewport();
    QWidget *contents = ui->scrollAreaWidgetContents;
    if (!viewport || !contents || viewport->width() <= 0 || viewport->height() <= 0) {
        return;
    }

    const QPoint viewportTopLeft = contents->mapFrom(viewport, QPoint(0, 0));
    const QRectF viewportRect(
        viewportTopLeft.x(),
        viewportTopLeft.y(),
        viewport->width(),
        viewport->height()
        );

    const QPoint labelTopLeft = ui->imageLabel->mapTo(contents, QPoint(0, 0));
    const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
    const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;

    const QRectF imageRect(
        labelTopLeft.x() + pixmapOffsetX,
        labelTopLeft.y() + pixmapOffsetY,
        m_displayedImageSize.width(),
        m_displayedImageSize.height()
        );

    const QRectF unionRect = imageRect.united(viewportRect);
    if (unionRect.width() <= 0.0 || unionRect.height() <= 0.0) {
        return;
    }

    const qreal dpr = ui->navigatorPreviewLabel->devicePixelRatioF();
    QPixmap canvas(
        qMax(1, qRound(canvasSize.width() * dpr)),
        qMax(1, qRound(canvasSize.height() * dpr))
        );
    canvas.setDevicePixelRatio(dpr);
    canvas.fill(Qt::transparent);

    const double padding = 6.0;
    const QRectF innerRect(
        padding,
        padding,
        qMax(1.0, canvasSize.width() - padding * 2.0),
        qMax(1.0, canvasSize.height() - padding * 2.0)
        );

    const double scale = qMin(
        innerRect.width() / unionRect.width(),
        innerRect.height() / unionRect.height()
        );

    const double originX = innerRect.left() + (innerRect.width() - unionRect.width() * scale) / 2.0;
    const double originY = innerRect.top() + (innerRect.height() - unionRect.height() * scale) / 2.0;

    auto mapToCanvas = [&](const QRectF &rect) -> QRectF {
        return QRectF(
            originX + (rect.left() - unionRect.left()) * scale,
            originY + (rect.top() - unionRect.top()) * scale,
            rect.width() * scale,
            rect.height() * scale
            );
    };

    const QRectF mappedImageRect = mapToCanvas(imageRect);
    const QRectF mappedViewportRect = mapToCanvas(viewportRect);

    m_navUnionRect = unionRect;
    m_navViewportContentRect = viewportRect;
    m_navMappedViewportRect = mappedViewportRect;
    m_navOrigin = QPointF(originX, originY);
    m_navScale = scale;

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, smooth);

    painter.drawPixmap(
        mappedImageRect,
        m_navigatorSourcePixmap,
        QRectF(m_navigatorSourcePixmap.rect())
        );

    QPen redPen(QColor(255, 59, 48));
    redPen.setWidthF(2.0);
    redPen.setJoinStyle(Qt::MiterJoin);
    painter.setPen(redPen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(mappedViewportRect);

    ui->navigatorPreviewLabel->setText(QString());
    ui->navigatorPreviewLabel->setPixmap(canvas);
}

void MainWindow::updateActionStates()
{
    const bool hasImage = !m_currentImage.isNull();
    ui->actionSave->setEnabled(hasImage);
    ui->actionSaveAs->setEnabled(hasImage);
    ui->actionReset->setEnabled(hasImage);
    ui->actionUndo->setEnabled(!m_undoStack.isEmpty());
    ui->actionRedo->setEnabled(!m_redoStack.isEmpty());
    ui->zoomSlider->setEnabled(hasImage);
    ui->resetZoomButton->setEnabled(hasImage);
    ui->addLayerButton->setEnabled(true);
}