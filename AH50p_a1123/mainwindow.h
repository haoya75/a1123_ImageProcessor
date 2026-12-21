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
    QUuid id = QUuid::createUuid(); ///< 圖層唯一識別碼，供 UI 列表與操作對應
    QString name;                   ///< 圖層顯示名稱
    QImage image;                   ///< 圖層影像內容（裁減後結果；空白透明圖層可為 null）
    QImage sourceImage;             ///< 圖層原始完整影像（非破壞性裁減用，可隨時還原被裁減範圍）
    QRect cropRect;                 ///< 目前相對於 sourceImage 的裁減區域（無效時視為整張 sourceImage）
    bool visible = true;            ///< 圖層是否開啟檢視（false 時隱藏且不可選取編輯）
    double opacity = 1.0;           ///< 圖層不透明度（0.0 - 1.0）
    bool isBackground = false;      ///< 是否為背景圖層
    bool isCustomName = false;      ///< 是否為使用者自訂名稱（false 時隨圖層順序自動編號為「圖層n」）
    QPointF offset = QPointF(0.0, 0.0); ///< 圖層於畫布座標系中的位移位置
    double rotation = 0.0;          ///< 圖層以自身中心為軸的旋轉角度（度）
    double rotationBase = 0.0;      ///< 旋轉基準角度（度，使用者輸入角度以此為 0 度基準）
    QPointF pivotNormalized = QPointF(0.5, 0.5); ///< 編輯軸心（標準化座標 0.0~1.0，預設中心 0.5, 0.5）
};

/**
 * @brief 畫布歷史快照結構（供 Undo / Redo 儲存完整圖層與背景狀態）
 */
struct CanvasSnapshot
{
    QList<LayerItem> layers;                    ///< 當下所有圖層清單（低到高）
    int activeLayerIndex = -1;                  ///< 當下選取的作用中圖層索引
    bool hasBackground = false;                 ///< 是否已設定畫布背景
    bool backgroundVisible = true;              ///< 背景是否開啟檢視
    QString backgroundName;                     ///< 背景顯示名稱
    bool isBackgroundCustomName = false;        ///< 背景是否為使用者自訂名稱
    QSize backgroundSize;                       ///< 畫布背景尺寸（以背景為準時決定縮放與裁切範圍）
    QImage backgroundImage;                     ///< 圖片背景內容（純色或透明背景時為 null）
    QColor backgroundColor = Qt::transparent;   ///< 畫布背景色
};

/**
 * @brief 應用程式主視窗類別
 *
 * 負責統整以下核心功能：
 * 1. 影像檔案開啟與拖曳加入（皆以新增圖層方式加入畫布）、儲存與另存新檔
 * 2. 背景與多圖層資料管理（新增透明圖層、上下拖動排序、眼睛檢視開關、改名、二次確認刪除、自動編號「圖層n」）、合成渲染與「現有圖層」由高到低顯示
 * 3. Undo / Redo 操作歷史堆疊與還原原始影像
 * 4. 動態最佳顯示比例（100% 永遠完整顯示整張圖片）與滑桿 / Ctrl+滾輪縮放
 * 5. 右側可滑出收合側欄（展開佔畫面 1/5 寬度），支援「圖層」與「其他」模式切換
 * 6. 右側側欄導覽縮圖、檢視範圍紅框繪製，以及滑鼠點擊跳轉與拖曳紅框捲動
 * 7. 右上角設定按鈕與繁體中文／英文介面即時切換
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    /**
     * @brief 套用處理後的新影像並更新目前選取（可編輯）之圖層與畫面
     * @param newImage 經過濾鏡或演算法處理後的新 QImage
     */
    void applyProcessedImage(const QImage &newImage);

protected:
    /// 監聽主視窗尺寸改變，使展開中的右側側欄維持佔畫面 1/5 寬度
    void resizeEvent(QResizeEvent *event) override;

    /// 攔截工作區尺寸變動、導覽縮圖互動、Ctrl + 滾輪縮放與圖層拖曳排序事件
    bool eventFilter(QObject *watched, QEvent *event) override;

    // --- 拖曳加入圖片事件 ---
    void dragEnterEvent(QDragEnterEvent *event) override; ///< 偵測拖曳物件進入視窗，若為圖片則啟用醒目提示
    void dragMoveEvent(QDragMoveEvent *event) override;   ///< 維持圖片檔案拖曳期間的接受狀態
    void dragLeaveEvent(QDragLeaveEvent *event) override; ///< 拖曳移出視窗時關閉醒目提示
    void dropEvent(QDropEvent *event) override;           ///< 放開滑鼠時將拖曳的圖片作為新圖層加入

private slots:
    // --- 檔案與編輯操作 ---
    void onOpenImage();                  ///< 透過檔案對話框開啟影像並作為新圖層加入
    void onSaveImage();                  ///< 儲存目前影像（若無路徑則轉呼叫另存新檔）
    void onSaveImageAs();                ///< 另存影像至指定路徑與格式
    void onResetImage();                 ///< 還原為最初載入的原始影像與 100% 縮放
    void onUndo();                       ///< 復原上一步變更
    void onRedo();                       ///< 重做先前被復原的變更

    // --- 檢視與介面控制 ---
    void onZoomSliderChanged(int value); ///< 縮放滑桿數值變動時更新顯示比例
    void onResetZoom();                  ///< 按下「重製縮放比」將縮放重設回 100%
    void onToggleSidebar();              ///< 切換右側側欄展開／收合動畫
    void onOpenSettings();               ///< 開啟設定對話框並在套用後更新語言

    // --- 側欄模式與圖層操作 ---
    void onSidebarModeChanged(int modeIndex);              ///< 切換側欄固定容器頁面（0: 圖層模式, 1: 其他模式）
    void onAddLayerClicked();                              ///< 新增透明圖層（不影響圖片大小、縮放與顯示比例）
    void onAddBackgroundClicked();                         ///< 開啟新增背景視窗（支援常用比例、自訂大小/比例與圖片）
    void onToggleBackgroundVisibilityClicked();            ///< 點擊背景列眼睛圖示切換背景檢視開關
    void onRenameBackgroundClicked();                      ///< 點擊背景列畫筆圖示修改背景名稱
    void onDeleteBackgroundClicked();                      ///< 點擊背景列垃圾桶圖示，二次確認後移除背景
    void onElementOpacitySliderPressed();                  ///< 開始拖動元素透明度滑塊時暫存復原快照
    void onElementOpacityChanged(int value);               ///< 調整選取元素的不透明度 (0 - 100%)
    void onElementOpacitySliderReleased();                 ///< 放開元素透明度滑塊時提交復原快照
    void onCropElementClicked();                           ///< 進入工作區直觀互動裁減模式（非破壞性裁減）
    void onConfirmCropClicked();                           ///< 確定並套用目前互動裁減範圍
    void onCancelCropClicked();                            ///< 取消目前互動裁減模式
    void onAngleInputChanged(double relAngle);             ///< 依基準角度套用使用者輸入的旋轉角度
    void onUpdateBaseAngleClicked();                       ///< 將目前角度更新為新的 0 度基準角度
    void onToggleLayerVisibilityClicked(const QUuid &layerId); ///< 點擊眼睛圖示切換圖層檢視開關
    void onRenameLayerClicked(const QUuid &layerId);       ///< 點擊白色畫筆圖示修改圖層名稱
    void onDeleteLayerClicked(const QUuid &layerId);       ///< 點擊紅色垃圾桶圖示，二次確認後移除圖層
    void onLayerSelected(const QUuid &layerId);            ///< 點擊「現有圖層」項目時切換工作區編輯圖層

private:
    // --- 初始化與介面設定 ---
    void setupConnections();             ///< 建立所有 UI 元件與 Slot 的訊號槽連接
    void setupTooltipStyle();            ///< 設定全域 QToolTip 樣式，確保提示文字與背景對比清晰
    void setupFallbackIcons();           ///< 若系統缺少主題圖示，補上 Qt 內建標準圖示
    void setupSettingsCornerButton();    ///< 在功能表列最右側建立齒輪設定按鈕並保留右側間距
    void setupDropOverlay();             ///< 建立覆蓋於影像工作區上方的「拖曳加入圖片」醒目遮罩
    void setupElementEditToolbar();      ///< 在主工具列建立「編輯元素」固定容器（透明度滑塊與裁減按鈕）
    void setupSelectionOverlay();        ///< 建立影像工作區選取藍色邊框與上方旋轉／移動圖示列
    void setupSidebarAnimation();        ///< 初始化右側側欄的平滑滑動動畫
    void setupSidebarModes();            ///< 初始化側欄「圖層／其他」互斥按鈕群組與預設頁面
    void loadSavedLanguage();            ///< 從 QSettings 讀取上次儲存的介面語言
    void applyLanguage(SettingsDialog::Language language); ///< 即時套用中／英文介面文字並存檔
    void updateWindowTitle();            ///< 依目前檔名與語言更新主視窗標題列
    void updateEmptyWorkspacePrompt();   ///< 依目前圖層與背景狀態更新空工作區提示文字與游標
    QTransform layerTransform(const LayerItem &layer) const; ///< 計算圖層以編輯軸心旋轉與位移的畫布變換矩陣
    QPointF layerPivotCanvasPos(const LayerItem &layer) const; ///< 取得圖層目前編輯軸心在畫布上的 XY 座標
    QRectF backgroundContentRect() const; ///< 取得背景實際可見內容邊界（若為透明留白圖片則自動縮至非透明邊緣）
    QRectF layerCanvasRect(const LayerItem &layer) const; ///< 計算圖層經位移與旋轉後的畫布包圍矩形
    void setActiveLayerPivot(const QPointF &newPivotNormalized); ///< 切換選取圖層的編輯軸心並保持視覺位置不跳動
    void updateElementInfoPanel();       ///< 更新右側側欄「元素」容器的剪影、軸心座標、角度與大小
    int hitTestLayerAtLabelPos(const QPointF &labelPos) const; ///< 依工作區點擊座標由上而下命中圖層索引
    void updateSelectionOverlay();       ///< 更新工作區藍色選取邊框與上方旋轉／移動按鈕位置
    void showRotateAnglePopover();       ///< 在旋轉按鈕上方顯示目前角度輸入框與「更新基準角度」按鈕
    void hideRotateAnglePopover();       ///< 關閉旋轉角度輸入彈出列
    void applyElementMoveWithSnap(const QPointF &rawOffset); ///< 移動元素並對齊背景特殊點顯示參考線
    void hideSnapGuideLines();           ///< 隱藏水平與垂直對齊參考線
    void updateCursorCoordPosition();    ///< 將主要工作區左下角座標指示標籤固定於左下角
    void enterCropMode();                ///< 啟動工作區元素裁減模式
    void exitCropMode();                 ///< 結束工作區元素裁減模式並恢復選取邊框
    void updateCropOverlayGeometry();    ///< 依目前縮放與視窗尺寸同步互動裁減覆蓋層與按鈕位置
    QIcon createGearIcon() const;        ///< 使用 QPainter 向量繪製備用齒輪圖示
    QIcon createDragHandleIcon() const;  ///< 使用 QPainter 繪製圖層列前端兩條水平線拖曳圖示
    QIcon createEyeOpenIcon() const;     ///< 使用 QPainter 繪製開啟檢視的眼睛圖示
    QIcon createEyeClosedIcon() const;   ///< 使用 QPainter 繪製停用檢視的閉合眼睛圖示
    QIcon createPencilIcon() const;      ///< 使用 QPainter 繪製白色畫筆圖示（修改圖層名稱）
    QIcon createTrashIcon() const;       ///< 使用 QPainter 繪製紅色垃圾桶圖示（移除圖層）
    QIcon createRotateIcon() const;      ///< 使用 QPainter 繪製環狀箭頭旋轉圖示
    QIcon createMoveIcon() const;        ///< 使用 QPainter 繪製十字箭頭移動圖示
    QIcon createOpacityIcon() const;     ///< 使用 QPainter 繪製透明度圖示
    QIcon createCropIcon() const;        ///< 使用 QPainter 繪製裁減圖示
    QString localizedText(const QString &zh, const QString &en) const; ///< 依目前語言回傳對應字串

    // --- 拖曳／開檔驗證與圖層載入 ---
    QString extractImagePathFromMimeData(const QMimeData *mimeData) const; ///< 檢查拖曳資料是否包含支援的圖片檔案
    void setDropHighlightActive(bool active);                              ///< 開啟／關閉工作區拖曳醒目效果與遮罩
    bool addImageLayerFromPath(const QString &filePath);                   ///< 開檔與拖曳共用：將圖片作為新圖層加入畫布

    // --- 背景、圖層合成與清單同步 ---
    QString formatDefaultLayerName(int number) const; ///< 依語系格式化「圖層n」預設名稱（n >= 1）
    int nextDefaultLayerNumber() const;               ///< 計算下一個圖層由低至高的預設編號 n（最低為 1）
    void renumberDefaultLayerNames();                 ///< 依目前由低到高順序重新計算所有預設名稱圖層的「圖層n」
    void composeAndRefresh();                         ///< 由低到高合成背景與可見圖層至 m_currentImage 並刷新畫面
    void rebuildLayerListUI();                        ///< 依高到低順序由上至下重建「現有圖層」滾動清單
    void pushUndoSnapshot();                          ///< 將目前圖層與背景快照推入 Undo 堆疊
    void restoreSnapshot(const CanvasSnapshot &snapshot); ///< 還原指定畫布快照並重繪介面與圖層清單
    int findLayerIndexById(const QUuid &layerId) const;   ///< 依圖層 UUID 查詢於 m_layers 中的索引
    int findFirstVisibleLayerIndex() const;               ///< 取得由高到低第一個開啟檢視的圖層索引
    void updateDragPreviewPosition();                     ///< 更新跟隨鼠標的縮小圖層名稱浮動提示位置
    void animateLayerRowsForTarget(int insertIdx);                        ///< 拖曳經過時平滑移動其餘圖層列讓出目標位置
    void stopRowSlideAnimations();                                        ///< 停止所有進行中的圖層列滑動動畫
    void commitLayerDropAnimation();                                      ///< 拖曳落地動畫完成後提交新圖層順序並重建清單
    void finalizePendingLayerDrop();                                      ///< 若仍有落地動畫進行中則立即完成並提交

    // --- 版面比例與影像顯示計算 ---
    int targetSidebarWidth() const;      ///< 計算側欄展開時應有的寬度（總寬 1/5 扣除按鍵軌寬度）
    double calculateFitScale() const;    ///< 計算完整顯示整張圖片於工作區所需的基準縮放倍率
    bool canScrollWorkspace() const;     ///< 判斷主影像工作區目前是否可捲動（有出現捲軸）
    void resetZoom();                    ///< 將縮放倍率與滑桿數值重設為 100%（不重複觸發重繪）
    void updateImageDisplay(bool smooth = true);          ///< 依目前倍率縮放並顯示圖片於 imageLabel
    void refreshNavigatorSourcePixmap();                  ///< 產生供導覽縮圖使用的快取小圖以提升效能
    void scheduleNavigatorUpdate(bool smooth = true);     ///< 透過事件佇列合併並延遲重繪導覽縮圖
    void updateNavigatorPreview(bool smooth = true);      ///< 繪製右側導覽縮圖與檢視範圍紅色方框
    void updateNavigatorCursor(const QPointF &canvasPos); ///< 依游標位置切換導覽區滑鼠指標樣式
    void updateActionStates();                            ///< 統一控管各按鈕與滑桿的啟用／停用狀態
    bool saveImageToPath(const QString &filePath);        ///< 實際執行 QImage 寫檔與錯誤提示

    // --- UI 與應用程式設定 ---
    Ui::MainWindow *ui;
    QToolButton *m_settingsButton = nullptr;    ///< 掛載在功能表列最右側的齒輪設定按鈕
    QLabel *m_dropOverlayLabel = nullptr;       ///< 拖曳圖片時覆蓋在影像工作區的半透明醒目提示層
    QLabel *m_cursorCoordLabel = nullptr;       ///< 主要工作區左下角的鼠標座標指示標籤
    QButtonGroup *m_sidebarModeGroup = nullptr; ///< 管理側欄「圖層」與「其他」按鈕的互斥群組
    QScrollArea *m_toolsScrollArea = nullptr;   ///< 側欄「工具」頁面的滾動容器（包住「編輯元素」固定容器）
    QFrame *m_elementEditContainer = nullptr;   ///< 側欄「工具」滾動容器內的「編輯元素」固定容器
    QLabel *m_elementEditTitleLabel = nullptr;  ///< 「編輯元素」容器標題
    QLabel *m_opacityIconLabel = nullptr;       ///< 透明度圖示
    QSlider *m_opacitySlider = nullptr;         ///< 元素透明度滑塊 (0 - 100)
    QLabel *m_opacityPercentLabel = nullptr;    ///< 元素透明度百分比文字
    QToolButton *m_cropElementButton = nullptr; ///< 裁減按鈕（含圖示）
    QFrame *m_selectionBoxFrame = nullptr;      ///< 工作區選取目標的藍色邊框
    QWidget *m_elementHandlesBar = nullptr;     ///< 藍色邊框上方的臨時操作列（旋轉與移動圖示）
    QToolButton *m_rotateHandleButton = nullptr;///< 邊框上方環狀箭頭旋轉按鈕
    QToolButton *m_moveHandleButton = nullptr;  ///< 邊框上方十字箭頭移動按鈕
    QToolButton *m_cropHandleButton = nullptr;  ///< 邊框上方裁減圖示按鈕
    QFrame *m_rotatePopover = nullptr;          ///< 旋轉按鈕上方的角度輸入與更新基準角度彈出框
    QDoubleSpinBox *m_angleInputSpin = nullptr; ///< 相對基準角度輸入框（自動全選供鍵盤輸入）
    QPushButton *m_updateBaseAngleButton = nullptr; ///< 「更新基準角度」按鈕
    QFrame *m_hSnapGuideLine = nullptr;         ///< 水平對齊特殊點參考線
    QFrame *m_vSnapGuideLine = nullptr;         ///< 垂直對齊特殊點參考線
    QLabel *m_rotateAngleBadge = nullptr;       ///< 按住旋轉按鈕拖曳時顯示目前角度的浮動徽章
    RotateGuideOverlay *m_rotateGuideOverlay = nullptr; ///< 旋轉至特殊角時顯示兩條對齊線並標示角度的覆蓋層
    WorkspacePivotOverlay *m_workspacePivotOverlay = nullptr; ///< 點擊旋轉鈕時於工作區顯示 9 個編輯軸心候選與紅點
    ElementCropOverlay *m_cropOverlay = nullptr; ///< 互動式裁減覆蓋層（可拖曳 4 角與 4 邊）
    QWidget *m_cropActionBar = nullptr;         ///< 裁減模式下的「確定／取消」浮動按鈕列
    QPushButton *m_confirmCropButton = nullptr; ///< 裁減模式「確定」按鈕
    QPushButton *m_cancelCropButton = nullptr;  ///< 裁減模式「取消」按鈕
    bool m_isCroppingElement = false;           ///< 目前是否處於互動式裁減模式
    QFrame *m_elementInfoContainer = nullptr; ///< 右側側欄「編輯元素」內的「元素」固定容器
    QLabel *m_elementInfoTitleLabel = nullptr;///< 「元素」容器標題
    ElementPivotWidget *m_elementPivotWidget = nullptr; ///< 元素剪影與 9 個編輯軸心候選點預覽元件
    QLabel *m_pivotCoordLabel = nullptr;      ///< 顯示選取軸心點的 XY 座標
    QLabel *m_relativeBgCenterLabel = nullptr;///< 「相對背景中心位置」的 XY 座標標籤
    QLabel *m_elementAngleLabel = nullptr;    ///< 顯示目前元素的角度
    QLabel *m_elementSizeLabel = nullptr;     ///< 顯示目前元素的寬高大小
    SettingsDialog::Language m_currentLanguage = SettingsDialog::Language::TraditionalChinese; ///< 目前介面語言

    // --- 影像、背景與圖層資料 ---
    QImage m_originalImage;          ///< 最初載入的原始影像（供 Reset 還原使用）
    QImage m_currentImage;           ///< 所有可見圖層與背景合成後的最終影像（存檔與顯示對象）
    QPixmap m_currentPixmap;         ///< 目前合成影像的 QPixmap 快取，避免縮放時反覆由 QImage 轉換
    QPixmap m_navigatorSourcePixmap; ///< 縮小至 512px 以內的導覽縮圖快取，確保拖曳與捲動流暢
    QSize m_displayedImageSize;      ///< 目前顯示在 imageLabel 上、縮放後的實際像素尺寸
    QString m_currentFilePath;       ///< 目前開啟或最後一次儲存的檔案完整路徑

    QList<LayerItem> m_layers;       ///< 圖層堆疊（索引 0 為最底層，索引越大層級越高）
    int m_activeLayerIndex = -1;     ///< 目前選取的工作區編輯圖層索引（-1 代表無可用編輯圖層）
    bool m_hasBackground = false;                     ///< 是否已建立畫布背景（為 true 時以背景決定縮放與裁切範圍）
    bool m_backgroundVisible = true;                  ///< 背景是否開啟檢視
    QString m_backgroundName;                         ///< 背景於圖層清單中的顯示名稱
    bool m_isBackgroundCustomName = false;            ///< 背景是否為使用者自訂名稱
    QSize m_backgroundSize;                           ///< 畫布背景尺寸
    QImage m_backgroundImage;                         ///< 圖片背景內容（非圖片背景時為 null）
    QColor m_canvasBackgroundColor = Qt::transparent; ///< 畫布背景色（預設透明）
    mutable qint64 m_cachedBgKey = 0;                 ///< 快取背景可見範圍用的 cacheKey
    mutable QSize m_cachedBgSize;                     ///< 快取背景可見範圍用的背景尺寸
    mutable QRectF m_cachedBgContentRect;             ///< 背景實際非透明邊界快取
    QPointF m_canvasOrigin = QPointF(0.0, 0.0);       ///< 合成畫布原點（有背景為 0,0；無背景動態對齊最左上元素）

    QStack<CanvasSnapshot> m_undoStack; ///< 復原（Undo）歷史快照堆疊
    QStack<CanvasSnapshot> m_redoStack; ///< 重做（Redo）歷史快照堆疊

    // --- 圖層拖曳排序狀態與動畫 ---
    bool m_isDraggingLayer = false;                 ///< 標記是否正在上下拖曳調整圖層順序
    QUuid m_draggedLayerId;                         ///< 正在拖曳中的圖層 UUID
    int m_dropTargetVisualIndex = -1;               ///< 拖曳目標位置在版面中的插入索引（0 = 最上方）
    CanvasSnapshot m_layerDragStartSnapshot;        ///< 開始拖曳前的圖層狀態（供拖曳完成後寫入 Undo）
    QLabel *m_dragPreviewLabel = nullptr;           ///< 跟隨鼠標移動、動畫縮小並只顯示圖層名稱的浮動標籤
    QVariantAnimation *m_dragScaleAnimation = nullptr; ///< 控制拖曳浮動標籤平滑縮小的動畫
    QPoint m_dragCursorInMainWindow;                ///< 拖曳期間鼠標相對於 MainWindow 的座標
    bool m_isLayerDropAnimating = false;                   ///< 標記放開滑鼠後是否正執行圖層滑入目的地動畫
    int m_dragFromVisualIndex = -1;                        ///< 開始拖曳時原圖層在清單中的視覺索引
    int m_pendingDropTargetVisualIndex = -1;               ///< 等待落地動畫完成後提交的目標插入索引
    QList<QPointer<QFrame>> m_dragRowWidgets;              ///< 拖曳期間各圖層列元件清單（用於平滑讓位動畫）
    QList<QRect> m_dragRowBaseRects;                       ///< 開始拖曳當下各圖層列的基準幾何位置
    QList<QPointer<QPropertyAnimation>> m_rowSlideAnimations; ///< 控制途中改變位置之圖層列的滑順動畫
    QPropertyAnimation *m_dragDropAnimation = nullptr;     ///< 控制放開滑鼠後被拖曳圖層滑往目的地的動畫
    bool m_isMovingElement = false;                        ///< 標記是否正在透過十字箭頭拖曳移動選取元素
    bool m_isRotatingElement = false;                      ///< 標記是否正在透過環狀箭頭拖曳旋轉選取元素
    bool m_rotateMovedDuringPress = false;                 ///< 區分按住旋轉按鈕拖曳與單純點擊
    QPointF m_rotatePressGlobalPos;                        ///< 按下旋轉按鈕時的滑鼠全域座標
    bool m_elementMovedDuringPress = false;                ///< 區分點擊工作區選取與按住選取範圍拖曳移動
    QPointF m_elementDragStartGlobalPos;                   ///< 開始移動／旋轉時的滑鼠全域座標
    QPointF m_elementDragStartOffset;                      ///< 開始移動前的圖層位移
    double m_elementDragStartRotation = 0.0;               ///< 開始旋轉前的圖層角度
    double m_elementDragStartAngleRad = 0.0;               ///< 開始旋轉時滑鼠相對於圖層中心的弧度
    QPointF m_elementRotateCenterGlobal;                   ///< 開始旋轉時圖層中心於全域座標的位置
    bool m_hasPendingOpacitySnapshot = false;              ///< 標記透明度滑塊是否已暫存拖動前快照
    CanvasSnapshot m_elementEditStartSnapshot;             ///< 元素移動／旋轉／透明度調整前的快照

    // --- 縮放控制 ---
    double m_baseScale = 1.0;        ///< 100% 縮放所對應的「最佳完整顯示比例」基準值
    double m_zoomFactor = 1.0;       ///< 使用者調整的相對倍率（例如 100% = 1.0, 200% = 2.0）

    // --- 右側側欄與重繪排程 ---
    QVariantAnimation *m_sidebarAnimation = nullptr; ///< 控制側欄寬度平滑變化的動畫物件
    bool m_isSidebarOpen = false;                    ///< 紀錄右側側欄目前是否為展開狀態
    bool m_navigatorUpdatePending = false;           ///< 避免同一事件週期重複排程導覽縮圖重繪
    bool m_navigatorSmoothPending = false;           ///< 紀錄待執行重繪是否需啟用平滑濾鏡

    // --- 右側導覽縮圖座標映射與滑鼠拖曳狀態 ---
    QRectF m_navUnionRect;           ///< 圖片與視區在內容座標系中的聯集矩形（供滑鼠反算座標）
    QRectF m_navViewportContentRect; ///< 目前工作區檢視範圍在內容座標系中的矩形
    QRectF m_navMappedViewportRect;  ///< 紅色方框在導覽畫布（canvas）中的矩形位置
    QPointF m_navOrigin;             ///< 聯集矩形映射到導覽畫布上的左上角起始偏移量
    double m_navScale = 0.0;         ///< 內容座標系轉換至導覽畫布的縮放比例

    bool m_isDraggingNavigator = false; ///< 標記使用者目前是否正在拖曳右側導覽紅框
    QPointF m_navDragStartPos;          ///< 開始拖曳時，滑鼠在導覽畫布上的起始位置
    QPoint m_navDragStartScroll;        ///< 開始拖曳時，主工作區水平與垂直捲軸的初始數值
    double m_navDragScale = 0.0;        ///< 開始拖曳當下的映射倍率，確保拖曳位移比例一致
};

#endif // MAINWINDOW_H