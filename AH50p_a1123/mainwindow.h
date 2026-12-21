#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "backgrounddialog.h"
#include "settingsdialog.h"

#include <QButtonGroup>
#include <QColor>
#include <QDoubleSpinBox>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFrame>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QList>
#include <QMainWindow>
#include <QMimeData>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QPropertyAnimation>
#include <QRect>
#include <QRectF>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSize>
#include <QSlider>
#include <QStack>
#include <QString>
#include <QToolButton>
#include <QUuid>
#include <QVariantAnimation>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class RotateGuideOverlay;
class ElementPivotWidget;
class WorkspacePivotOverlay;
class ElementCropOverlay;

/**
 * @brief 單一圖層資料結構
 *
 * 索引 0 為最底層，索引越大代表圖層層級越高。
 */
struct LayerItem
{
    QUuid id = QUuid::createUuid();                  ///< 圖層唯一識別碼，供 UI 列表與操作對應
    QString name;                                    ///< 圖層顯示名稱
    QImage image;                                    ///< 圖層影像內容（裁減後結果；空白透明圖層可為 null）
    QImage sourceImage;                              ///< 圖層原始完整影像（非破壞性裁減用）
    QRect cropRect;                                  ///< 目前相對於 sourceImage 的裁減區域
    bool visible = true;                             ///< 圖層是否開啟檢視（false 時隱藏且不可選取編輯）
    double opacity = 1.0;                            ///< 圖層不透明度（0.0 - 1.0）
    bool isBackground = false;                       ///< 是否為背景圖層
    bool isCustomName = false;                       ///< 是否為使用者自訂名稱
    QPointF offset = QPointF(0.0, 0.0);              ///< 圖層於畫布座標系中的位移位置
    double rotation = 0.0;                           ///< 圖層旋轉角度（度）
    double rotationBase = 0.0;                       ///< 旋轉基準角度（度）
    QPointF pivotNormalized = QPointF(0.5, 0.5);     ///< 編輯軸心（標準化座標 0.0~1.0）
};

/**
 * @brief 畫布歷史快照結構（供 Undo / Redo 儲存完整圖層與背景狀態）
 */
struct CanvasSnapshot
{
    QList<LayerItem> layers;                         ///< 所有圖層清單（低到高）
    int activeLayerIndex = -1;                       ///< 目前選取的作用中圖層索引
    bool hasBackground = false;                      ///< 是否已設定畫布背景
    bool backgroundVisible = true;                   ///< 背景是否開啟檢視
    QString backgroundName;                          ///< 背景顯示名稱
    bool isBackgroundCustomName = false;             ///< 背景是否為自訂名稱
    QSize backgroundSize;                            ///< 畫布背景尺寸
    QImage backgroundImage;                          ///< 圖片背景內容
    QColor backgroundColor = Qt::transparent;        ///< 畫布背景色
};

/**
 * @brief 應用程式主視窗類別
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void applyProcessedImage(const QImage &newImage);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onOpenImage();
    void onSaveImage();
    void onSaveImageAs();
    void onResetImage();
    void onUndo();
    void onRedo();

    void onZoomSliderChanged(int value);
    void onResetZoom();
    void onToggleSidebar();
    void onOpenSettings();

    void onSidebarModeChanged(int modeIndex);
    void onAddLayerClicked();
    void onAddBackgroundClicked();
    void onToggleBackgroundVisibilityClicked();
    void onRenameBackgroundClicked();
    void onDeleteBackgroundClicked();
    void onElementOpacitySliderPressed();
    void onElementOpacityChanged(int value);
    void onElementOpacitySliderReleased();
    void onCropElementClicked();
    void onConfirmCropClicked();
    void onCancelCropClicked();
    void onAngleInputChanged(double relAngle);
    void onUpdateBaseAngleClicked();
    void onToggleLayerVisibilityClicked(const QUuid &layerId);
    void onRenameLayerClicked(const QUuid &layerId);
    void onDeleteLayerClicked(const QUuid &layerId);
    void onLayerSelected(const QUuid &layerId);

private:
    void setupConnections();
    void setupTooltipStyle();
    void setupFallbackIcons();
    void setupSettingsCornerButton();
    void setupDropOverlay();
    void setupElementEditToolbar();
    void setupSelectionOverlay();
    void setupSidebarAnimation();
    void setupSidebarModes();
    void loadSavedLanguage();
    void applyLanguage(SettingsDialog::Language language);
    void updateWindowTitle();
    void updateEmptyWorkspacePrompt();

    QTransform layerTransform(const LayerItem &layer) const;
    QPointF layerPivotCanvasPos(const LayerItem &layer) const;
    QRectF backgroundContentRect() const;
    QRectF layerCanvasRect(const LayerItem &layer) const;
    void setActiveLayerPivot(const QPointF &newPivotNormalized);
    void updateElementInfoPanel();
    int hitTestLayerAtLabelPos(const QPointF &labelPos) const;
    void updateSelectionOverlay();
    void showRotateAnglePopover();
    void hideRotateAnglePopover();
    void applyElementMoveWithSnap(const QPointF &rawOffset);
    void hideSnapGuideLines();
    void updateCursorCoordPosition();
    void enterCropMode();
    void exitCropMode();
    void updateCropOverlayGeometry();

    QIcon createGearIcon() const;
    QIcon createDragHandleIcon() const;
    QIcon createEyeOpenIcon() const;
    QIcon createEyeClosedIcon() const;
    QIcon createPencilIcon() const;
    QIcon createTrashIcon() const;
    QIcon createRotateIcon() const;
    QIcon createMoveIcon() const;
    QIcon createOpacityIcon() const;
    QIcon createCropIcon() const;
    QString localizedText(const QString &zh, const QString &en) const;

    QString extractImagePathFromMimeData(const QMimeData *mimeData) const;
    void setDropHighlightActive(bool active);
    bool addImageLayerFromPath(const QString &filePath);

    QString formatDefaultLayerName(int number) const;
    int nextDefaultLayerNumber() const;
    void renumberDefaultLayerNames();
    void composeAndRefresh();
    void rebuildLayerListUI();

    CanvasSnapshot captureSnapshot() const;
    void pushUndoSnapshot();
    void restoreSnapshot(const CanvasSnapshot &snapshot);

    int findLayerIndexById(const QUuid &layerId) const;
    int findFirstVisibleLayerIndex() const;
    void updateDragPreviewPosition();
    void animateLayerRowsForTarget(int insertIdx);
    void stopRowSlideAnimations();
    void commitLayerDropAnimation();
    void finalizePendingLayerDrop();

    int targetSidebarWidth() const;
    double calculateFitScale() const;
    bool canScrollWorkspace() const;
    void resetZoom();
    void updateImageDisplay(bool smooth = true);
    void refreshNavigatorSourcePixmap();
    void scheduleNavigatorUpdate(bool smooth = true);
    void updateNavigatorPreview(bool smooth = true);
    void updateNavigatorCursor(const QPointF &canvasPos);
    void updateActionStates();
    bool saveImageToPath(const QString &filePath);

    Ui::MainWindow *ui;
    QToolButton *m_settingsButton = nullptr;
    QLabel *m_dropOverlayLabel = nullptr;
    QLabel *m_cursorCoordLabel = nullptr;
    QButtonGroup *m_sidebarModeGroup = nullptr;
    QScrollArea *m_toolsScrollArea = nullptr;
    QFrame *m_elementEditContainer = nullptr;
    QLabel *m_elementEditTitleLabel = nullptr;
    QLabel *m_opacityIconLabel = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QLabel *m_opacityPercentLabel = nullptr;
    QToolButton *m_cropElementButton = nullptr;
    QFrame *m_selectionBoxFrame = nullptr;
    QWidget *m_elementHandlesBar = nullptr;
    QToolButton *m_rotateHandleButton = nullptr;
    QToolButton *m_moveHandleButton = nullptr;
    QToolButton *m_cropHandleButton = nullptr;
    QFrame *m_rotatePopover = nullptr;
    QDoubleSpinBox *m_angleInputSpin = nullptr;
    QPushButton *m_updateBaseAngleButton = nullptr;
    QFrame *m_hSnapGuideLine = nullptr;
    QFrame *m_vSnapGuideLine = nullptr;
    QLabel *m_rotateAngleBadge = nullptr;
    RotateGuideOverlay *m_rotateGuideOverlay = nullptr;
    WorkspacePivotOverlay *m_workspacePivotOverlay = nullptr;
    ElementCropOverlay *m_cropOverlay = nullptr;
    QWidget *m_cropActionBar = nullptr;
    QPushButton *m_confirmCropButton = nullptr;
    QPushButton *m_cancelCropButton = nullptr;
    bool m_isCroppingElement = false;
    QFrame *m_elementInfoContainer = nullptr;
    QLabel *m_elementInfoTitleLabel = nullptr;
    ElementPivotWidget *m_elementPivotWidget = nullptr;
    QLabel *m_pivotCoordLabel = nullptr;
    QLabel *m_relativeBgCenterLabel = nullptr;
    QLabel *m_elementAngleLabel = nullptr;
    QLabel *m_elementSizeLabel = nullptr;
    SettingsDialog::Language m_currentLanguage = SettingsDialog::Language::TraditionalChinese;

    QImage m_originalImage;
    QImage m_currentImage;
    QPixmap m_currentPixmap;
    QPixmap m_navigatorSourcePixmap;
    QSize m_displayedImageSize;
    QString m_currentFilePath;

    QList<LayerItem> m_layers;
    int m_activeLayerIndex = -1;
    bool m_hasBackground = false;
    bool m_backgroundVisible = true;
    QString m_backgroundName;
    bool m_isBackgroundCustomName = false;
    QSize m_backgroundSize;
    QImage m_backgroundImage;
    QColor m_canvasBackgroundColor = Qt::transparent;
    mutable qint64 m_cachedBgKey = 0;
    mutable QSize m_cachedBgSize;
    mutable QRectF m_cachedBgContentRect;
    QPointF m_canvasOrigin = QPointF(0.0, 0.0);

    QStack<CanvasSnapshot> m_undoStack;
    QStack<CanvasSnapshot> m_redoStack;

    bool m_isDraggingLayer = false;
    QUuid m_draggedLayerId;
    int m_dropTargetVisualIndex = -1;
    CanvasSnapshot m_layerDragStartSnapshot;
    QLabel *m_dragPreviewLabel = nullptr;
    QVariantAnimation *m_dragScaleAnimation = nullptr;
    QPoint m_dragCursorInMainWindow;
    bool m_isLayerDropAnimating = false;
    int m_dragFromVisualIndex = -1;
    int m_pendingDropTargetVisualIndex = -1;
    QList<QPointer<QFrame>> m_dragRowWidgets;
    QList<QRect> m_dragRowBaseRects;
    QList<QPointer<QPropertyAnimation>> m_rowSlideAnimations;
    QPropertyAnimation *m_dragDropAnimation = nullptr;

    bool m_isMovingElement = false;
    bool m_isRotatingElement = false;
    bool m_rotateMovedDuringPress = false;
    QPointF m_rotatePressGlobalPos;
    bool m_elementMovedDuringPress = false;
    QPointF m_elementDragStartGlobalPos;
    QPointF m_elementDragStartOffset;
    double m_elementDragStartRotation = 0.0;
    double m_elementDragStartAngleRad = 0.0;
    QPointF m_elementRotateCenterGlobal;
    bool m_hasPendingOpacitySnapshot = false;
    CanvasSnapshot m_elementEditStartSnapshot;

    double m_baseScale = 1.0;
    double m_zoomFactor = 1.0;

    QVariantAnimation *m_sidebarAnimation = nullptr;
    bool m_isSidebarOpen = false;
    bool m_navigatorUpdatePending = false;
    bool m_navigatorSmoothPending = false;

    QRectF m_navUnionRect;
    QRectF m_navViewportContentRect;
    QRectF m_navMappedViewportRect;
    QPointF m_navOrigin;
    double m_navScale = 0.0;

    bool m_isDraggingNavigator = false;
    QPointF m_navDragStartPos;
    QPoint m_navDragStartScroll;
    double m_navDragScale = 0.0;
};

#endif // MAINWINDOW_H