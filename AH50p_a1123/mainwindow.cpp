#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAbstractAnimation>
#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QDir>
#include <QEasingCurve>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QImageReader>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMargins>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <QTransform>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QWheelEvent>
#include <QtGlobal>
#include <QtMath>
#include <cmath>
#include <functional>

class RotateGuideOverlay : public QWidget
{
public:
    explicit RotateGuideOverlay(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        hide();
    }

    void setGuide(bool active, const QPointF &center, double angleDeg, const QString &angleText)
    {
        m_active = active;
        m_center = center;
        m_angleDeg = angleDeg;
        m_angleText = angleText;
        if (m_active) {
            if (parentWidget()) {
                setGeometry(parentWidget()->rect());
            }
            show();
            raise();
            update();
        } else {
            hide();
        }
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        if (!m_active || width() <= 0 || height() <= 0) {
            return;
        }

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const double diag = std::hypot(static_cast<double>(width()), static_cast<double>(height())) + 20.0;
        QPen linePen(QColor(255, 59, 48, 225), 1.5, Qt::DashLine);
        painter.setPen(linePen);

        for (int k = 0; k < 2; ++k) {
            const double rad = qDegreesToRadians(m_angleDeg + k * 90.0);
            const QPointF dir(std::cos(rad), std::sin(rad));
            painter.drawLine(m_center - dir * diag, m_center + dir * diag);
        }

        if (!m_angleText.isEmpty()) {
            QFont f = painter.font();
            f.setBold(true);
            f.setPointSize(9);
            painter.setFont(f);
            const QFontMetrics fm(f);
            const QSize textSize = fm.size(Qt::TextSingleLine, m_angleText);
            const QRectF badgeRect(
                qBound(4.0, m_center.x() + 12.0, qMax(4.0, width() - textSize.width() - 18.0)),
                qBound(4.0, m_center.y() - textSize.height() - 16.0, qMax(4.0, height() - textSize.height() - 12.0)),
                textSize.width() + 12.0,
                textSize.height() + 6.0);
            painter.setPen(QPen(QColor(255, 59, 48), 1.2));
            painter.setBrush(QColor(28, 28, 30, 235));
            painter.drawRoundedRect(badgeRect, 4.0, 4.0);
            painter.setPen(QColor(255, 255, 255));
            painter.drawText(badgeRect, Qt::AlignCenter, m_angleText);
        }
    }

private:
    bool m_active = false;
    QPointF m_center;
    double m_angleDeg = 0.0;
    QString m_angleText;
};


class ElementPivotWidget : public QWidget
{
public:
    explicit ElementPivotWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(112);
        setMaximumHeight(124);
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
    }

    void setPivotCallback(std::function<void(const QPointF &)> cb)
    {
        m_onPivotClicked = std::move(cb);
    }

    void setElementData(const QImage &src, const QPointF &pivot, bool enabled, const QString &emptyText)
    {
        m_hasElement = enabled && !src.isNull();
        m_pivot = pivot;
        m_emptyText = emptyText;
        if (!m_hasElement) {
            m_lastCacheKey = 0;
            m_silhouette = QImage();
        } else if (src.cacheKey() != m_lastCacheKey) {
            m_lastCacheKey = src.cacheKey();
            QImage sil(src.size(), QImage::Format_ARGB32_Premultiplied);
            sil.fill(QColor(156, 156, 166));
            QPainter p(&sil);
            p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
            p.drawImage(0, 0, src);
            p.end();
            m_silhouette = sil;
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bgRect = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setPen(QPen(QColor(60, 60, 64), 1.0));
        painter.setBrush(QColor(30, 30, 32));
        painter.drawRoundedRect(bgRect, 6.0, 6.0);

        if (!m_hasElement || m_silhouette.isNull()) {
            painter.setPen(QColor(125, 125, 130));
            painter.drawText(rect(), Qt::AlignCenter, m_emptyText);
            return;
        }

        const QRectF avail = QRectF(rect()).adjusted(16.0, 14.0, -16.0, -14.0);
        if (avail.width() <= 4.0 || avail.height() <= 4.0) {
            return;
        }

        QSizeF scaledSize(m_silhouette.size());
        scaledSize.scale(avail.size(), Qt::KeepAspectRatio);
        const QRectF targetRect(
            avail.center().x() - scaledSize.width() / 2.0,
            avail.center().y() - scaledSize.height() / 2.0,
            scaledSize.width(),
            scaledSize.height());

        painter.drawImage(targetRect, m_silhouette);

        painter.setPen(QPen(QColor(110, 110, 118, 180), 1.0, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(targetRect);

        static constexpr double kCoords[3] = {0.0, 0.5, 1.0};
        for (double py : kCoords) {
            for (double px : kCoords) {
                const QPointF pt(
                    targetRect.left() + targetRect.width() * px,
                    targetRect.top() + targetRect.height() * py);
                const bool isSelected =
                    qFuzzyCompare(px + 1.0, m_pivot.x() + 1.0) &&
                    qFuzzyCompare(py + 1.0, m_pivot.y() + 1.0);
                if (isSelected) {
                    painter.setPen(QPen(QColor(255, 255, 255), 1.5));
                    painter.setBrush(QColor(255, 59, 48));
                    painter.drawEllipse(pt, 5.5, 5.5);
                } else {
                    painter.setPen(QPen(QColor(37, 37, 40), 1.2));
                    painter.setBrush(QColor(142, 142, 147));
                    painter.drawEllipse(pt, 4.2, 4.2);
                }
            }
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_hasElement && !m_silhouette.isNull() && m_onPivotClicked) {
            const QRectF avail = QRectF(rect()).adjusted(16.0, 14.0, -16.0, -14.0);
            QSizeF scaledSize(m_silhouette.size());
            scaledSize.scale(avail.size(), Qt::KeepAspectRatio);
            const QRectF targetRect(
                avail.center().x() - scaledSize.width() / 2.0,
                avail.center().y() - scaledSize.height() / 2.0,
                scaledSize.width(),
                scaledSize.height());

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const QPointF pos = event->position();
#else
            const QPointF pos = QPointF(event->pos());
#endif
            static constexpr double kCoords[3] = {0.0, 0.5, 1.0};
            double bestDist = 14.0;
            QPointF bestPivot(-1.0, -1.0);
            for (double py : kCoords) {
                for (double px : kCoords) {
                    const QPointF pt(
                        targetRect.left() + targetRect.width() * px,
                        targetRect.top() + targetRect.height() * py);
                    const double d = QLineF(pos, pt).length();
                    if (d <= bestDist) {
                        bestDist = d;
                        bestPivot = QPointF(px, py);
                    }
                }
            }
            if (bestPivot.x() >= 0.0) {
                m_onPivotClicked(bestPivot);
                event->accept();
                return;
            }
        }
        QWidget::mousePressEvent(event);
    }

private:
    bool m_hasElement = false;
    qint64 m_lastCacheKey = 0;
    QImage m_silhouette;
    QPointF m_pivot = QPointF(0.5, 0.5);
    QString m_emptyText;
    std::function<void(const QPointF &)> m_onPivotClicked;
};

class WorkspacePivotOverlay : public QWidget
{
public:
    explicit WorkspacePivotOverlay(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        hide();
    }

    void setPoints(bool active, const QVector<QPointF> &pts, const QVector<QPointF> &normPts, int activeIndex)
    {
        m_active = active && pts.size() == 9 && normPts.size() == 9;
        m_points = pts;
        m_normPoints = normPts;
        m_activeIndex = activeIndex;
        if (m_active) {
            if (parentWidget()) {
                setGeometry(parentWidget()->rect());
            }
            show();
            raise();
            update();
        } else {
            hide();
        }
    }

    int hitTest(const QPointF &pos, QPointF *outNormalized = nullptr) const
    {
        if (!m_active || !isVisible()) {
            return -1;
        }
        double bestDist = 12.0;
        int bestIdx = -1;
        for (int i = 0; i < m_points.size(); ++i) {
            const double d = QLineF(pos, m_points.at(i)).length();
            if (d <= bestDist) {
                bestDist = d;
                bestIdx = i;
            }
        }
        if (bestIdx >= 0 && outNormalized) {
            *outNormalized = m_normPoints.at(bestIdx);
        }
        return bestIdx;
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        if (!m_active || m_points.size() != 9) {
            return;
        }
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        for (int i = 0; i < m_points.size(); ++i) {
            const QPointF &pt = m_points.at(i);
            if (i == m_activeIndex) {
                painter.setPen(QPen(QColor(255, 59, 48, 140), 1.5));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(pt, 9.0, 9.0);

                painter.setPen(QPen(QColor(255, 255, 255), 1.6));
                painter.setBrush(QColor(255, 59, 48));
                painter.drawEllipse(pt, 6.0, 6.0);
            } else {
                painter.setPen(QPen(QColor(30, 30, 32), 1.2));
                painter.setBrush(QColor(150, 150, 156, 230));
                painter.drawEllipse(pt, 4.5, 4.5);
            }
        }
    }

private:
    bool m_active = false;
    QVector<QPointF> m_points;
    QVector<QPointF> m_normPoints;
    int m_activeIndex = 4;
};

class ElementCropOverlay : public QWidget
{
public:
    explicit ElementCropOverlay(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        hide();
    }

    void setRectChangedCallback(std::function<void(const QRectF &)> cb)
    {
        m_onRectChanged = std::move(cb);
    }

    void setCancelCallback(std::function<void()> cb)
    {
        m_onCancel = std::move(cb);
    }

    void setCropData(const QImage &sourceImage, const QTransform &sourceToScreen, const QRectF &cropRect)
    {
        m_sourceImage = sourceImage;
        m_sourceToScreen = sourceToScreen;
        m_screenToSource = sourceToScreen.inverted();
        m_cropRect = cropRect;
        if (parentWidget()) {
            setGeometry(parentWidget()->rect());
        }
        update();
    }

    void updateTransform(const QTransform &sourceToScreen)
    {
        m_sourceToScreen = sourceToScreen;
        m_screenToSource = sourceToScreen.inverted();
        if (parentWidget()) {
            setGeometry(parentWidget()->rect());
        }
        update();
    }

    QRectF currentCropRect() const
    {
        return m_cropRect;
    }

    QRect cropBoundingScreenRect() const
    {
        if (!m_cropRect.isValid() || m_cropRect.isEmpty()) {
            return QRect();
        }
        return m_sourceToScreen.mapRect(m_cropRect).toAlignedRect();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        if (m_sourceImage.isNull() || !m_cropRect.isValid() || m_cropRect.isEmpty()) {
            return;
        }

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        // 先繪製半透明的原始完整圖片（讓使用者能看到已裁減掉、可恢復的範圍）
        painter.save();
        painter.setOpacity(0.38);
        painter.setTransform(m_sourceToScreen, true);
        painter.drawImage(QPointF(0.0, 0.0), m_sourceImage);
        painter.restore();

        // 在裁減框內部清楚繪製保留範圍
        const QPolygonF cropPoly = m_sourceToScreen.map(QPolygonF(m_cropRect));
        QPainterPath clipPath;
        clipPath.addPolygon(cropPoly);
        clipPath.closeSubpath();

        painter.save();
        painter.setClipPath(clipPath);
        painter.setTransform(m_sourceToScreen, true);
        painter.drawImage(QPointF(0.0, 0.0), m_sourceImage);
        painter.restore();

        // 裁減框外部壓暗遮罩
        QPainterPath outerPath;
        outerPath.addRect(QRectF(rect()));
        const QPainterPath dimPath = outerPath.subtracted(clipPath);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 115));
        painter.drawPath(dimPath);

        // 三等分參考線
        painter.setPen(QPen(QColor(255, 255, 255, 110), 1.0, Qt::DashLine));
        for (int i = 1; i <= 2; ++i) {
            const double fx = m_cropRect.left() + m_cropRect.width() * i / 3.0;
            const double fy = m_cropRect.top() + m_cropRect.height() * i / 3.0;
            painter.drawLine(m_sourceToScreen.map(QPointF(fx, m_cropRect.top())),
                             m_sourceToScreen.map(QPointF(fx, m_cropRect.bottom())));
            painter.drawLine(m_sourceToScreen.map(QPointF(m_cropRect.left(), fy)),
                             m_sourceToScreen.map(QPointF(m_cropRect.right(), fy)));
        }

        // 裁減框邊線
        painter.setPen(QPen(QColor(47, 128, 237), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPolygon(cropPoly);

        // 4 個角點與 4 個邊中點把手
        const QPointF handles[8] = {
            m_sourceToScreen.map(m_cropRect.topLeft()),
            m_sourceToScreen.map(QPointF(m_cropRect.center().x(), m_cropRect.top())),
            m_sourceToScreen.map(m_cropRect.topRight()),
            m_sourceToScreen.map(QPointF(m_cropRect.right(), m_cropRect.center().y())),
            m_sourceToScreen.map(m_cropRect.bottomRight()),
            m_sourceToScreen.map(QPointF(m_cropRect.center().x(), m_cropRect.bottom())),
            m_sourceToScreen.map(m_cropRect.bottomLeft()),
            m_sourceToScreen.map(QPointF(m_cropRect.left(), m_cropRect.center().y()))
        };

        for (int i = 0; i < 8; ++i) {
            const bool isCorner = (i % 2 == 0);
            painter.setPen(QPen(QColor(47, 128, 237), 1.6));
            painter.setBrush(QColor(255, 255, 255));
            if (isCorner) {
                painter.drawRect(QRectF(handles[i].x() - 5.0, handles[i].y() - 5.0, 10.0, 10.0));
            } else {
                painter.drawEllipse(handles[i], 4.5, 4.5);
            }
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton || m_sourceImage.isNull()) {
            return;
        }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPointF pos = event->position();
#else
        const QPointF pos = QPointF(event->pos());
#endif
        m_activeHandle = hitTestHandle(pos);
        m_dragStartCrop = m_cropRect;
        m_dragStartSourcePt = m_screenToSource.map(pos);
        if (m_activeHandle != HandleNone) {
            event->accept();
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (m_sourceImage.isNull()) {
            return;
        }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPointF pos = event->position();
#else
        const QPointF pos = QPointF(event->pos());
#endif
        if (m_activeHandle == HandleNone) {
            const int hover = hitTestHandle(pos);
            if (hover == HandleTL || hover == HandleBR) {
                setCursor(Qt::SizeFDiagCursor);
            } else if (hover == HandleTR || hover == HandleBL) {
                setCursor(Qt::SizeBDiagCursor);
            } else if (hover == HandleT || hover == HandleB) {
                setCursor(Qt::SizeVerCursor);
            } else if (hover == HandleL || hover == HandleR) {
                setCursor(Qt::SizeHorCursor);
            } else if (hover == HandleMove) {
                setCursor(Qt::SizeAllCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
            return;
        }

        const QPointF curSrc = m_screenToSource.map(pos);
        const double maxW = static_cast<double>(m_sourceImage.width());
        const double maxH = static_cast<double>(m_sourceImage.height());
        constexpr double kMinSize = 1.0;

        if (m_activeHandle == HandleMove) {
            const double w = m_dragStartCrop.width();
            const double h = m_dragStartCrop.height();
            const double dx = curSrc.x() - m_dragStartSourcePt.x();
            const double dy = curSrc.y() - m_dragStartSourcePt.y();
            const double newL = qBound(0.0, m_dragStartCrop.left() + dx, qMax(0.0, maxW - w));
            const double newT = qBound(0.0, m_dragStartCrop.top() + dy, qMax(0.0, maxH - h));
            m_cropRect = QRectF(newL, newT, w, h);
        } else {
            double l = m_dragStartCrop.left();
            double t = m_dragStartCrop.top();
            double r = m_dragStartCrop.right();
            double b = m_dragStartCrop.bottom();

            if (m_activeHandle == HandleTL || m_activeHandle == HandleL || m_activeHandle == HandleBL) {
                l = qBound(0.0, curSrc.x(), r - kMinSize);
            }
            if (m_activeHandle == HandleTR || m_activeHandle == HandleR || m_activeHandle == HandleBR) {
                r = qBound(l + kMinSize, curSrc.x(), maxW);
            }
            if (m_activeHandle == HandleTL || m_activeHandle == HandleT || m_activeHandle == HandleTR) {
                t = qBound(0.0, curSrc.y(), b - kMinSize);
            }
            if (m_activeHandle == HandleBL || m_activeHandle == HandleB || m_activeHandle == HandleBR) {
                b = qBound(t + kMinSize, curSrc.y(), maxH);
            }

            m_cropRect = QRectF(l, t, r - l, b - t);
        }
        update();
        if (m_onRectChanged) {
            m_onRectChanged(m_cropRect);
        }
        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_activeHandle != HandleNone) {
            m_activeHandle = HandleNone;
            event->accept();
        }
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_Escape && m_onCancel) {
            m_onCancel();
            event->accept();
            return;
        }
        QWidget::keyPressEvent(event);
    }

private:
    enum Handle {
        HandleNone = -1,
        HandleTL = 0,
        HandleT,
        HandleTR,
        HandleR,
        HandleBR,
        HandleB,
        HandleBL,
        HandleL,
        HandleMove
    };

    int hitTestHandle(const QPointF &screenPos) const
    {
        if (!m_cropRect.isValid() || m_cropRect.isEmpty()) {
            return HandleNone;
        }
        const QPointF handles[8] = {
            m_sourceToScreen.map(m_cropRect.topLeft()),
            m_sourceToScreen.map(QPointF(m_cropRect.center().x(), m_cropRect.top())),
            m_sourceToScreen.map(m_cropRect.topRight()),
            m_sourceToScreen.map(QPointF(m_cropRect.right(), m_cropRect.center().y())),
            m_sourceToScreen.map(m_cropRect.bottomRight()),
            m_sourceToScreen.map(QPointF(m_cropRect.center().x(), m_cropRect.bottom())),
            m_sourceToScreen.map(m_cropRect.bottomLeft()),
            m_sourceToScreen.map(QPointF(m_cropRect.left(), m_cropRect.center().y()))
        };
        double bestDist = 14.0;
        int bestIdx = HandleNone;
        for (int i = 0; i < 8; ++i) {
            const double d = QLineF(screenPos, handles[i]).length();
            if (d <= bestDist) {
                bestDist = d;
                bestIdx = i;
            }
        }
        if (bestIdx != HandleNone) {
            return bestIdx;
        }
        // 也支援直接按住 4 條邊線拖曳調整
        const QPointF tl = handles[HandleTL];
        const QPointF tr = handles[HandleTR];
        const QPointF br = handles[HandleBR];
        const QPointF bl = handles[HandleBL];
        auto distToSeg = [](const QPointF &p, const QPointF &a, const QPointF &b) -> double {
            const QPointF ab = b - a;
            const double len2 = ab.x() * ab.x() + ab.y() * ab.y();
            if (len2 < 1e-6) {
                return QLineF(p, a).length();
            }
            const double t = qBound(0.0, ((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / len2, 1.0);
            const QPointF proj = a + ab * t;
            return QLineF(p, proj).length();
        };
        const double edgeDists[4] = {
            distToSeg(screenPos, tl, tr),
            distToSeg(screenPos, tr, br),
            distToSeg(screenPos, br, bl),
            distToSeg(screenPos, bl, tl)
        };
        const int edgeHandles[4] = { HandleT, HandleR, HandleB, HandleL };
        double bestEdge = 10.0;
        for (int i = 0; i < 4; ++i) {
            if (edgeDists[i] <= bestEdge) {
                bestEdge = edgeDists[i];
                bestIdx = edgeHandles[i];
            }
        }
        if (bestIdx != HandleNone) {
            return bestIdx;
        }
        // 在裁減保留範圍內部按下時，可整塊拖曳移動裁減框
        const QPointF srcPt = m_screenToSource.map(screenPos);
        if (m_cropRect.contains(srcPt)) {
            return HandleMove;
        }
        return HandleNone;
    }

    QImage m_sourceImage;
    QTransform m_sourceToScreen;
    QTransform m_screenToSource;
    QRectF m_cropRect;
    QRectF m_dragStartCrop;
    QPointF m_dragStartSourcePt;
    int m_activeHandle = HandleNone;
    std::function<void(const QRectF &)> m_onRectChanged;
    std::function<void()> m_onCancel;
};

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
    ui->imageLabel->installEventFilter(this);
    ui->navigatorPreviewLabel->installEventFilter(this);
    ui->navigatorPreviewLabel->setMouseTracking(true);

    setupTooltipStyle();
    setupFallbackIcons();
    setupSettingsCornerButton();
    setupDropOverlay();
    setupSidebarAnimation();
    setupSidebarModes();
    setupElementEditToolbar();
    setupSelectionOverlay();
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
    connect(ui->addBackgroundButton, &QPushButton::clicked, this, &MainWindow::onAddBackgroundClicked);
    connect(m_opacitySlider, &QSlider::sliderPressed, this, &MainWindow::onElementOpacitySliderPressed);
    connect(m_opacitySlider, &QSlider::valueChanged, this, &MainWindow::onElementOpacityChanged);
    connect(m_opacitySlider, &QSlider::sliderReleased, this, &MainWindow::onElementOpacitySliderReleased);
    connect(m_cropElementButton, &QToolButton::clicked, this, &MainWindow::onCropElementClicked);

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

QIcon MainWindow::createDragHandleIcon() const
{
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(QColor(170, 170, 178));
    pen.setWidthF(1.6);
    pen.setCapStyle(Qt::RoundCap);
    painter.setPen(pen);

    // 兩條水平線拖曳識別符號
    painter.drawLine(QPointF(3.0, 5.5), QPointF(13.0, 5.5));
    painter.drawLine(QPointF(3.0, 10.5), QPointF(13.0, 10.5));

    return QIcon(pixmap);
}

QIcon MainWindow::createEyeOpenIcon() const
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(QColor(255, 255, 255));
    pen.setWidthF(1.7);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    // 張開的眼睛外框
    QPainterPath eyePath;
    eyePath.moveTo(2.5, 12.0);
    eyePath.quadTo(12.0, 4.5, 21.5, 12.0);
    eyePath.quadTo(12.0, 19.5, 2.5, 12.0);
    painter.drawPath(eyePath);

    // 瞳孔
    painter.setBrush(QColor(255, 255, 255));
    painter.drawEllipse(QPointF(12.0, 12.0), 2.8, 2.8);

    return QIcon(pixmap);
}

QIcon MainWindow::createEyeClosedIcon() const
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(QColor(135, 135, 142));
    pen.setWidthF(1.7);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    // 閉合的眼瞼弧線與短睫毛
    QPainterPath lidPath;
    lidPath.moveTo(3.0, 11.0);
    lidPath.quadTo(12.0, 16.5, 21.0, 11.0);
    painter.drawPath(lidPath);

    painter.drawLine(QPointF(6.5, 13.8), QPointF(5.2, 16.2));
    painter.drawLine(QPointF(12.0, 14.6), QPointF(12.0, 17.4));
    painter.drawLine(QPointF(17.5, 13.8), QPointF(18.8, 16.2));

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

QIcon MainWindow::createRotateIcon() const
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(QColor(255, 255, 255));
    pen.setWidthF(1.9);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    // 環狀圓弧箭頭（約 270 度）
    const QRectF arcRect(4.5, 4.5, 15.0, 15.0);
    painter.drawArc(arcRect, 45 * 16, 270 * 16);

    QPolygonF arrow;
    arrow << QPointF(17.5, 6.8) << QPointF(20.2, 10.2) << QPointF(15.2, 10.4);
    painter.setBrush(QColor(255, 255, 255));
    painter.setPen(Qt::NoPen);
    painter.drawPolygon(arrow);

    return QIcon(pixmap);
}

QIcon MainWindow::createMoveIcon() const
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

    // 十字雙軸線
    painter.drawLine(QPointF(12.0, 3.5), QPointF(12.0, 20.5));
    painter.drawLine(QPointF(3.5, 12.0), QPointF(20.5, 12.0));

    // 上下左右四端箭頭
    painter.drawLine(QPointF(12.0, 3.5), QPointF(9.5, 6.2));
    painter.drawLine(QPointF(12.0, 3.5), QPointF(14.5, 6.2));
    painter.drawLine(QPointF(12.0, 20.5), QPointF(9.5, 17.8));
    painter.drawLine(QPointF(12.0, 20.5), QPointF(14.5, 17.8));
    painter.drawLine(QPointF(3.5, 12.0), QPointF(6.2, 9.5));
    painter.drawLine(QPointF(3.5, 12.0), QPointF(6.2, 14.5));
    painter.drawLine(QPointF(20.5, 12.0), QPointF(17.8, 9.5));
    painter.drawLine(QPointF(20.5, 12.0), QPointF(17.8, 14.5));

    return QIcon(pixmap);
}

QIcon MainWindow::createOpacityIcon() const
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 外圈與半填滿圓形表示透明度
    QPen pen(QColor(235, 235, 240));
    pen.setWidthF(1.7);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(12.0, 12.0), 7.5, 7.5);

    QPainterPath half;
    half.moveTo(12.0, 4.5);
    half.arcTo(QRectF(4.5, 4.5, 15.0, 15.0), 90.0, 180.0);
    half.closeSubpath();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(235, 235, 240));
    painter.drawPath(half);

    return QIcon(pixmap);
}

QIcon MainWindow::createCropIcon() const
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

    // 交錯裁減框線
    painter.drawLine(QPointF(7.0, 3.5), QPointF(7.0, 17.0));
    painter.drawLine(QPointF(7.0, 17.0), QPointF(20.5, 17.0));
    painter.drawLine(QPointF(3.5, 7.0), QPointF(17.0, 7.0));
    painter.drawLine(QPointF(17.0, 7.0), QPointF(17.0, 20.5));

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

    // 在縮放控制列左側建立鼠標 X/Y 座標指示標籤
    m_cursorCoordLabel = new QLabel(QStringLiteral("X: --, Y: --"), ui->zoomBarWidget);
    m_cursorCoordLabel->setMinimumWidth(110);
    m_cursorCoordLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_cursorCoordLabel->setStyleSheet(QStringLiteral(
        "QLabel {"
        "    background-color: transparent;"
        "    color: #d4d4d8;"
        "    font-size: 12px;"
        "    padding: 0px 4px;"
        "}"
        ));
    if (ui->zoomBarLayout) {
        ui->zoomBarLayout->insertWidget(0, m_cursorCoordLabel);
    }

    ui->imageScrollArea->viewport()->setMouseTracking(true);
    ui->imageLabel->setMouseTracking(true);
}

void MainWindow::updateCursorCoordPosition()
{
    // 已改為內嵌於 ui->zoomBarLayout 左側，由版面自動對齊排版
}

void MainWindow::setupElementEditToolbar()
{
    if (ui->sidebarPlaceholderLabel) {
        ui->sidebarPlaceholderLabel->hide();
    }

    // 「編輯元素」固定容器（置於右側側欄「編輯元素」頁面，由上而下：元素容器、裁減按鈕、透明度）
    m_elementEditContainer = new QFrame(ui->otherModePage);
    m_elementEditContainer->setObjectName(QStringLiteral("elementEditContainer"));
    m_elementEditContainer->setStyleSheet(QStringLiteral(
        "QFrame#elementEditContainer {"
        "    background-color: #252526;"
        "    border: 1px solid #3c3c3c;"
        "    border-radius: 6px;"
        "}"
        "QLabel { color: #e0e0e0; background: transparent; border: none; }"
        "QToolButton { background-color: #3a3a3d; color: #ffffff; border: 1px solid #4e4e52; border-radius: 5px; padding: 4px 8px; }"
        "QToolButton:hover { background-color: #505054; }"
        "QToolButton:disabled { background-color: #2e2e30; color: #777777; border-color: #3a3a3c; }"
        ));

    auto *editLayout = new QVBoxLayout(m_elementEditContainer);
    editLayout->setContentsMargins(7, 7, 7, 7);
    editLayout->setSpacing(7);

    m_elementEditTitleLabel = new QLabel(QStringLiteral("編輯元素"), m_elementEditContainer);
    m_elementEditTitleLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #ffffff; font-size: 12px;"));
    editLayout->addWidget(m_elementEditTitleLabel);

    // 1. 「元素」固定容器（置於「編輯元素」固定容器內最上方）
    m_elementInfoContainer = new QFrame(m_elementEditContainer);
    m_elementInfoContainer->setObjectName(QStringLiteral("elementInfoContainer"));
    m_elementInfoContainer->setStyleSheet(QStringLiteral(
        "QFrame#elementInfoContainer {"
        "    background-color: #1f1f21;"
        "    border: 1px solid #38383c;"
        "    border-radius: 5px;"
        "}"
        "QLabel { color: #d4d4d4; background: transparent; border: none; font-size: 11px; }"
        ));

    auto *infoLayout = new QVBoxLayout(m_elementInfoContainer);
    infoLayout->setContentsMargins(6, 6, 6, 6);
    infoLayout->setSpacing(4);

    m_elementInfoTitleLabel = new QLabel(QStringLiteral("元素"), m_elementInfoContainer);
    m_elementInfoTitleLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #ffffff; font-size: 11px;"));
    infoLayout->addWidget(m_elementInfoTitleLabel);

    m_elementPivotWidget = new ElementPivotWidget(m_elementInfoContainer);
    m_elementPivotWidget->setPivotCallback([this](const QPointF &pivot) {
        setActiveLayerPivot(pivot);
    });
    infoLayout->addWidget(m_elementPivotWidget);

    m_pivotCoordLabel = new QLabel(QStringLiteral("軸心座標: --"), m_elementInfoContainer);
    infoLayout->addWidget(m_pivotCoordLabel);

    m_relativeBgCenterLabel = new QLabel(QStringLiteral("相對背景中心位置: --"), m_elementInfoContainer);
    m_relativeBgCenterLabel->setWordWrap(true);
    infoLayout->addWidget(m_relativeBgCenterLabel);

    m_elementAngleLabel = new QLabel(QStringLiteral("角度: --"), m_elementInfoContainer);
    m_elementSizeLabel = new QLabel(QStringLiteral("大小: --"), m_elementInfoContainer);
    infoLayout->addWidget(m_elementAngleLabel);
    infoLayout->addWidget(m_elementSizeLabel);

    editLayout->addWidget(m_elementInfoContainer);

    // 2. 裁減按鈕（位於「元素」容器下方、透明度上方）
    m_cropElementButton = new QToolButton(m_elementEditContainer);
    m_cropElementButton->setIcon(createCropIcon());
    m_cropElementButton->setIconSize(QSize(15, 15));
    m_cropElementButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_cropElementButton->setText(QStringLiteral("裁減"));
    m_cropElementButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    editLayout->addWidget(m_cropElementButton);

    // 3. 透明度滑塊列（位於最下方）
    auto *toolsRow = new QHBoxLayout();
    toolsRow->setDirection(QBoxLayout::LeftToRight);
    toolsRow->setContentsMargins(0, 0, 0, 0);
    toolsRow->setSpacing(6);

    m_opacityIconLabel = new QLabel(m_elementEditContainer);
    m_opacityIconLabel->setPixmap(createOpacityIcon().pixmap(16, 16));
    m_opacityIconLabel->setFixedSize(18, 18);
    m_opacityIconLabel->setAlignment(Qt::AlignCenter);

    m_opacitySlider = new QSlider(Qt::Horizontal, m_elementEditContainer);
    m_opacitySlider->setRange(0, 100);
    m_opacitySlider->setValue(100);

    m_opacityPercentLabel = new QLabel(QStringLiteral("100%"), m_elementEditContainer);
    m_opacityPercentLabel->setFixedWidth(36);
    m_opacityPercentLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    toolsRow->addWidget(m_opacityIconLabel);
    toolsRow->addWidget(m_opacitySlider, 1);
    toolsRow->addWidget(m_opacityPercentLabel);
    editLayout->addLayout(toolsRow);

    m_toolsScrollArea = new QScrollArea(ui->otherModePage);
    m_toolsScrollArea->setWidgetResizable(true);
    m_toolsScrollArea->setFrameShape(QFrame::NoFrame);
    m_toolsScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_toolsScrollArea->setStyleSheet(QStringLiteral(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        "QScrollBar:vertical { background: #1e1e1e; width: 6px; margin: 0px; }"
        "QScrollBar::handle:vertical { background: #4e4e52; border-radius: 3px; min-height: 20px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
        ));

    auto *scrollContent = new QWidget(m_toolsScrollArea);
    auto *scrollLayout = new QVBoxLayout(scrollContent);
    scrollLayout->setContentsMargins(0, 0, 2, 0);
    scrollLayout->setSpacing(6);
    scrollLayout->addWidget(m_elementEditContainer);
    scrollLayout->addStretch(1);
    m_toolsScrollArea->setWidget(scrollContent);

    if (ui->otherModeLayout) {
        if (ui->otherModeBottomSpacer) {
            ui->otherModeLayout->removeItem(ui->otherModeBottomSpacer);
        }
        ui->otherModeLayout->insertWidget(0, m_toolsScrollArea, 1);
    }
}

void MainWindow::setupSelectionOverlay()
{
    m_selectionBoxFrame = new QFrame(ui->imageLabel);
    m_selectionBoxFrame->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_selectionBoxFrame->setStyleSheet(QStringLiteral(
        "QFrame {"
        "    background-color: transparent;"
        "    border: 2px solid #2f80ed;"
        "}"
        ));
    m_selectionBoxFrame->hide();

    m_elementHandlesBar = new QWidget(ui->imageLabel);
    m_elementHandlesBar->setStyleSheet(QStringLiteral(
        "QWidget {"
        "    background-color: rgba(37, 37, 40, 235);"
        "    border: 1px solid #2f80ed;"
        "    border-radius: 6px;"
        "}"
        "QToolButton {"
        "    background-color: transparent;"
        "    border: none;"
        "    border-radius: 4px;"
        "    padding: 2px;"
        "}"
        "QToolButton:hover {"
        "    background-color: rgba(47, 128, 237, 80);"
        "}"
        ));

    auto *barLayout = new QHBoxLayout(m_elementHandlesBar);
    barLayout->setContentsMargins(4, 3, 4, 3);
    barLayout->setSpacing(4);

    m_rotateHandleButton = new QToolButton(m_elementHandlesBar);
    m_rotateHandleButton->setIcon(createRotateIcon());
    m_rotateHandleButton->setIconSize(QSize(16, 16));
    m_rotateHandleButton->setFixedSize(24, 24);
    m_rotateHandleButton->setCursor(Qt::OpenHandCursor);
    m_rotateHandleButton->installEventFilter(this);

    m_moveHandleButton = new QToolButton(m_elementHandlesBar);
    m_moveHandleButton->setIcon(createMoveIcon());
    m_moveHandleButton->setIconSize(QSize(16, 16));
    m_moveHandleButton->setFixedSize(24, 24);
    m_moveHandleButton->setCursor(Qt::SizeAllCursor);
    m_moveHandleButton->installEventFilter(this);

    m_cropHandleButton = new QToolButton(m_elementHandlesBar);
    m_cropHandleButton->setIcon(createCropIcon());
    m_cropHandleButton->setIconSize(QSize(16, 16));
    m_cropHandleButton->setFixedSize(24, 24);
    m_cropHandleButton->setCursor(Qt::PointingHandCursor);
    connect(m_cropHandleButton, &QToolButton::clicked, this, &MainWindow::onCropElementClicked);

    barLayout->addWidget(m_rotateHandleButton);
    barLayout->addWidget(m_moveHandleButton);
    barLayout->addWidget(m_cropHandleButton);
    m_elementHandlesBar->adjustSize();
    m_elementHandlesBar->hide();

    // 水平與垂直對齊特殊點參考線（紅色）
    m_hSnapGuideLine = new QFrame(ui->imageLabel);
    m_hSnapGuideLine->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_hSnapGuideLine->setFixedHeight(1);
    m_hSnapGuideLine->setStyleSheet(QStringLiteral("background-color: #ff3b30; border: none;"));
    m_hSnapGuideLine->hide();

    m_vSnapGuideLine = new QFrame(ui->imageLabel);
    m_vSnapGuideLine->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_vSnapGuideLine->setFixedWidth(1);
    m_vSnapGuideLine->setStyleSheet(QStringLiteral("background-color: #ff3b30; border: none;"));
    m_vSnapGuideLine->hide();

    // 旋轉特殊角雙對齊線覆蓋層與即時旋轉角度浮動徽章
    m_rotateGuideOverlay = new RotateGuideOverlay(ui->imageLabel);

    m_workspacePivotOverlay = new WorkspacePivotOverlay(ui->imageLabel);

    m_rotateAngleBadge = new QLabel(ui->imageLabel);
    m_rotateAngleBadge->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_rotateAngleBadge->setAlignment(Qt::AlignCenter);
    m_rotateAngleBadge->setStyleSheet(QStringLiteral(
        "QLabel {"
        "    background-color: rgba(30, 30, 34, 240);"
        "    color: #ffffff;"
        "    border: 1px solid #2f80ed;"
        "    border-radius: 5px;"
        "    padding: 2px 7px;"
        "    font-size: 11px;"
        "    font-weight: bold;"
        "}"
        ));
    m_rotateAngleBadge->hide();

    // 點擊旋轉按鈕時於其上方顯示的目前角度輸入與「更新基準角度」彈出列
    m_rotatePopover = new QFrame(ui->imageLabel);
    m_rotatePopover->setStyleSheet(QStringLiteral(
        "QFrame {"
        "    background-color: rgba(37, 37, 40, 242);"
        "    border: 1px solid #2f80ed;"
        "    border-radius: 6px;"
        "}"
        "QDoubleSpinBox { background-color: #1e1e1e; color: #ffffff; border: 1px solid #4e4e52; border-radius: 4px; padding: 2px 4px; }"
        "QPushButton { background-color: #3a3a3d; color: #ffffff; border: 1px solid #4e4e52; border-radius: 4px; padding: 3px 8px; font-size: 11px; }"
        "QPushButton:hover { background-color: #505054; }"
        ));

    auto *popLayout = new QHBoxLayout(m_rotatePopover);
    popLayout->setContentsMargins(6, 4, 6, 4);
    popLayout->setSpacing(6);

    m_angleInputSpin = new QDoubleSpinBox(m_rotatePopover);
    m_angleInputSpin->setRange(-360.0, 360.0);
    m_angleInputSpin->setDecimals(1);
    m_angleInputSpin->setSingleStep(5.0);
    m_angleInputSpin->setSuffix(QStringLiteral("°"));
    m_angleInputSpin->setFixedWidth(78);
    m_angleInputSpin->installEventFilter(this);

    m_updateBaseAngleButton = new QPushButton(QStringLiteral("更新基準角度"), m_rotatePopover);

    popLayout->addWidget(m_angleInputSpin);
    popLayout->addWidget(m_updateBaseAngleButton);
    m_rotatePopover->adjustSize();
    m_rotatePopover->hide();

    connect(m_angleInputSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onAngleInputChanged);
    connect(m_updateBaseAngleButton, &QPushButton::clicked,
            this, &MainWindow::onUpdateBaseAngleClicked);

    // 互動式裁減覆蓋層與「確定／取消」浮動按鈕列
    m_cropOverlay = new ElementCropOverlay(ui->imageLabel);
    m_cropOverlay->setRectChangedCallback([this](const QRectF &) {
        updateCropOverlayGeometry();
    });
    m_cropOverlay->setCancelCallback([this]() {
        onCancelCropClicked();
    });

    m_cropActionBar = new QWidget(ui->imageLabel);
    m_cropActionBar->setStyleSheet(QStringLiteral(
        "QWidget {"
        "    background-color: rgba(37, 37, 40, 240);"
        "    border: 1px solid #2f80ed;"
        "    border-radius: 6px;"
        "}"
        "QPushButton {"
        "    background-color: #3a3a3d;"
        "    color: #ffffff;"
        "    border: 1px solid #4e4e52;"
        "    border-radius: 4px;"
        "    padding: 4px 12px;"
        "    font-size: 12px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #505054; }"
        "QPushButton#confirmCropBtn { background-color: #2f80ed; border-color: #2f80ed; }"
        "QPushButton#confirmCropBtn:hover { background-color: #3d8ef7; }"
        ));
    auto *cropBarLayout = new QHBoxLayout(m_cropActionBar);
    cropBarLayout->setContentsMargins(6, 4, 6, 4);
    cropBarLayout->setSpacing(6);

    m_confirmCropButton = new QPushButton(QStringLiteral("確定"), m_cropActionBar);
    m_confirmCropButton->setObjectName(QStringLiteral("confirmCropBtn"));
    m_cancelCropButton = new QPushButton(QStringLiteral("取消"), m_cropActionBar);

    cropBarLayout->addWidget(m_confirmCropButton);
    cropBarLayout->addWidget(m_cancelCropButton);
    m_cropActionBar->adjustSize();
    m_cropActionBar->hide();

    connect(m_confirmCropButton, &QPushButton::clicked,
            this, &MainWindow::onConfirmCropClicked);
    connect(m_cancelCropButton, &QPushButton::clicked,
            this, &MainWindow::onCancelCropClicked);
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
    finalizePendingLayerDrop();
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
    if (m_elementEditTitleLabel) {
        m_elementEditTitleLabel->setText(localizedText(QStringLiteral("編輯元素"), QStringLiteral("Edit Element")));
    }
    if (m_opacityIconLabel) {
        m_opacityIconLabel->setToolTip(localizedText(QStringLiteral("透明度"), QStringLiteral("Opacity")));
    }
    if (m_opacitySlider) {
        m_opacitySlider->setToolTip(localizedText(QStringLiteral("調整選取元素透明度 (0% - 100%)"), QStringLiteral("Adjust element opacity (0% - 100%)")));
    }
    if (m_cropElementButton) {
        m_cropElementButton->setText(localizedText(QStringLiteral("裁減"), QStringLiteral("Crop")));
        m_cropElementButton->setToolTip(localizedText(QStringLiteral("裁減選取的元素"), QStringLiteral("Crop selected element")));
    }
    if (m_elementInfoTitleLabel) {
        m_elementInfoTitleLabel->setText(localizedText(QStringLiteral("元素"), QStringLiteral("Element")));
    }
    if (m_rotateHandleButton) {
        m_rotateHandleButton->setToolTip(localizedText(QStringLiteral("拖曳旋轉元素"), QStringLiteral("Drag to rotate element")));
    }
    if (m_moveHandleButton) {
        m_moveHandleButton->setToolTip(localizedText(QStringLiteral("拖曳移動元素"), QStringLiteral("Drag to move element")));
    }
    if (m_cropHandleButton) {
        m_cropHandleButton->setToolTip(localizedText(QStringLiteral("裁減元素"), QStringLiteral("Crop element")));
    }
    if (m_angleInputSpin) {
        m_angleInputSpin->setToolTip(localizedText(QStringLiteral("輸入相對於基準角度的旋轉度數"), QStringLiteral("Enter rotation angle relative to base")));
    }
    if (m_updateBaseAngleButton) {
        m_updateBaseAngleButton->setText(localizedText(QStringLiteral("更新基準角度"), QStringLiteral("Update Base Angle")));
    }
    if (m_confirmCropButton) {
        m_confirmCropButton->setText(localizedText(QStringLiteral("確定"), QStringLiteral("Confirm")));
    }
    if (m_cancelCropButton) {
        m_cancelCropButton->setText(localizedText(QStringLiteral("取消"), QStringLiteral("Cancel")));
    }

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
    ui->otherModeButton->setText(localizedText(QStringLiteral("工具"), QStringLiteral("Tools")));
    ui->existingLayersTitleLabel->setText(localizedText(QStringLiteral("現有圖層"), QStringLiteral("Current Layers")));
    ui->addLayerButton->setText(localizedText(QStringLiteral("新增圖層"), QStringLiteral("Add Layer")));
    ui->addBackgroundButton->setText(
        m_hasBackground
            ? localizedText(QStringLiteral("移除背景"), QStringLiteral("Remove Background"))
            : localizedText(QStringLiteral("新增背景"), QStringLiteral("Add Background")));
    ui->sidebarPlaceholderLabel->setText(localizedText(
        QStringLiteral("此處可放置影像調整參數或 AI 功能面板。"),
        QStringLiteral("Place image adjustment controls or AI tools here.")));
    ui->sidebarToggleButton->setToolTip(
        m_isSidebarOpen
            ? localizedText(QStringLiteral("關閉側欄"), QStringLiteral("Close Sidebar"))
            : localizedText(QStringLiteral("開啟側欄"), QStringLiteral("Open Sidebar")));

    if (m_hasBackground && !m_isBackgroundCustomName) {
        m_backgroundName = localizedText(QStringLiteral("背景"), QStringLiteral("Background"));
    }
    renumberDefaultLayerNames();
    rebuildLayerListUI();

    if (m_currentPixmap.isNull()) {
        updateEmptyWorkspacePrompt();
        ui->navigatorPreviewLabel->setPixmap(QPixmap());
        ui->navigatorPreviewLabel->setText(localizedText(
            QStringLiteral("尚無影像"),
            QStringLiteral("No Image")));
    }

    updateWindowTitle();
    updateElementInfoPanel();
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

void MainWindow::updateEmptyWorkspacePrompt()
{
    updateSelectionOverlay();
    if (!m_currentPixmap.isNull()) {
        ui->imageLabel->unsetCursor();
        return;
    }

    ui->imageLabel->setPixmap(QPixmap());
    if (m_layers.isEmpty() && !m_hasBackground) {
        ui->imageLabel->setText(localizedText(
            QStringLiteral("影像工作區\n點一下加入背景"),
            QStringLiteral("Image Workspace\nClick to Add Background")));
        ui->imageLabel->setCursor(Qt::PointingHandCursor);
    } else {
        ui->imageLabel->setText(localizedText(
            QStringLiteral("影像工作區（請透過 檔案 -> 開啟 或直接拖曳圖片至此）"),
            QStringLiteral("Image Workspace (Open via File -> Open or drag & drop an image here)")));
        ui->imageLabel->unsetCursor();
    }
}

QRectF MainWindow::backgroundContentRect() const
{
    if (!m_hasBackground || !m_backgroundSize.isValid() || m_backgroundSize.isEmpty()) {
        QRectF unionRect;
        for (const LayerItem &layer : std::as_const(m_layers)) {
            if (!layer.visible || layer.image.isNull()) {
                continue;
            }
            const QRectF bounds = layerCanvasRect(layer);
            if (!bounds.isValid() || bounds.isEmpty()) {
                continue;
            }
            unionRect = unionRect.isValid() ? unionRect.united(bounds) : bounds;
        }
        return unionRect;
    }

    if (m_backgroundImage.isNull()) {
        return QRectF(QPointF(0.0, 0.0), QSizeF(m_backgroundSize));
    }

    const qint64 key = m_backgroundImage.cacheKey();
    if (key == m_cachedBgKey && m_cachedBgSize == m_backgroundSize && m_cachedBgContentRect.isValid()) {
        return m_cachedBgContentRect;
    }

    const QImage img = (m_backgroundImage.format() == QImage::Format_ARGB32 ||
                        m_backgroundImage.format() == QImage::Format_ARGB32_Premultiplied)
                           ? m_backgroundImage
                           : m_backgroundImage.convertToFormat(QImage::Format_ARGB32);

    const int w = img.width();
    const int h = img.height();
    int minX = w;
    int minY = h;
    int maxX = -1;
    int maxY = -1;

    for (int y = 0; y < h; ++y) {
        const QRgb *row = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            if (qAlpha(row[x]) > 8) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        }
    }

    QRectF result;
    if (maxX >= minX && maxY >= minY && w > 0 && h > 0) {
        const double sx = static_cast<double>(m_backgroundSize.width()) / w;
        const double sy = static_cast<double>(m_backgroundSize.height()) / h;
        result = QRectF(minX * sx, minY * sy, (maxX - minX + 1) * sx, (maxY - minY + 1) * sy);
    } else {
        result = QRectF(QPointF(0.0, 0.0), QSizeF(m_backgroundSize));
    }

    m_cachedBgKey = key;
    m_cachedBgSize = m_backgroundSize;
    m_cachedBgContentRect = result;
    return result;
}

QTransform MainWindow::layerTransform(const LayerItem &layer) const
{
    if (layer.image.isNull()) {
        return QTransform();
    }

    const QPointF localPivot(
        layer.image.width() * layer.pivotNormalized.x(),
        layer.image.height() * layer.pivotNormalized.y());
    const QPointF canvasPivot = layer.offset + localPivot;

    QTransform transform;
    transform.translate(canvasPivot.x(), canvasPivot.y());
    transform.rotate(layer.rotation);
    transform.translate(-localPivot.x(), -localPivot.y());
    return transform;
}

QPointF MainWindow::layerPivotCanvasPos(const LayerItem &layer) const
{
    return layer.offset + QPointF(
               layer.image.width() * layer.pivotNormalized.x(),
               layer.image.height() * layer.pivotNormalized.y());
}

QRectF MainWindow::layerCanvasRect(const LayerItem &layer) const
{
    if (layer.image.isNull()) {
        return QRectF();
    }

    const QRectF localRect(0.0, 0.0, layer.image.width(), layer.image.height());
    if (qFuzzyIsNull(layer.rotation)) {
        return QRectF(layer.offset, QSizeF(layer.image.size()));
    }

    return layerTransform(layer).mapRect(localRect);
}

int MainWindow::hitTestLayerAtLabelPos(const QPointF &labelPos) const
{
    if (m_currentPixmap.isNull() || m_displayedImageSize.isEmpty()) {
        return -1;
    }

    const double effectiveScale = m_baseScale * m_zoomFactor;
    if (effectiveScale <= 0.0) {
        return -1;
    }

    const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
    const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;
    const QPointF canvasPos(
        (labelPos.x() - pixmapOffsetX) / effectiveScale + m_canvasOrigin.x(),
        (labelPos.y() - pixmapOffsetY) / effectiveScale + m_canvasOrigin.y());

    int fallbackHit = -1;
    for (int i = m_layers.size() - 1; i >= 0; --i) {
        const LayerItem &layer = m_layers.at(i);
        if (!layer.visible || layer.image.isNull() || layer.opacity <= 0.0) {
            continue;
        }

        const QTransform transform = layerTransform(layer);
        const QPointF localPt = transform.inverted().map(canvasPos);
        if (!QRectF(0.0, 0.0, layer.image.width(), layer.image.height()).contains(localPt)) {
            continue;
        }

        const QPoint pixelPt(qBound(0, qFloor(localPt.x()), layer.image.width() - 1),
                             qBound(0, qFloor(localPt.y()), layer.image.height() - 1));
        if (qAlpha(layer.image.pixel(pixelPt)) > 0) {
            return i;
        }
        if (fallbackHit < 0) {
            fallbackHit = i;
        }
    }
    return fallbackHit;
}

void MainWindow::updateSelectionOverlay()
{
    if (!m_selectionBoxFrame || !m_elementHandlesBar) {
        return;
    }

    if (m_isCroppingElement) {
        m_selectionBoxFrame->hide();
        m_elementHandlesBar->hide();
        hideRotateAnglePopover();
        updateCropOverlayGeometry();
        return;
    }

    if (m_currentPixmap.isNull() || m_displayedImageSize.isEmpty() ||
        m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        m_selectionBoxFrame->hide();
        m_elementHandlesBar->hide();
        hideRotateAnglePopover();
        return;
    }

    const LayerItem &layer = m_layers.at(m_activeLayerIndex);
    if (!layer.visible || layer.image.isNull()) {
        m_selectionBoxFrame->hide();
        m_elementHandlesBar->hide();
        hideRotateAnglePopover();
        return;
    }

    const QRectF canvasRect = layerCanvasRect(layer);
    if (!canvasRect.isValid() || canvasRect.isEmpty()) {
        m_selectionBoxFrame->hide();
        m_elementHandlesBar->hide();
        return;
    }

    const double effectiveScale = m_baseScale * m_zoomFactor;
    const double scaleX = (m_currentPixmap.width() > 0)
                              ? static_cast<double>(m_displayedImageSize.width()) / m_currentPixmap.width()
                              : effectiveScale;
    const double scaleY = (m_currentPixmap.height() > 0)
                              ? static_cast<double>(m_displayedImageSize.height()) / m_currentPixmap.height()
                              : effectiveScale;
    const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
    const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;

    const QRect boxRect(
        qRound(pixmapOffsetX + (canvasRect.x() - m_canvasOrigin.x()) * scaleX),
        qRound(pixmapOffsetY + (canvasRect.y() - m_canvasOrigin.y()) * scaleY),
        qMax(6, qRound(canvasRect.width() * scaleX)),
        qMax(6, qRound(canvasRect.height() * scaleY)));

    m_selectionBoxFrame->setGeometry(boxRect);
    m_selectionBoxFrame->show();
    m_selectionBoxFrame->raise();

    m_elementHandlesBar->adjustSize();
    const int barW = m_elementHandlesBar->width();
    const int barH = m_elementHandlesBar->height();
    const int maxX = qMax(0, ui->imageLabel->width() - barW);
    const int maxY = qMax(0, ui->imageLabel->height() - barH);
    const int barX = qBound(0, boxRect.center().x() - barW / 2, maxX);
    const int barY = qBound(0, boxRect.top() - barH - 6, maxY);

    m_elementHandlesBar->move(barX, barY);
    m_elementHandlesBar->show();
    m_elementHandlesBar->raise();

    if (m_rotatePopover && m_rotatePopover->isVisible() && m_rotateHandleButton) {
        const QPoint btnCenterInLabel = m_elementHandlesBar->mapTo(ui->imageLabel, m_rotateHandleButton->geometry().center());
        const QPoint btnTopInLabel = m_elementHandlesBar->mapTo(ui->imageLabel, m_rotateHandleButton->geometry().topLeft());
        m_rotatePopover->adjustSize();
        const int popX = qBound(0, btnCenterInLabel.x() - m_rotatePopover->width() / 2,
                                qMax(0, ui->imageLabel->width() - m_rotatePopover->width()));
        const int popY = qBound(0, btnTopInLabel.y() - m_rotatePopover->height() - 6,
                                qMax(0, ui->imageLabel->height() - m_rotatePopover->height()));
        m_rotatePopover->move(popX, popY);
        m_rotatePopover->raise();
    }

    if (m_workspacePivotOverlay && m_workspacePivotOverlay->isVisible() && !m_displayedImageSize.isEmpty()) {
        const QTransform t = layerTransform(layer);
        QVector<QPointF> pts;
        QVector<QPointF> normPts;
        int activeIdx = 4;
        static constexpr double kCoords[3] = {0.0, 0.5, 1.0};
        int idx = 0;
        for (double py : kCoords) {
            for (double px : kCoords) {
                const QPointF canvasPt = t.map(QPointF(layer.image.width() * px, layer.image.height() * py));
                pts.append(QPointF(pixmapOffsetX + (canvasPt.x() - m_canvasOrigin.x()) * scaleX,
                                   pixmapOffsetY + (canvasPt.y() - m_canvasOrigin.y()) * scaleY));
                normPts.append(QPointF(px, py));
                if (qFuzzyCompare(px + 1.0, layer.pivotNormalized.x() + 1.0) &&
                    qFuzzyCompare(py + 1.0, layer.pivotNormalized.y() + 1.0)) {
                    activeIdx = idx;
                }
                ++idx;
            }
        }
        m_workspacePivotOverlay->setPoints(true, pts, normPts, activeIdx);
    }
}

void MainWindow::setActiveLayerPivot(const QPointF &newPivotNormalized)
{
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    LayerItem &layer = m_layers[m_activeLayerIndex];
    if (qFuzzyCompare(layer.pivotNormalized.x() + 1.0, newPivotNormalized.x() + 1.0) &&
        qFuzzyCompare(layer.pivotNormalized.y() + 1.0, newPivotNormalized.y() + 1.0)) {
        return;
    }

    pushUndoSnapshot();

    if (!layer.image.isNull() && !qFuzzyIsNull(layer.rotation)) {
        const QTransform oldT = layerTransform(layer);
        const QPointF newLocalPivot(
            layer.image.width() * newPivotNormalized.x(),
            layer.image.height() * newPivotNormalized.y());
        const QPointF worldPt = oldT.map(newLocalPivot);
        layer.offset = worldPt - newLocalPivot;
    }
    layer.pivotNormalized = newPivotNormalized;

    composeAndRefresh();
    updateImageDisplay(true);
    updateSelectionOverlay();
    updateElementInfoPanel();
    updateActionStates();
}

void MainWindow::updateElementInfoPanel()
{
    const bool hasElement = (m_activeLayerIndex >= 0 &&
                             m_activeLayerIndex < m_layers.size() &&
                             m_layers.at(m_activeLayerIndex).visible &&
                             !m_layers.at(m_activeLayerIndex).image.isNull());

    if (!hasElement) {
        if (m_elementPivotWidget) {
            m_elementPivotWidget->setElementData(
                QImage(), QPointF(0.5, 0.5), false,
                localizedText(QStringLiteral("未選取元素"), QStringLiteral("No element selected")));
        }
        if (m_pivotCoordLabel) {
            m_pivotCoordLabel->setText(localizedText(QStringLiteral("軸心座標: --"), QStringLiteral("Pivot XY: --")));
        }
        if (m_relativeBgCenterLabel) {
            m_relativeBgCenterLabel->setText(localizedText(
                QStringLiteral("相對背景中心位置: --"),
                QStringLiteral("Rel. to Bg Center: --")));
        }
        if (m_elementAngleLabel) {
            m_elementAngleLabel->setText(localizedText(QStringLiteral("角度: --"), QStringLiteral("Angle: --")));
        }
        if (m_elementSizeLabel) {
            m_elementSizeLabel->setText(localizedText(QStringLiteral("大小: --"), QStringLiteral("Size: --")));
        }
        return;
    }

    const LayerItem &layer = m_layers.at(m_activeLayerIndex);
    if (m_elementPivotWidget) {
        m_elementPivotWidget->setElementData(
            layer.image, layer.pivotNormalized, true, QString());
    }

    const QPointF pivotPos = layerPivotCanvasPos(layer);
    const QRectF refRect = backgroundContentRect();
    const QPointF displayPivotPos = (refRect.isValid() && !refRect.isEmpty())
                                        ? (pivotPos - refRect.topLeft())
                                        : pivotPos;

    double relAngle = std::fmod(layer.rotation - layer.rotationBase, 360.0);
    if (relAngle < 0.0) {
        relAngle += 360.0;
    }

    if (m_pivotCoordLabel) {
        m_pivotCoordLabel->setText(
            localizedText(
                QStringLiteral("軸心座標: (%1, %2)").arg(displayPivotPos.x(), 0, 'f', 1).arg(displayPivotPos.y(), 0, 'f', 1),
                QStringLiteral("Pivot XY: (%1, %2)").arg(displayPivotPos.x(), 0, 'f', 1).arg(displayPivotPos.y(), 0, 'f', 1)));
    }
    if (m_relativeBgCenterLabel) {
        if (refRect.isValid() && !refRect.isEmpty()) {
            const double dx = pivotPos.x() - refRect.center().x();
            const double dy = pivotPos.y() - refRect.center().y();
            m_relativeBgCenterLabel->setText(
                localizedText(
                    QStringLiteral("相對背景中心位置: (%1, %2)").arg(dx, 0, 'f', 1).arg(dy, 0, 'f', 1),
                    QStringLiteral("Rel. to Bg Center: (%1, %2)").arg(dx, 0, 'f', 1).arg(dy, 0, 'f', 1)));
        } else {
            m_relativeBgCenterLabel->setText(localizedText(
                QStringLiteral("相對背景中心位置: --"),
                QStringLiteral("Rel. to Bg Center: --")));
        }
    }

    if (m_elementAngleLabel) {
        m_elementAngleLabel->setText(
            localizedText(
                QStringLiteral("角度: %1°").arg(relAngle, 0, 'f', 1),
                QStringLiteral("Angle: %1°").arg(relAngle, 0, 'f', 1)));
    }
    if (m_elementSizeLabel) {
        m_elementSizeLabel->setText(
            localizedText(
                QStringLiteral("大小: %1 × %2 px").arg(layer.image.width()).arg(layer.image.height()),
                QStringLiteral("Size: %1 × %2 px").arg(layer.image.width()).arg(layer.image.height())));
    }
}

void MainWindow::showRotateAnglePopover()
{
    if (!m_rotatePopover || !m_angleInputSpin || !m_rotateHandleButton ||
        m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    const LayerItem &layer = m_layers.at(m_activeLayerIndex);
    double relAngle = std::fmod(layer.rotation - layer.rotationBase, 360.0);
    if (relAngle < 0.0) {
        relAngle += 360.0;
    }

    m_elementEditStartSnapshot.layers = m_layers;
    m_elementEditStartSnapshot.activeLayerIndex = m_activeLayerIndex;
    m_elementEditStartSnapshot.hasBackground = m_hasBackground;
    m_elementEditStartSnapshot.backgroundVisible = m_backgroundVisible;
    m_elementEditStartSnapshot.backgroundName = m_backgroundName;
    m_elementEditStartSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
    m_elementEditStartSnapshot.backgroundSize = m_backgroundSize;
    m_elementEditStartSnapshot.backgroundImage = m_backgroundImage;
    m_elementEditStartSnapshot.backgroundColor = m_canvasBackgroundColor;

    {
        const QSignalBlocker blocker(m_angleInputSpin);
        m_angleInputSpin->setValue(relAngle);
    }

    updateSelectionOverlay();
    const QPoint btnCenterInLabel = m_elementHandlesBar->mapTo(ui->imageLabel, m_rotateHandleButton->geometry().center());
    const QPoint btnTopInLabel = m_elementHandlesBar->mapTo(ui->imageLabel, m_rotateHandleButton->geometry().topLeft());
    m_rotatePopover->adjustSize();
    const int popX = qBound(0, btnCenterInLabel.x() - m_rotatePopover->width() / 2,
                            qMax(0, ui->imageLabel->width() - m_rotatePopover->width()));
    const int popY = qBound(0, btnTopInLabel.y() - m_rotatePopover->height() - 6,
                            qMax(0, ui->imageLabel->height() - m_rotatePopover->height()));
    m_rotatePopover->move(popX, popY);
    m_rotatePopover->show();
    m_rotatePopover->raise();

    if (m_workspacePivotOverlay && !m_displayedImageSize.isEmpty()) {
        const double effectiveScale = m_baseScale * m_zoomFactor;
        const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
        const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;
        const QTransform t = layerTransform(layer);
        QVector<QPointF> pts;
        QVector<QPointF> normPts;
        int activeIdx = 4;
        static constexpr double kCoords[3] = {0.0, 0.5, 1.0};
        int idx = 0;
        for (double py : kCoords) {
            for (double px : kCoords) {
                const QPointF canvasPt = t.map(QPointF(layer.image.width() * px, layer.image.height() * py));
                pts.append(QPointF(pixmapOffsetX + (canvasPt.x() - m_canvasOrigin.x()) * effectiveScale,
                                   pixmapOffsetY + (canvasPt.y() - m_canvasOrigin.y()) * effectiveScale));
                normPts.append(QPointF(px, py));
                if (qFuzzyCompare(px + 1.0, layer.pivotNormalized.x() + 1.0) &&
                    qFuzzyCompare(py + 1.0, layer.pivotNormalized.y() + 1.0)) {
                    activeIdx = idx;
                }
                ++idx;
            }
        }
        m_workspacePivotOverlay->setPoints(true, pts, normPts, activeIdx);
    }

    QTimer::singleShot(0, this, [this]() {
        if (m_angleInputSpin && m_rotatePopover && m_rotatePopover->isVisible()) {
            m_angleInputSpin->setFocus();
            m_angleInputSpin->selectAll();
        }
    });
}

void MainWindow::hideRotateAnglePopover()
{
    if (m_rotatePopover) {
        m_rotatePopover->hide();
    }
    if (m_workspacePivotOverlay) {
        m_workspacePivotOverlay->setPoints(false, {}, {}, 4);
    }
}

void MainWindow::onAngleInputChanged(double relAngle)
{
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    double nextRot = std::fmod(m_layers.at(m_activeLayerIndex).rotationBase + relAngle, 360.0);
    if (nextRot < 0.0) {
        nextRot += 360.0;
    }

    if (qFuzzyCompare(m_layers.at(m_activeLayerIndex).rotation, nextRot)) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_layers[m_activeLayerIndex].rotation = nextRot;
    composeAndRefresh();
    updateImageDisplay(true);
    updateActionStates();
}

void MainWindow::onUpdateBaseAngleClicked()
{
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_layers[m_activeLayerIndex].rotationBase = m_layers.at(m_activeLayerIndex).rotation;
    if (m_angleInputSpin) {
        const QSignalBlocker blocker(m_angleInputSpin);
        m_angleInputSpin->setValue(0.0);
        m_angleInputSpin->setFocus();
        m_angleInputSpin->selectAll();
    }

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已將目前角度設為新的 0° 基準角度"),
                      QStringLiteral("Updated base angle to 0° at current rotation")),
        3000);
}

void MainWindow::hideSnapGuideLines()
{
    if (m_hSnapGuideLine) {
        m_hSnapGuideLine->hide();
    }
    if (m_vSnapGuideLine) {
        m_vSnapGuideLine->hide();
    }
    if (m_rotateGuideOverlay) {
        m_rotateGuideOverlay->setGuide(false, QPointF(), 0.0, QString());
    }
    if (m_rotateAngleBadge) {
        m_rotateAngleBadge->hide();
    }
}

void MainWindow::applyElementMoveWithSnap(const QPointF &rawOffset)
{
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    LayerItem probe = m_layers.at(m_activeLayerIndex);
    probe.offset = rawOffset;
    const QRectF elemRect = layerCanvasRect(probe);

    const QRectF refRect = backgroundContentRect();

    QPointF snappedOffset = rawOffset;
    bool snappedH = false;
    bool snappedV = false;
    double guideCanvasY = 0.0;
    double guideCanvasX = 0.0;

    const double effectiveScale = qMax(0.001, m_baseScale * m_zoomFactor);
    const double threshold = qMax(4.0, 8.0 / effectiveScale);

    if (refRect.isValid() && elemRect.isValid()) {
        // 水平對齊特殊點（最高點、水平中點、最低點）
        const double hDeltas[3] = {
            refRect.top() - elemRect.top(),
            refRect.center().y() - elemRect.center().y(),
            refRect.bottom() - elemRect.bottom()
        };
        const double hGuides[3] = { refRect.top(), refRect.center().y(), refRect.bottom() };
        double bestHDist = threshold + 1.0;
        for (int k = 0; k < 3; ++k) {
            const double d = qAbs(hDeltas[k]);
            if (d <= threshold && d < bestHDist) {
                bestHDist = d;
                snappedOffset.setY(rawOffset.y() + hDeltas[k]);
                guideCanvasY = hGuides[k];
                snappedH = true;
            }
        }

        // 垂直對齊特殊點（最左點、垂直中點、最右點）
        const double vDeltas[3] = {
            refRect.left() - elemRect.left(),
            refRect.center().x() - elemRect.center().x(),
            refRect.right() - elemRect.right()
        };
        const double vGuides[3] = { refRect.left(), refRect.center().x(), refRect.right() };
        double bestVDist = threshold + 1.0;
        for (int k = 0; k < 3; ++k) {
            const double d = qAbs(vDeltas[k]);
            if (d <= threshold && d < bestVDist) {
                bestVDist = d;
                snappedOffset.setX(rawOffset.x() + vDeltas[k]);
                guideCanvasX = vGuides[k];
                snappedV = true;
            }
        }
    }

    m_layers[m_activeLayerIndex].offset = snappedOffset;
    composeAndRefresh();
    updateImageDisplay(false);
    updateElementInfoPanel();

    const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
    const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;
    const double scaleX = (!m_currentPixmap.isNull() && m_currentPixmap.width() > 0)
                              ? static_cast<double>(m_displayedImageSize.width()) / m_currentPixmap.width()
                              : effectiveScale;
    const double scaleY = (!m_currentPixmap.isNull() && m_currentPixmap.height() > 0)
                              ? static_cast<double>(m_displayedImageSize.height()) / m_currentPixmap.height()
                              : effectiveScale;

    if (m_hSnapGuideLine) {
        if (snappedH && !m_displayedImageSize.isEmpty()) {
            const int minY = qMax(0, qFloor(pixmapOffsetY));
            const int maxY = qBound(minY, qFloor(pixmapOffsetY) + m_displayedImageSize.height() - 1,
                                    qMax(0, ui->imageLabel->height() - 1));
            const int lineY = qBound(minY, qRound(pixmapOffsetY + (guideCanvasY - m_canvasOrigin.y()) * scaleY), maxY);
            m_hSnapGuideLine->setGeometry(0, lineY, qMax(1, ui->imageLabel->width()), 1);
            m_hSnapGuideLine->show();
            m_hSnapGuideLine->raise();
        } else {
            m_hSnapGuideLine->hide();
        }
    }

    if (m_vSnapGuideLine) {
        if (snappedV && !m_displayedImageSize.isEmpty()) {
            const int minX = qMax(0, qFloor(pixmapOffsetX));
            const int maxX = qBound(minX, qFloor(pixmapOffsetX) + m_displayedImageSize.width() - 1,
                                    qMax(0, ui->imageLabel->width() - 1));
            const int lineX = qBound(minX, qRound(pixmapOffsetX + (guideCanvasX - m_canvasOrigin.x()) * scaleX), maxX);
            m_vSnapGuideLine->setGeometry(lineX, 0, 1, qMax(1, ui->imageLabel->height()));
            m_vSnapGuideLine->show();
            m_vSnapGuideLine->raise();
        } else {
            m_vSnapGuideLine->hide();
        }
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
    finalizePendingLayerDrop();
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

    if (!m_layers.isEmpty() || m_hasBackground) {
        pushUndoSnapshot();
    } else {
        m_canvasBackgroundColor = Qt::transparent;
        m_undoStack.clear();
    }
    m_redoStack.clear();

    const bool hadDisplayBefore = !m_currentImage.isNull();
    if (!hadDisplayBefore && !m_hasBackground) {
        m_originalImage = loadedImage;
        m_currentFilePath = filePath;
        updateWindowTitle();
    }

    const int nextNum = nextDefaultLayerNumber();
    LayerItem newLayer;
    newLayer.name = formatDefaultLayerName(nextNum);
    newLayer.image = loadedImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    newLayer.sourceImage = newLayer.image;
    newLayer.cropRect = newLayer.sourceImage.rect();
    newLayer.visible = true;
    newLayer.opacity = 1.0;
    newLayer.isBackground = false;
    newLayer.isCustomName = false;
    m_layers.append(newLayer);

    // 新加入且啟用檢視的圖層設為目前工作區編輯圖層
    m_activeLayerIndex = m_layers.size() - 1;
    renumberDefaultLayerNames();

    composeAndRefresh();
    rebuildLayerListUI();

    // 若已有背景則以背景為準，否則以目前畫面圖片大小計算顯示比例與縮放
    m_baseScale = calculateFitScale();
    if (!hadDisplayBefore) {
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
    finalizePendingLayerDrop();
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

    if (!m_layers.isEmpty() || m_hasBackground) {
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

void MainWindow::onAddBackgroundClicked()
{
    finalizePendingLayerDrop();

    if (m_hasBackground) {
        pushUndoSnapshot();
        m_redoStack.clear();

        m_hasBackground = false;
        m_backgroundVisible = true;
        m_backgroundName.clear();
        m_isBackgroundCustomName = false;
        m_backgroundSize = QSize();
        m_backgroundImage = QImage();
        m_canvasBackgroundColor = Qt::transparent;

        composeAndRefresh();
        rebuildLayerListUI();
        if (m_currentPixmap.isNull()) {
            m_displayedImageSize = QSize();
            updateEmptyWorkspacePrompt();
            updateNavigatorPreview(true);
        } else {
            m_baseScale = calculateFitScale();
            updateImageDisplay(true);
        }
        updateActionStates();

        ui->statusbar->showMessage(
            localizedText(QStringLiteral("已移除背景"), QStringLiteral("Background removed")),
            3000);
        return;
    }

    BackgroundDialog dialog(m_currentLanguage, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QSize newSize = dialog.backgroundSize();
    if (!newSize.isValid() || newSize.isEmpty()) {
        return;
    }

    // 無論原本是否已有圖層或背景，皆記錄操作前快照，使「新增背景」動作可透過復原回到空白狀態
    pushUndoSnapshot();
    m_redoStack.clear();

    const bool hadDisplayBefore = !m_currentImage.isNull();
    m_hasBackground = true;
    m_backgroundVisible = true;
    m_backgroundName = localizedText(QStringLiteral("背景"), QStringLiteral("Background"));
    m_isBackgroundCustomName = false;
    m_backgroundSize = newSize;
    m_backgroundImage = dialog.isImageBackground() ? dialog.backgroundImage() : QImage();
    m_canvasBackgroundColor = dialog.isImageBackground() ? Qt::transparent : dialog.backgroundColor();

    composeAndRefresh();
    rebuildLayerListUI();
    m_baseScale = calculateFitScale();
    if (!hadDisplayBefore) {
        resetZoom();
    }
    updateImageDisplay(true);
    updateEmptyWorkspacePrompt();
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(
            QStringLiteral("已設定背景（%1 x %2）"),
            QStringLiteral("Background set (%1 x %2)"))
            .arg(newSize.width())
            .arg(newSize.height()),
        4000);
}

void MainWindow::onToggleBackgroundVisibilityClicked()
{
    finalizePendingLayerDrop();
    if (!m_hasBackground) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_backgroundVisible = !m_backgroundVisible;
    composeAndRefresh();
    rebuildLayerListUI();

    if (!m_currentPixmap.isNull()) {
        updateImageDisplay(true);
    }
    updateActionStates();

    const QString bgLabel = m_backgroundName.isEmpty()
                                ? localizedText(QStringLiteral("背景"), QStringLiteral("Background"))
                                : m_backgroundName;
    ui->statusbar->showMessage(
        m_backgroundVisible
            ? localizedText(QStringLiteral("已開啟背景檢視：%1"), QStringLiteral("Background visible: %1")).arg(bgLabel)
            : localizedText(QStringLiteral("已停用背景檢視：%1"), QStringLiteral("Background hidden: %1")).arg(bgLabel),
        3000);
}

void MainWindow::onRenameBackgroundClicked()
{
    finalizePendingLayerDrop();
    if (!m_hasBackground) {
        return;
    }

    const QString currentName = m_backgroundName.isEmpty()
                                    ? localizedText(QStringLiteral("背景"), QStringLiteral("Background"))
                                    : m_backgroundName;
    bool ok = false;
    const QString newName = QInputDialog::getText(
        this,
        localizedText(QStringLiteral("修改背景名稱"), QStringLiteral("Rename Background")),
        localizedText(QStringLiteral("請輸入新的背景名稱："), QStringLiteral("Enter new background name:")),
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

    m_backgroundName = trimmed;
    m_isBackgroundCustomName = true;
    rebuildLayerListUI();
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已將背景重新命名為：%1"), QStringLiteral("Renamed background to: %1"))
            .arg(trimmed),
        3000);
}

void MainWindow::onDeleteBackgroundClicked()
{
    finalizePendingLayerDrop();
    if (!m_hasBackground) {
        return;
    }

    const QString targetName = m_backgroundName.isEmpty()
                                   ? localizedText(QStringLiteral("背景"), QStringLiteral("Background"))
                                   : m_backgroundName;
    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        localizedText(QStringLiteral("確認移除背景"), QStringLiteral("Confirm Background Removal")),
        localizedText(
            QStringLiteral("確定要移除「%1」嗎？"),
            QStringLiteral("Are you sure you want to remove \"%1\"?")).arg(targetName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (reply != QMessageBox::Yes) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_hasBackground = false;
    m_backgroundVisible = true;
    m_backgroundName.clear();
    m_isBackgroundCustomName = false;
    m_backgroundSize = QSize();
    m_backgroundImage = QImage();
    m_canvasBackgroundColor = Qt::transparent;

    composeAndRefresh();
    rebuildLayerListUI();
    if (m_currentPixmap.isNull()) {
        m_displayedImageSize = QSize();
        updateEmptyWorkspacePrompt();
        updateNavigatorPreview(true);
    } else {
        m_baseScale = calculateFitScale();
        updateImageDisplay(true);
    }
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(QStringLiteral("已移除背景：%1"), QStringLiteral("Removed background: %1"))
            .arg(targetName),
        3000);
}

void MainWindow::onElementOpacitySliderPressed()
{
    finalizePendingLayerDrop();
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    m_elementEditStartSnapshot.layers = m_layers;
    m_elementEditStartSnapshot.activeLayerIndex = m_activeLayerIndex;
    m_elementEditStartSnapshot.hasBackground = m_hasBackground;
    m_elementEditStartSnapshot.backgroundVisible = m_backgroundVisible;
    m_elementEditStartSnapshot.backgroundName = m_backgroundName;
    m_elementEditStartSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
    m_elementEditStartSnapshot.backgroundSize = m_backgroundSize;
    m_elementEditStartSnapshot.backgroundImage = m_backgroundImage;
    m_elementEditStartSnapshot.backgroundColor = m_canvasBackgroundColor;
    m_hasPendingOpacitySnapshot = true;
}

void MainWindow::onElementOpacityChanged(int value)
{
    if (m_opacityPercentLabel) {
        m_opacityPercentLabel->setText(QStringLiteral("%1%").arg(value));
    }

    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size() ||
        !m_layers.at(m_activeLayerIndex).visible || m_layers.at(m_activeLayerIndex).image.isNull()) {
        return;
    }

    const double newOpacity = qBound(0.0, value / 100.0, 1.0);
    if (qFuzzyCompare(m_layers.at(m_activeLayerIndex).opacity, newOpacity)) {
        return;
    }

    if (!m_hasPendingOpacitySnapshot) {
        pushUndoSnapshot();
        m_redoStack.clear();
    }

    m_layers[m_activeLayerIndex].opacity = newOpacity;
    composeAndRefresh();
    updateImageDisplay(!m_hasPendingOpacitySnapshot);
    if (!m_hasPendingOpacitySnapshot) {
        updateActionStates();
    }
}

void MainWindow::onElementOpacitySliderReleased()
{
    if (!m_hasPendingOpacitySnapshot) {
        return;
    }

    m_hasPendingOpacitySnapshot = false;
    if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size() &&
        m_activeLayerIndex < m_elementEditStartSnapshot.layers.size() &&
        !qFuzzyCompare(m_layers.at(m_activeLayerIndex).opacity,
                       m_elementEditStartSnapshot.layers.at(m_activeLayerIndex).opacity)) {
        m_undoStack.push(m_elementEditStartSnapshot);
        m_redoStack.clear();
    }
    updateImageDisplay(true);
    updateActionStates();
}

void MainWindow::onCropElementClicked()
{
    finalizePendingLayerDrop();
    if (m_isCroppingElement) {
        onCancelCropClicked();
        return;
    }
    enterCropMode();
}

void MainWindow::enterCropMode()
{
    if (!m_cropOverlay || !m_cropActionBar ||
        m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    LayerItem &layer = m_layers[m_activeLayerIndex];
    if (!layer.visible || layer.image.isNull()) {
        return;
    }

    if (layer.sourceImage.isNull()) {
        layer.sourceImage = layer.image;
        layer.cropRect = layer.sourceImage.rect();
    } else if (!layer.cropRect.isValid() || layer.cropRect.isEmpty()) {
        layer.cropRect = layer.sourceImage.rect();
    }

    m_isCroppingElement = true;
    hideRotateAnglePopover();
    hideSnapGuideLines();

    const QRect activeCrop = layer.cropRect.intersected(layer.sourceImage.rect());
    layer.cropRect = activeCrop.isEmpty() ? layer.sourceImage.rect() : activeCrop;

    // 計算 sourceImage 座標 -> 目前畫布座標 -> imageLabel 螢幕座標 的完整變換矩陣
    const double effectiveScale = qMax(0.001, m_baseScale * m_zoomFactor);
    const double scaleX = (m_currentPixmap.width() > 0)
                              ? static_cast<double>(m_displayedImageSize.width()) / m_currentPixmap.width()
                              : effectiveScale;
    const double scaleY = (m_currentPixmap.height() > 0)
                              ? static_cast<double>(m_displayedImageSize.height()) / m_currentPixmap.height()
                              : effectiveScale;
    const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
    const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;

    QTransform sourceToCanvas = layerTransform(layer);
    sourceToCanvas.translate(-layer.cropRect.left(), -layer.cropRect.top());

    QTransform canvasToScreen;
    canvasToScreen.translate(pixmapOffsetX, pixmapOffsetY);
    canvasToScreen.scale(scaleX, scaleY);
    canvasToScreen.translate(-m_canvasOrigin.x(), -m_canvasOrigin.y());

    m_cropOverlay->setCropData(layer.sourceImage, sourceToCanvas * canvasToScreen, QRectF(layer.cropRect));
    m_cropOverlay->show();
    m_cropOverlay->raise();
    m_cropOverlay->setFocus();

    updateSelectionOverlay();
}

void MainWindow::exitCropMode()
{
    m_isCroppingElement = false;
    if (m_cropOverlay) {
        m_cropOverlay->hide();
    }
    if (m_cropActionBar) {
        m_cropActionBar->hide();
    }
    updateSelectionOverlay();
}

void MainWindow::updateCropOverlayGeometry()
{
    if (!m_isCroppingElement || !m_cropOverlay || !m_cropActionBar ||
        m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }

    const LayerItem &layer = m_layers.at(m_activeLayerIndex);
    if (!m_currentPixmap.isNull() && !m_displayedImageSize.isEmpty()) {
        const double effectiveScale = qMax(0.001, m_baseScale * m_zoomFactor);
        const double scaleX = (m_currentPixmap.width() > 0)
                                  ? static_cast<double>(m_displayedImageSize.width()) / m_currentPixmap.width()
                                  : effectiveScale;
        const double scaleY = (m_currentPixmap.height() > 0)
                                  ? static_cast<double>(m_displayedImageSize.height()) / m_currentPixmap.height()
                                  : effectiveScale;
        const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
        const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;

        QTransform sourceToCanvas = layerTransform(layer);
        sourceToCanvas.translate(-layer.cropRect.left(), -layer.cropRect.top());

        QTransform canvasToScreen;
        canvasToScreen.translate(pixmapOffsetX, pixmapOffsetY);
        canvasToScreen.scale(scaleX, scaleY);
        canvasToScreen.translate(-m_canvasOrigin.x(), -m_canvasOrigin.y());

        m_cropOverlay->updateTransform(sourceToCanvas * canvasToScreen);
    }

    m_cropActionBar->adjustSize();
    const QRect box = m_cropOverlay->cropBoundingScreenRect();
    const int barW = m_cropActionBar->width();
    const int barH = m_cropActionBar->height();
    const int maxX = qMax(0, ui->imageLabel->width() - barW);
    const int maxY = qMax(0, ui->imageLabel->height() - barH);
    const int bx = qBound(0, box.center().x() - barW / 2, maxX);
    int by = box.bottom() + 8;
    if (by > maxY) {
        by = qBound(0, box.top() - barH - 8, maxY);
    }
    m_cropActionBar->move(bx, by);
    m_cropActionBar->show();
    m_cropActionBar->raise();
}

void MainWindow::onConfirmCropClicked()
{
    if (!m_isCroppingElement || !m_cropOverlay ||
        m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        exitCropMode();
        return;
    }

    LayerItem &layer = m_layers[m_activeLayerIndex];
    if (layer.sourceImage.isNull()) {
        layer.sourceImage = layer.image;
        layer.cropRect = layer.sourceImage.rect();
    }

    const QRectF rawRect = m_cropOverlay->currentCropRect();
    const QRect newCrop = rawRect.toAlignedRect().intersected(layer.sourceImage.rect());
    if (newCrop.isEmpty() || newCrop == layer.cropRect) {
        exitCropMode();
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    const QRect oldCrop = (layer.cropRect.isValid() && !layer.cropRect.isEmpty())
                              ? layer.cropRect
                              : layer.sourceImage.rect();
    const QTransform oldT = layerTransform(layer);
    const QPointF worldSourceOrigin = oldT.map(QPointF(-oldCrop.left(), -oldCrop.top()));

    layer.cropRect = newCrop;
    layer.image = layer.sourceImage.copy(newCrop);

    // 精準補償位移，確保已保留的像素在任何旋轉角度與軸心下都不會跳動
    const QPointF newLocalPivot(
        layer.image.width() * layer.pivotNormalized.x(),
        layer.image.height() * layer.pivotNormalized.y());
    QTransform rotOnly;
    rotOnly.rotate(layer.rotation);
    const QPointF rDelta = rotOnly.map(QPointF(-newCrop.left(), -newCrop.top()) - newLocalPivot);
    layer.offset = worldSourceOrigin - newLocalPivot - rDelta;

    exitCropMode();
    composeAndRefresh();
    rebuildLayerListUI();
    m_baseScale = calculateFitScale();
    updateImageDisplay(true);
    updateElementInfoPanel();
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(
            QStringLiteral("已裁減圖層「%1」（%2 x %3）"),
            QStringLiteral("Cropped layer \"%1\" (%2 x %3)"))
            .arg(m_layers.at(m_activeLayerIndex).name)
            .arg(newCrop.width())
            .arg(newCrop.height()),
        3000);
}

void MainWindow::onCancelCropClicked()
{
    exitCropMode();
}

void MainWindow::onToggleLayerVisibilityClicked(const QUuid &layerId)
{
    finalizePendingLayerDrop();
    const int index = findLayerIndexById(layerId);
    if (index < 0 || index >= m_layers.size()) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    const bool newVisible = !m_layers[index].visible;
    m_layers[index].visible = newVisible;

    if (!newVisible && m_activeLayerIndex == index) {
        // 停用檢視時不可作為編輯圖層，改選取由高到低第一個仍開啟檢視的圖層（若無則設為 -1）
        m_activeLayerIndex = findFirstVisibleLayerIndex();
    }

    composeAndRefresh();
    rebuildLayerListUI();

    if (!m_currentPixmap.isNull()) {
        updateImageDisplay(true);
    }
    updateActionStates();

    ui->statusbar->showMessage(
        newVisible
            ? localizedText(QStringLiteral("已開啟圖層檢視：%1"), QStringLiteral("Layer visible: %1")).arg(m_layers.at(index).name)
            : localizedText(QStringLiteral("已停用圖層檢視：%1"), QStringLiteral("Layer hidden: %1")).arg(m_layers.at(index).name),
        3000);
}

void MainWindow::onRenameLayerClicked(const QUuid &layerId)
{
    finalizePendingLayerDrop();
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
    finalizePendingLayerDrop();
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

    const QUuid activeId = (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size() && m_activeLayerIndex != index)
                               ? m_layers.at(m_activeLayerIndex).id
                               : QUuid();

    m_layers.removeAt(index);
    if (!activeId.isNull()) {
        m_activeLayerIndex = findLayerIndexById(activeId);
    } else {
        m_activeLayerIndex = findFirstVisibleLayerIndex();
    }

    renumberDefaultLayerNames();
    composeAndRefresh();
    rebuildLayerListUI();

    if (m_currentPixmap.isNull()) {
        updateEmptyWorkspacePrompt();
        m_displayedImageSize = QSize();
        updateSelectionOverlay();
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
    finalizePendingLayerDrop();
    if (m_isCroppingElement) {
        exitCropMode();
    }
    const int index = findLayerIndexById(layerId);
    if (index < 0 || index >= m_layers.size()) {
        return;
    }

    // 停用檢視的圖層無法選取進行編輯
    if (!m_layers.at(index).visible) {
        ui->statusbar->showMessage(
            localizedText(
                QStringLiteral("圖層「%1」已停用檢視，無法選取編輯"),
                QStringLiteral("Layer \"%1\" is hidden and cannot be selected for editing")).arg(m_layers.at(index).name),
            3000);
        return;
    }

    if (index == m_activeLayerIndex) {
        return;
    }

    m_activeLayerIndex = index;
    rebuildLayerListUI();
    updateSelectionOverlay();
    updateActionStates();

    ui->statusbar->showMessage(
        localizedText(
            QStringLiteral("目前編輯圖層：%1"),
            QStringLiteral("Active editing layer: %1")).arg(m_layers.at(index).name),
        3000);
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
    QSize canvasSize;
    QPointF canvasOrigin(0.0, 0.0);
    if (m_hasBackground && m_backgroundSize.isValid() && !m_backgroundSize.isEmpty()) {
        // 已設定背景時：以背景尺寸為畫布大小，原點固定為 (0, 0)，超過背景範圍自動裁切
        canvasSize = m_backgroundSize;
        canvasOrigin = QPointF(0.0, 0.0);
    } else {
        if (m_layers.isEmpty() && !m_hasBackground) {
            m_canvasOrigin = QPointF(0.0, 0.0);
            m_currentImage = QImage();
            m_currentPixmap = QPixmap();
            refreshNavigatorSourcePixmap();
            return;
        }

        // 未設定背景時：動態包圍所有可見圖層，取消固定圖片邊緣，並以最左上角為原點 (0, 0)
        QRectF unionBounds;
        for (const LayerItem &layer : std::as_const(m_layers)) {
            if (!layer.visible || layer.image.isNull()) {
                continue;
            }
            const QRectF bounds = layerCanvasRect(layer);
            if (!bounds.isValid() || bounds.isEmpty()) {
                continue;
            }
            unionBounds = unionBounds.isValid() ? unionBounds.united(bounds) : bounds;
        }
        if (unionBounds.isValid() && !unionBounds.isEmpty()) {
            const int left = qFloor(unionBounds.left());
            const int top = qFloor(unionBounds.top());
            const int right = qCeil(unionBounds.right());
            const int bottom = qCeil(unionBounds.bottom());
            canvasOrigin = QPointF(left, top);
            canvasSize = QSize(qMax(1, right - left), qMax(1, bottom - top));
        }
    }
    m_canvasOrigin = canvasOrigin;

    if (!canvasSize.isValid() || canvasSize.isEmpty()) {
        m_currentImage = QImage();
        m_currentPixmap = QPixmap();
        refreshNavigatorSourcePixmap();
        return;
    }

    QImage composed(canvasSize, QImage::Format_ARGB32_Premultiplied);
    composed.fill((m_hasBackground && m_backgroundVisible) ? m_canvasBackgroundColor : Qt::transparent);

    QPainter painter(&composed);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setClipRect(QRect(QPoint(0, 0), canvasSize));
    if (!m_canvasOrigin.isNull()) {
        painter.translate(-m_canvasOrigin);
    }
    const bool hasBackgroundShape = (m_hasBackground && !m_backgroundImage.isNull());
    if (hasBackgroundShape && m_backgroundVisible) {
        painter.drawImage(QRect(QPoint(0, 0), canvasSize), m_backgroundImage);
        // 顯示背景時：以背景圖片本身的透明遮罩形狀裁切上方所有圖層
        painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
    }

    // 由低到高依序繪製每個開啟檢視的可見圖層（含位移、旋轉與透明度；超出背景範圍自動裁切）
    for (const LayerItem &layer : std::as_const(m_layers)) {
        if (!layer.visible || layer.image.isNull() || layer.opacity <= 0.0) {
            continue;
        }
        painter.save();
        painter.setOpacity(qBound(0.0, layer.opacity, 1.0));
        painter.setTransform(layerTransform(layer), true);
        painter.drawImage(QPointF(0.0, 0.0), layer.image);
        painter.restore();
    }

    if (hasBackgroundShape && !m_backgroundVisible) {
        // 隱藏背景時：仍以背景圖片的透明遮罩形狀（DestinationIn）裁切所有圖層，但背景本身保持透明不顯示
        painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        painter.drawImage(QRect(QPoint(0, 0), canvasSize), m_backgroundImage);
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

    stopRowSlideAnimations();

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

    if (m_layers.isEmpty() && !m_hasBackground) {
        auto *emptyLabel = new QLabel(
            localizedText(QStringLiteral("尚無圖層"), QStringLiteral("No Layers")),
            ui->layerScrollContents);
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet(QStringLiteral("color: #777777; font-size: 12px; padding: 12px 4px; background: transparent;"));
        ui->layerListLayout->insertWidget(insertPos, emptyLabel);
        return;
    }

    const QIcon dragIcon = createDragHandleIcon();
    const QIcon eyeOpenIcon = createEyeOpenIcon();
    const QIcon eyeClosedIcon = createEyeClosedIcon();
    const QIcon pencilIcon = createPencilIcon();
    const QIcon trashIcon = createTrashIcon();

    // 依高到低由上至下排列（最高層顯示在最上方，底層/背景在最下方）
    for (int i = m_layers.size() - 1; i >= 0; --i) {
        const LayerItem &layer = m_layers.at(i);
        const bool isActive = (i == m_activeLayerIndex && layer.visible);

        auto *rowFrame = new QFrame(ui->layerScrollContents);
        rowFrame->setFrameShape(QFrame::NoFrame);
        rowFrame->setProperty("layerId", layer.id.toString());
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
        rowLayout->setContentsMargins(4, 3, 4, 3);
        rowLayout->setSpacing(2);

        // 最前端：兩條水平線拖曳把手（支援上下拖動改變圖層位置）
        auto *dragHandleLabel = new QLabel(rowFrame);
        dragHandleLabel->setPixmap(dragIcon.pixmap(16, 16));
        dragHandleLabel->setFixedSize(18, 22);
        dragHandleLabel->setAlignment(Qt::AlignCenter);
        dragHandleLabel->setCursor(Qt::SizeVerCursor);
        dragHandleLabel->setProperty("layerId", layer.id.toString());
        dragHandleLabel->setToolTip(localizedText(QStringLiteral("上下拖動調整圖層順序"), QStringLiteral("Drag up/down to reorder layer")));
        dragHandleLabel->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
        dragHandleLabel->installEventFilter(this);

        // 圖層名稱按鈕（停用檢視時不可選取編輯）
        auto *selectBtn = new QPushButton(layer.name, rowFrame);
        selectBtn->setFlat(true);
        selectBtn->setEnabled(layer.visible);
        selectBtn->setCursor(layer.visible ? Qt::PointingHandCursor : Qt::ForbiddenCursor);
        selectBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        if (!layer.visible) {
            selectBtn->setStyleSheet(QStringLiteral(
                "QPushButton { text-align: left; color: #707075; border: none; background: transparent; padding: 3px 2px; }"));
        } else if (isActive) {
            selectBtn->setStyleSheet(QStringLiteral(
                "QPushButton { text-align: left; color: #ffffff; font-weight: bold; border: none; background: transparent; padding: 3px 2px; }"));
        } else {
            selectBtn->setStyleSheet(QStringLiteral(
                "QPushButton { text-align: left; color: #d4d4d4; border: none; background: transparent; padding: 3px 2px; }"));
        }

        // 眼睛檢視開關圖示（位於畫筆與垃圾桶之前）
        auto *eyeBtn = new QToolButton(rowFrame);
        eyeBtn->setIcon(layer.visible ? eyeOpenIcon : eyeClosedIcon);
        eyeBtn->setIconSize(QSize(15, 15));
        eyeBtn->setFixedSize(22, 22);
        eyeBtn->setAutoRaise(true);
        eyeBtn->setCursor(Qt::PointingHandCursor);
        eyeBtn->setToolTip(layer.visible
                               ? localizedText(QStringLiteral("停用檢視"), QStringLiteral("Hide Layer"))
                               : localizedText(QStringLiteral("開啟檢視"), QStringLiteral("Show Layer")));
        eyeBtn->setStyleSheet(QStringLiteral(
            "QToolButton { border: none; border-radius: 4px; background: transparent; }"
            "QToolButton:hover { background-color: rgba(255, 255, 255, 35); }"));

        // 白色畫筆圖示（修改圖層名稱）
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

        // 紅色垃圾桶圖示（移除圖層）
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
        connect(eyeBtn, &QToolButton::clicked, this, [this, layerId]() {
            onToggleLayerVisibilityClicked(layerId);
        });
        connect(renameBtn, &QToolButton::clicked, this, [this, layerId]() {
            onRenameLayerClicked(layerId);
        });
        connect(deleteBtn, &QToolButton::clicked, this, [this, layerId]() {
            onDeleteLayerClicked(layerId);
        });

        rowLayout->addWidget(dragHandleLabel);
        rowLayout->addWidget(selectBtn);
        rowLayout->addWidget(eyeBtn);
        rowLayout->addWidget(renameBtn);
        rowLayout->addWidget(deleteBtn);

        ui->layerListLayout->insertWidget(ui->layerListLayout->count() - 1, rowFrame);
    }

    // 若已設定背景，將背景固定顯示於滾動容器最下方（保留檢視、改名、移除，不可拖動排序）
    if (m_hasBackground) {
        auto *bgRowFrame = new QFrame(ui->layerScrollContents);
        bgRowFrame->setFrameShape(QFrame::NoFrame);
        bgRowFrame->setProperty("isBackgroundRow", true);
        bgRowFrame->setStyleSheet(QStringLiteral(
            "QFrame {"
            "    background-color: #26262a;"
            "    border: 1px solid #3c3c42;"
            "    border-radius: 5px;"
            "}"
            "QFrame:hover {"
            "    background-color: #323236;"
            "}"));

        auto *bgLayout = new QHBoxLayout(bgRowFrame);
        bgLayout->setContentsMargins(4, 3, 4, 3);
        bgLayout->setSpacing(2);

        // 最前端保留對齊空間，不放置拖曳把手且不支援上下拖動
        auto *pinSpacer = new QLabel(bgRowFrame);
        pinSpacer->setFixedSize(18, 22);
        pinSpacer->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
        pinSpacer->setToolTip(localizedText(
            QStringLiteral("背景固定於最底層，無法變更順序"),
            QStringLiteral("Background is pinned at the bottom")));

        const QString displayBgName = m_backgroundName.isEmpty()
                                          ? localizedText(QStringLiteral("背景"), QStringLiteral("Background"))
                                          : m_backgroundName;
        auto *bgNameLabel = new QLabel(displayBgName, bgRowFrame);
        bgNameLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        bgNameLabel->setStyleSheet(m_backgroundVisible
                                       ? QStringLiteral("color: #d4d4d4; border: none; background: transparent; padding: 3px 2px;")
                                       : QStringLiteral("color: #707075; border: none; background: transparent; padding: 3px 2px;"));

        auto *bgEyeBtn = new QToolButton(bgRowFrame);
        bgEyeBtn->setIcon(m_backgroundVisible ? eyeOpenIcon : eyeClosedIcon);
        bgEyeBtn->setIconSize(QSize(15, 15));
        bgEyeBtn->setFixedSize(22, 22);
        bgEyeBtn->setAutoRaise(true);
        bgEyeBtn->setCursor(Qt::PointingHandCursor);
        bgEyeBtn->setToolTip(m_backgroundVisible
                                 ? localizedText(QStringLiteral("停用背景檢視"), QStringLiteral("Hide Background"))
                                 : localizedText(QStringLiteral("開啟背景檢視"), QStringLiteral("Show Background")));
        bgEyeBtn->setStyleSheet(QStringLiteral(
            "QToolButton { border: none; border-radius: 4px; background: transparent; }"
            "QToolButton:hover { background-color: rgba(255, 255, 255, 35); }"));

        auto *bgRenameBtn = new QToolButton(bgRowFrame);
        bgRenameBtn->setIcon(pencilIcon);
        bgRenameBtn->setIconSize(QSize(14, 14));
        bgRenameBtn->setFixedSize(22, 22);
        bgRenameBtn->setAutoRaise(true);
        bgRenameBtn->setCursor(Qt::PointingHandCursor);
        bgRenameBtn->setToolTip(localizedText(QStringLiteral("修改背景名稱"), QStringLiteral("Rename Background")));
        bgRenameBtn->setStyleSheet(QStringLiteral(
            "QToolButton { border: none; border-radius: 4px; background: transparent; }"
            "QToolButton:hover { background-color: rgba(255, 255, 255, 35); }"));

        auto *bgDeleteBtn = new QToolButton(bgRowFrame);
        bgDeleteBtn->setIcon(trashIcon);
        bgDeleteBtn->setIconSize(QSize(14, 14));
        bgDeleteBtn->setFixedSize(22, 22);
        bgDeleteBtn->setAutoRaise(true);
        bgDeleteBtn->setCursor(Qt::PointingHandCursor);
        bgDeleteBtn->setToolTip(localizedText(QStringLiteral("移除背景"), QStringLiteral("Remove Background")));
        bgDeleteBtn->setStyleSheet(QStringLiteral(
            "QToolButton { border: none; border-radius: 4px; background: transparent; }"
            "QToolButton:hover { background-color: rgba(255, 69, 58, 45); }"));

        connect(bgEyeBtn, &QToolButton::clicked, this, &MainWindow::onToggleBackgroundVisibilityClicked);
        connect(bgRenameBtn, &QToolButton::clicked, this, &MainWindow::onRenameBackgroundClicked);
        connect(bgDeleteBtn, &QToolButton::clicked, this, &MainWindow::onDeleteBackgroundClicked);

        bgLayout->addWidget(pinSpacer);
        bgLayout->addWidget(bgNameLabel);
        bgLayout->addWidget(bgEyeBtn);
        bgLayout->addWidget(bgRenameBtn);
        bgLayout->addWidget(bgDeleteBtn);

        ui->layerListLayout->insertWidget(ui->layerListLayout->count() - 1, bgRowFrame);
    }
}

void MainWindow::updateDragPreviewPosition()
{
    if (!m_dragPreviewLabel) {
        return;
    }

    // 將縮小後的圖層名稱提示保持於鼠標右下方微偏移位置
    const int x = m_dragCursorInMainWindow.x() - m_dragPreviewLabel->width() / 2;
    const int y = m_dragCursorInMainWindow.y() - m_dragPreviewLabel->height() / 2;
    m_dragPreviewLabel->move(x, y);
}

void MainWindow::stopRowSlideAnimations()
{
    for (const QPointer<QPropertyAnimation> &anim : std::as_const(m_rowSlideAnimations)) {
        if (anim) {
            anim->stop();
            anim->deleteLater();
        }
    }
    m_rowSlideAnimations.clear();
}

void MainWindow::animateLayerRowsForTarget(int insertIdx)
{
    const int rowCount = qMin(m_dragRowWidgets.size(), m_dragRowBaseRects.size());
    if (rowCount <= 0 || m_dragFromVisualIndex < 0 || m_dragFromVisualIndex >= rowCount) {
        return;
    }

    const int clampedInsert = qBound(0, insertIdx, rowCount - 1);

    // 確保動畫清單長度與圖層列一致
    while (m_rowSlideAnimations.size() < rowCount) {
        m_rowSlideAnimations.append(nullptr);
    }

    for (int k = 0; k < rowCount; ++k) {
        QFrame *row = m_dragRowWidgets.at(k);
        if (!row) {
            continue;
        }

        int slotIdx = k;
        if (k == m_dragFromVisualIndex) {
            // 原佔位框也同步滑往目的槽位
            slotIdx = clampedInsert;
        } else if (m_dragFromVisualIndex < clampedInsert) {
            if (k > m_dragFromVisualIndex && k <= clampedInsert) {
                slotIdx = k - 1;
            }
        } else if (m_dragFromVisualIndex > clampedInsert) {
            if (k >= clampedInsert && k < m_dragFromVisualIndex) {
                slotIdx = k + 1;
            }
        }

        const QPoint targetPos = m_dragRowBaseRects.at(slotIdx).topLeft();
        if (row->pos() == targetPos) {
            continue;
        }

        if (m_rowSlideAnimations[k]) {
            m_rowSlideAnimations[k]->stop();
            m_rowSlideAnimations[k]->deleteLater();
            m_rowSlideAnimations[k] = nullptr;
        }

        auto *anim = new QPropertyAnimation(row, "pos", this);
        anim->setDuration(150);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        anim->setStartValue(row->pos());
        anim->setEndValue(targetPos);
        m_rowSlideAnimations[k] = anim;
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void MainWindow::commitLayerDropAnimation()
{
    if (!m_isLayerDropAnimating) {
        return;
    }

    m_isLayerDropAnimating = false;
    stopRowSlideAnimations();

    if (m_dragDropAnimation) {
        m_dragDropAnimation->deleteLater();
        m_dragDropAnimation = nullptr;
    }
    if (m_dragPreviewLabel) {
        m_dragPreviewLabel->hide();
        m_dragPreviewLabel->deleteLater();
        m_dragPreviewLabel = nullptr;
    }

    const int rowCount = m_dragRowWidgets.size();
    QList<QUuid> visualIds;
    visualIds.reserve(rowCount);
    int fromVisualIdx = -1;

    for (int k = 0; k < rowCount; ++k) {
        QFrame *row = m_dragRowWidgets.at(k);
        if (!row) {
            continue;
        }
        const QUuid id = QUuid::fromString(row->property("layerId").toString());
        visualIds.append(id);
        if (id == m_draggedLayerId) {
            fromVisualIdx = k;
        }
    }

    const int targetIdx = qBound(0, m_pendingDropTargetVisualIndex, visualIds.size());
    const bool orderChanged = (fromVisualIdx >= 0) &&
                              (targetIdx != fromVisualIdx) &&
                              (targetIdx != fromVisualIdx + 1);

    m_dragRowWidgets.clear();
    m_dragRowBaseRects.clear();
    m_dragFromVisualIndex = -1;
    m_dropTargetVisualIndex = -1;
    m_pendingDropTargetVisualIndex = -1;

    if (orderChanged) {
        const QUuid movingId = visualIds.takeAt(fromVisualIdx);
        const int insertIdx = (targetIdx > fromVisualIdx) ? (targetIdx - 1) : targetIdx;
        visualIds.insert(qBound(0, insertIdx, visualIds.size()), movingId);

        QList<LayerItem> reordered;
        reordered.reserve(m_layers.size());
        // visualIds 為由高到低，反向加入還原為低到高
        for (int k = visualIds.size() - 1; k >= 0; --k) {
            const int oldIdx = findLayerIndexById(visualIds.at(k));
            if (oldIdx >= 0) {
                reordered.append(m_layers.at(oldIdx));
            }
        }

        const QUuid activeId = (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size())
                                   ? m_layers.at(m_activeLayerIndex).id
                                   : QUuid();

        m_undoStack.push(m_layerDragStartSnapshot);
        m_redoStack.clear();

        m_layers = reordered;
        m_activeLayerIndex = activeId.isNull() ? -1 : findLayerIndexById(activeId);

        renumberDefaultLayerNames();
        composeAndRefresh();
        rebuildLayerListUI();
        if (!m_currentPixmap.isNull()) {
            updateImageDisplay(true);
        }
        updateActionStates();
    } else {
        rebuildLayerListUI();
    }
}

void MainWindow::finalizePendingLayerDrop()
{
    if (!m_isLayerDropAnimating) {
        return;
    }

    if (m_dragDropAnimation) {
        m_dragDropAnimation->stop();
    }
    commitLayerDropAnimation();
}

void MainWindow::pushUndoSnapshot()
{
    CanvasSnapshot snapshot;
    snapshot.layers = m_layers;
    snapshot.activeLayerIndex = m_activeLayerIndex;
    snapshot.hasBackground = m_hasBackground;
    snapshot.backgroundVisible = m_backgroundVisible;
    snapshot.backgroundName = m_backgroundName;
    snapshot.isBackgroundCustomName = m_isBackgroundCustomName;
    snapshot.backgroundSize = m_backgroundSize;
    snapshot.backgroundImage = m_backgroundImage;
    snapshot.backgroundColor = m_canvasBackgroundColor;
    m_undoStack.push(snapshot);
}

void MainWindow::restoreSnapshot(const CanvasSnapshot &snapshot)
{
    if (m_isCroppingElement) {
        exitCropMode();
    }
    m_layers = snapshot.layers;
    m_activeLayerIndex = snapshot.activeLayerIndex;
    m_hasBackground = snapshot.hasBackground;
    m_backgroundVisible = snapshot.backgroundVisible;
    m_backgroundName = snapshot.backgroundName;
    m_isBackgroundCustomName = snapshot.isBackgroundCustomName;
    m_backgroundSize = snapshot.backgroundSize;
    m_backgroundImage = snapshot.backgroundImage;
    m_canvasBackgroundColor = snapshot.backgroundColor;

    if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size() &&
        !m_layers.at(m_activeLayerIndex).visible) {
        m_activeLayerIndex = findFirstVisibleLayerIndex();
    }

    renumberDefaultLayerNames();
    composeAndRefresh();
    rebuildLayerListUI();

    if (m_currentPixmap.isNull()) {
        updateEmptyWorkspacePrompt();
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

int MainWindow::findFirstVisibleLayerIndex() const
{
    for (int i = m_layers.size() - 1; i >= 0; --i) {
        if (m_layers.at(i).visible) {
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

    QTimer::singleShot(0, this, [this]() {
        if (!m_currentPixmap.isNull()) {
            m_baseScale = calculateFitScale();
            const bool isAnimating = m_sidebarAnimation &&
                                     m_sidebarAnimation->state() == QAbstractAnimation::Running;
            updateImageDisplay(!isAnimating);
        }
        updateSelectionOverlay();
    });
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // 【攔截 0】圖層列前端兩條水平線拖曳把手：縮小跟隨鼠標 + 途中讓位與落地滑動動畫
    if (auto *handleWidget = qobject_cast<QWidget *>(watched)) {
        if (handleWidget->property("layerId").isValid()) {
            if (event->type() == QEvent::MouseButtonPress) {
                auto *mouseEvent = static_cast<QMouseEvent *>(event);
                if (mouseEvent->button() == Qt::LeftButton) {
                    if (m_isLayerDropAnimating) {
                        finalizePendingLayerDrop();
                        mouseEvent->accept();
                        return true;
                    }

                    const QUuid draggedId = QUuid::fromString(handleWidget->property("layerId").toString());
                    const int layerIdx = findLayerIndexById(draggedId);
                    if (layerIdx < 0) {
                        return false;
                    }

                    m_isDraggingLayer = true;
                    m_draggedLayerId = draggedId;
                    m_layerDragStartSnapshot.layers = m_layers;
                    m_layerDragStartSnapshot.activeLayerIndex = m_activeLayerIndex;
                    m_layerDragStartSnapshot.hasBackground = m_hasBackground;
                    m_layerDragStartSnapshot.backgroundVisible = m_backgroundVisible;
                    m_layerDragStartSnapshot.backgroundName = m_backgroundName;
                    m_layerDragStartSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
                    m_layerDragStartSnapshot.backgroundSize = m_backgroundSize;
                    m_layerDragStartSnapshot.backgroundImage = m_backgroundImage;
                    m_layerDragStartSnapshot.backgroundColor = m_canvasBackgroundColor;

                    // 記錄所有圖層列元件與基準位置，避免動畫期間計算基準座標產生抖動
                    stopRowSlideAnimations();
                    m_dragRowWidgets.clear();
                    m_dragRowBaseRects.clear();
                    const int rowCount = qMax(0, ui->layerListLayout->count() - 1);
                    int fromVisualIdx = 0;
                    QFrame *sourceRow = qobject_cast<QFrame *>(handleWidget->parentWidget());
                    for (int k = 0; k < rowCount; ++k) {
                        QFrame *row = qobject_cast<QFrame *>(ui->layerListLayout->itemAt(k)->widget());
                        // 背景列固定在最下方，不納入可拖動交換位置清單
                        if (!row || !row->property("layerId").isValid()) {
                            continue;
                        }
                        if (row == sourceRow) {
                            fromVisualIdx = m_dragRowWidgets.size();
                        }
                        m_dragRowWidgets.append(row);
                        m_dragRowBaseRects.append(row->geometry());
                    }
                    m_dragFromVisualIndex = fromVisualIdx;

                    // 原圖層列轉為淡色虛線佔位狀態
                    if (sourceRow) {
                        sourceRow->setStyleSheet(QStringLiteral(
                            "QFrame {"
                            "    background-color: #232326;"
                            "    border: 1px dashed #66666e;"
                            "    border-radius: 5px;"
                            "}"));
                    }

                    handleWidget->setCursor(Qt::ClosedHandCursor);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                    const QPoint globalPos = mouseEvent->globalPosition().toPoint();
#else
                    const QPoint globalPos = mouseEvent->globalPos();
#endif
                    m_dragCursorInMainWindow = mapFromGlobal(globalPos);

                    // 建立只顯示圖層名稱的浮動標籤，並以滑順動畫從原列尺寸縮小跟隨鼠標
                    if (m_dragScaleAnimation) {
                        m_dragScaleAnimation->stop();
                        m_dragScaleAnimation->deleteLater();
                        m_dragScaleAnimation = nullptr;
                    }
                    if (m_dragPreviewLabel) {
                        m_dragPreviewLabel->deleteLater();
                        m_dragPreviewLabel = nullptr;
                    }

                    const QString layerName = m_layers.at(layerIdx).name;
                    m_dragPreviewLabel = new QLabel(layerName, this);
                    m_dragPreviewLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
                    m_dragPreviewLabel->setAlignment(Qt::AlignCenter);
                    m_dragPreviewLabel->setStyleSheet(QStringLiteral(
                        "QLabel {"
                        "    background-color: rgba(74, 74, 82, 235);"
                        "    color: #ffffff;"
                        "    border: 1px solid #9e9ea8;"
                        "    border-radius: 6px;"
                        "    font-size: 11px;"
                        "    font-weight: bold;"
                        "    padding: 2px 8px;"
                        "}"
                        ));

                    const QSize startSize = sourceRow ? sourceRow->size() : QSize(140, 30);
                    const QFontMetrics fm(m_dragPreviewLabel->font());
                    const int compactWidth = qBound(64, fm.horizontalAdvance(layerName) + 22, 130);
                    const QSize endSize(compactWidth, 24);

                    m_dragPreviewLabel->resize(startSize);
                    updateDragPreviewPosition();
                    m_dragPreviewLabel->show();
                    m_dragPreviewLabel->raise();

                    m_dragScaleAnimation = new QVariantAnimation(this);
                    m_dragScaleAnimation->setDuration(160);
                    m_dragScaleAnimation->setEasingCurve(QEasingCurve::OutCubic);
                    m_dragScaleAnimation->setStartValue(startSize);
                    m_dragScaleAnimation->setEndValue(endSize);
                    connect(m_dragScaleAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant &val) {
                        if (m_dragPreviewLabel && m_isDraggingLayer) {
                            m_dragPreviewLabel->resize(val.toSize());
                            updateDragPreviewPosition();
                        }
                    });
                    m_dragScaleAnimation->start();

                    // 初始化拖曳目標插入索引
                    m_dropTargetVisualIndex = fromVisualIdx;

                    mouseEvent->accept();
                    return true;
                }
            } else if (event->type() == QEvent::MouseMove) {
                auto *mouseEvent = static_cast<QMouseEvent *>(event);
                if (m_isDraggingLayer && (mouseEvent->buttons() & Qt::LeftButton)) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                    const QPoint globalPos = mouseEvent->globalPosition().toPoint();
#else
                    const QPoint globalPos = mouseEvent->globalPos();
#endif
                    m_dragCursorInMainWindow = mapFromGlobal(globalPos);
                    updateDragPreviewPosition();

                    const QPoint posInContents = ui->layerScrollContents->mapFromGlobal(globalPos);
                    const int rowCount = m_dragRowBaseRects.size();

                    // 依據固定基準格線判斷目前插入點，避免滑動動畫造成目標閃爍跳動
                    int newTargetIdx = rowCount;
                    for (int k = 0; k < rowCount; ++k) {
                        if (posInContents.y() < m_dragRowBaseRects.at(k).center().y()) {
                            newTargetIdx = k;
                            break;
                        }
                    }

                    if (newTargetIdx != m_dropTargetVisualIndex) {
                        m_dropTargetVisualIndex = newTargetIdx;

                        const int insertIdx = (m_dropTargetVisualIndex > m_dragFromVisualIndex)
                                                  ? (m_dropTargetVisualIndex - 1)
                                                  : m_dropTargetVisualIndex;
                        animateLayerRowsForTarget(insertIdx);
                    }

                    mouseEvent->accept();
                    return true;
                }
            } else if (event->type() == QEvent::MouseButtonRelease) {
                auto *mouseEvent = static_cast<QMouseEvent *>(event);
                if (m_isDraggingLayer && mouseEvent->button() == Qt::LeftButton) {
                    m_isDraggingLayer = false;
                    handleWidget->setCursor(Qt::SizeVerCursor);

                    if (m_dragScaleAnimation) {
                        m_dragScaleAnimation->stop();
                        m_dragScaleAnimation->deleteLater();
                        m_dragScaleAnimation = nullptr;
                    }

                    const int rowCount = m_dragRowBaseRects.size();
                    const int targetIdx = qBound(0, m_dropTargetVisualIndex, rowCount);
                    const int insertIdx = (targetIdx > m_dragFromVisualIndex) ? (targetIdx - 1) : targetIdx;
                    const int clampedInsertIdx = qBound(0, insertIdx, qMax(0, rowCount - 1));

                    // 確保途中其餘圖層列皆滑動至最終讓位位置
                    animateLayerRowsForTarget(clampedInsertIdx);

                    QRect targetRectInMain;
                    if (clampedInsertIdx >= 0 && clampedInsertIdx < m_dragRowBaseRects.size()) {
                        const QRect localRect = m_dragRowBaseRects.at(clampedInsertIdx);
                        const QPoint topLeftInMain = ui->layerScrollContents->mapTo(this, localRect.topLeft());
                        targetRectInMain = QRect(topLeftInMain, localRect.size());
                    }

                    m_pendingDropTargetVisualIndex = targetIdx;
                    m_isLayerDropAnimating = true;

                    if (m_dragPreviewLabel && targetRectInMain.isValid()) {
                        if (m_dragDropAnimation) {
                            m_dragDropAnimation->stop();
                            m_dragDropAnimation->deleteLater();
                            m_dragDropAnimation = nullptr;
                        }
                        m_dragDropAnimation = new QPropertyAnimation(m_dragPreviewLabel, "geometry", this);
                        m_dragDropAnimation->setDuration(180);
                        m_dragDropAnimation->setEasingCurve(QEasingCurve::OutCubic);
                        m_dragDropAnimation->setStartValue(m_dragPreviewLabel->geometry());
                        m_dragDropAnimation->setEndValue(targetRectInMain);
                        connect(m_dragDropAnimation, &QPropertyAnimation::finished, this, &MainWindow::commitLayerDropAnimation);
                        m_dragDropAnimation->start();
                    } else {
                        commitLayerDropAnimation();
                    }

                    mouseEvent->accept();
                    return true;
                }
            }
        }
    }

    // 【攔截 0.35】旋轉角度輸入框按 Enter / Esc 時關閉彈出框
    if (watched == m_angleInputSpin && m_angleInputSpin && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter || keyEvent->key() == Qt::Key_Escape) {
            hideRotateAnglePopover();
            keyEvent->accept();
            return true;
        }
    }

    // 【攔截 0.4】選取元素邊框上方的「移動圖示」十字箭頭與「旋轉圖示」環狀箭頭互動
    if (watched == m_moveHandleButton && m_moveHandleButton) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton &&
                m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
                hideRotateAnglePopover();
                m_isMovingElement = true;
                m_elementMovedDuringPress = true;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                m_elementDragStartGlobalPos = mouseEvent->globalPosition();
#else
                m_elementDragStartGlobalPos = QPointF(mouseEvent->globalPos());
#endif
                m_elementDragStartOffset = m_layers.at(m_activeLayerIndex).offset;
                m_elementEditStartSnapshot.layers = m_layers;
                m_elementEditStartSnapshot.activeLayerIndex = m_activeLayerIndex;
                m_elementEditStartSnapshot.hasBackground = m_hasBackground;
                m_elementEditStartSnapshot.backgroundVisible = m_backgroundVisible;
                m_elementEditStartSnapshot.backgroundName = m_backgroundName;
                m_elementEditStartSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
                m_elementEditStartSnapshot.backgroundSize = m_backgroundSize;
                m_elementEditStartSnapshot.backgroundImage = m_backgroundImage;
                m_elementEditStartSnapshot.backgroundColor = m_canvasBackgroundColor;
                mouseEvent->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (m_isMovingElement && (mouseEvent->buttons() & Qt::LeftButton) &&
                m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
                const double effectiveScale = qMax(0.001, m_baseScale * m_zoomFactor);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF deltaGlobal = mouseEvent->globalPosition() - m_elementDragStartGlobalPos;
#else
                const QPointF deltaGlobal = QPointF(mouseEvent->globalPos()) - m_elementDragStartGlobalPos;
#endif
                applyElementMoveWithSnap(m_elementDragStartOffset + deltaGlobal / effectiveScale);
                mouseEvent->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (m_isMovingElement && mouseEvent->button() == Qt::LeftButton) {
                m_isMovingElement = false;
                m_elementMovedDuringPress = false;
                hideSnapGuideLines();
                if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size() &&
                    m_activeLayerIndex < m_elementEditStartSnapshot.layers.size() &&
                    m_layers.at(m_activeLayerIndex).offset != m_elementEditStartSnapshot.layers.at(m_activeLayerIndex).offset) {
                    m_undoStack.push(m_elementEditStartSnapshot);
                    m_redoStack.clear();
                }
                updateImageDisplay(true);
                updateActionStates();
                mouseEvent->accept();
                return true;
            }
        }
    }

    if (watched == m_rotateHandleButton && m_rotateHandleButton) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton &&
                m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
                m_isRotatingElement = true;
                m_rotateMovedDuringPress = false;
                m_rotateHandleButton->setCursor(Qt::ClosedHandCursor);
                const double effectiveScale = m_baseScale * m_zoomFactor;
                const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
                const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;
                const QPointF canvasPivot = layerPivotCanvasPos(m_layers.at(m_activeLayerIndex));
                const QPoint centerInLabel(
                    qRound(pixmapOffsetX + (canvasPivot.x() - m_canvasOrigin.x()) * effectiveScale),
                    qRound(pixmapOffsetY + (canvasPivot.y() - m_canvasOrigin.y()) * effectiveScale));
                m_elementRotateCenterGlobal = QPointF(ui->imageLabel->mapToGlobal(centerInLabel));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF globalPos = mouseEvent->globalPosition();
#else
                const QPointF globalPos = QPointF(mouseEvent->globalPos());
#endif
                m_rotatePressGlobalPos = globalPos;
                m_elementDragStartAngleRad = std::atan2(
                    globalPos.y() - m_elementRotateCenterGlobal.y(),
                    globalPos.x() - m_elementRotateCenterGlobal.x());
                m_elementDragStartRotation = m_layers.at(m_activeLayerIndex).rotation;
                m_elementEditStartSnapshot.layers = m_layers;
                m_elementEditStartSnapshot.activeLayerIndex = m_activeLayerIndex;
                m_elementEditStartSnapshot.hasBackground = m_hasBackground;
                m_elementEditStartSnapshot.backgroundVisible = m_backgroundVisible;
                m_elementEditStartSnapshot.backgroundName = m_backgroundName;
                m_elementEditStartSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
                m_elementEditStartSnapshot.backgroundSize = m_backgroundSize;
                m_elementEditStartSnapshot.backgroundImage = m_backgroundImage;
                m_elementEditStartSnapshot.backgroundColor = m_canvasBackgroundColor;
                mouseEvent->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (m_isRotatingElement && (mouseEvent->buttons() & Qt::LeftButton) &&
                m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF globalPos = mouseEvent->globalPosition();
#else
                const QPointF globalPos = QPointF(mouseEvent->globalPos());
#endif
                if (!m_rotateMovedDuringPress && (globalPos - m_rotatePressGlobalPos).manhattanLength() > 3.0) {
                    m_rotateMovedDuringPress = true;
                    hideRotateAnglePopover();
                }
                if (m_rotateMovedDuringPress) {
                    const double currentRad = std::atan2(
                        globalPos.y() - m_elementRotateCenterGlobal.y(),
                        globalPos.x() - m_elementRotateCenterGlobal.x());
                    const double deltaDeg = qRadiansToDegrees(currentRad - m_elementDragStartAngleRad);
                    double rawNextRot = std::fmod(m_elementDragStartRotation + deltaDeg, 360.0);
                    if (rawNextRot < 0.0) {
                        rawNextRot += 360.0;
                    }

                    const double baseAngle = m_layers.at(m_activeLayerIndex).rotationBase;
                    double relAngle = std::fmod(rawNextRot - baseAngle, 360.0);
                    if (relAngle < 0.0) {
                        relAngle += 360.0;
                    }

                    // 檢查是否靠近特殊角（0, 45, 90, 135, 180, 225, 270, 315, 360）
                    static constexpr double kSpecialAngles[] = {0.0, 45.0, 90.0, 135.0, 180.0, 225.0, 270.0, 315.0, 360.0};
                    constexpr double kSnapDegThreshold = 3.5;
                    bool snappedSpecial = false;
                    double snappedRel = relAngle;
                    double bestDiff = kSnapDegThreshold + 1.0;
                    for (double sa : kSpecialAngles) {
                        const double diff = qAbs(relAngle - sa);
                        if (diff <= kSnapDegThreshold && diff < bestDiff) {
                            bestDiff = diff;
                            snappedSpecial = true;
                            snappedRel = (sa >= 360.0) ? 0.0 : sa;
                        }
                    }

                    double nextRot = rawNextRot;
                    double displayAngle = relAngle;
                    if (snappedSpecial) {
                        displayAngle = snappedRel;
                        nextRot = std::fmod(baseAngle + snappedRel, 360.0);
                        if (nextRot < 0.0) {
                            nextRot += 360.0;
                        }
                    }

                    m_layers[m_activeLayerIndex].rotation = nextRot;
                    composeAndRefresh();
                    updateImageDisplay(false);
                    updateElementInfoPanel();

                    const QString angleStr = snappedSpecial
                                                 ? QStringLiteral("%1°").arg(qRound(displayAngle))
                                                 : QStringLiteral("%1°").arg(displayAngle, 0, 'f', 1);

                    if (m_rotateAngleBadge) {
                        m_rotateAngleBadge->setText(angleStr);
                        m_rotateAngleBadge->setStyleSheet(snappedSpecial
                                                              ? QStringLiteral(
                                                                    "QLabel { background-color: rgba(30, 30, 34, 240); color: #ffffff;"
                                                                    " border: 1px solid #ff3b30; border-radius: 5px; padding: 2px 7px;"
                                                                    " font-size: 11px; font-weight: bold; }")
                                                              : QStringLiteral(
                                                                    "QLabel { background-color: rgba(30, 30, 34, 240); color: #ffffff;"
                                                                    " border: 1px solid #2f80ed; border-radius: 5px; padding: 2px 7px;"
                                                                    " font-size: 11px; font-weight: bold; }"));
                        m_rotateAngleBadge->adjustSize();
                        const QPoint btnCenter = m_elementHandlesBar->mapTo(ui->imageLabel, m_rotateHandleButton->geometry().center());
                        const QPoint btnTop = m_elementHandlesBar->mapTo(ui->imageLabel, m_rotateHandleButton->geometry().topLeft());
                        const int bx = qBound(0, btnCenter.x() - m_rotateAngleBadge->width() / 2,
                                              qMax(0, ui->imageLabel->width() - m_rotateAngleBadge->width()));
                        const int by = qBound(0, btnTop.y() - m_rotateAngleBadge->height() - 6,
                                              qMax(0, ui->imageLabel->height() - m_rotateAngleBadge->height()));
                        m_rotateAngleBadge->move(bx, by);
                        m_rotateAngleBadge->show();
                        m_rotateAngleBadge->raise();
                    }

                    if (m_rotateGuideOverlay) {
                        if (snappedSpecial) {
                            const double effectiveScale = m_baseScale * m_zoomFactor;
                            const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
                            const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;
                            const QPointF canvasPivot = layerPivotCanvasPos(m_layers.at(m_activeLayerIndex));
                            const QPointF centerInLabel(
                                pixmapOffsetX + (canvasPivot.x() - m_canvasOrigin.x()) * effectiveScale,
                                pixmapOffsetY + (canvasPivot.y() - m_canvasOrigin.y()) * effectiveScale);
                            m_rotateGuideOverlay->setGuide(true, centerInLabel, nextRot, angleStr);
                        } else {
                            m_rotateGuideOverlay->setGuide(false, QPointF(), 0.0, QString());
                        }
                    }
                }
                mouseEvent->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (m_isRotatingElement && mouseEvent->button() == Qt::LeftButton) {
                m_isRotatingElement = false;
                m_rotateHandleButton->setCursor(Qt::OpenHandCursor);
                hideSnapGuideLines();
                if (m_rotateMovedDuringPress) {
                    if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size() &&
                        m_activeLayerIndex < m_elementEditStartSnapshot.layers.size() &&
                        !qFuzzyCompare(m_layers.at(m_activeLayerIndex).rotation,
                                       m_elementEditStartSnapshot.layers.at(m_activeLayerIndex).rotation)) {
                        m_undoStack.push(m_elementEditStartSnapshot);
                        m_redoStack.clear();
                    }
                    updateImageDisplay(true);
                    updateActionStates();
                } else {
                    // 單純按一下旋轉按鈕：於上方顯示目前角度輸入框與「更新基準角度」按鈕
                    if (m_rotatePopover && m_rotatePopover->isVisible()) {
                        hideRotateAnglePopover();
                    } else {
                        showRotateAnglePopover();
                    }
                }
                m_rotateMovedDuringPress = false;
                mouseEvent->accept();
                return true;
            }
        }
    }

    // 【攔截 0.5】點擊或按住拖曳影像工作區：空白無背景時跳出新增背景，否則選取元素並可直接拖曳移動（附對齊參考線）
    if (watched == ui->imageLabel || watched == ui->imageScrollArea->viewport()) {
        if (event->type() == QEvent::MouseButtonPress && watched == ui->imageLabel) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton && !(m_layers.isEmpty() && !m_hasBackground) && !m_currentPixmap.isNull()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF clickLabelPos = mouseEvent->position();
#else
                const QPointF clickLabelPos = mouseEvent->localPos();
#endif
                if (m_workspacePivotOverlay && m_workspacePivotOverlay->isVisible()) {
                    QPointF clickedPivot;
                    if (m_workspacePivotOverlay->hitTest(clickLabelPos, &clickedPivot) >= 0) {
                        setActiveLayerPivot(clickedPivot);
                        mouseEvent->accept();
                        return true;
                    }
                }
                hideRotateAnglePopover();
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF labelPos = mouseEvent->position();
                const QPointF globalPos = mouseEvent->globalPosition();
#else
                const QPointF labelPos = mouseEvent->localPos();
                const QPointF globalPos = QPointF(mouseEvent->globalPos());
#endif
                const int hitIdx = hitTestLayerAtLabelPos(labelPos);
                if (hitIdx != m_activeLayerIndex) {
                    m_activeLayerIndex = hitIdx;
                    rebuildLayerListUI();
                    updateSelectionOverlay();
                    updateActionStates();
                }
                if (hitIdx >= 0 && hitIdx < m_layers.size()) {
                    m_isMovingElement = true;
                    m_elementMovedDuringPress = false;
                    m_elementDragStartGlobalPos = globalPos;
                    m_elementDragStartOffset = m_layers.at(hitIdx).offset;
                    m_elementEditStartSnapshot.layers = m_layers;
                    m_elementEditStartSnapshot.activeLayerIndex = m_activeLayerIndex;
                    m_elementEditStartSnapshot.hasBackground = m_hasBackground;
                    m_elementEditStartSnapshot.backgroundVisible = m_backgroundVisible;
                    m_elementEditStartSnapshot.backgroundName = m_backgroundName;
                    m_elementEditStartSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
                    m_elementEditStartSnapshot.backgroundSize = m_backgroundSize;
                    m_elementEditStartSnapshot.backgroundImage = m_backgroundImage;
                    m_elementEditStartSnapshot.backgroundColor = m_canvasBackgroundColor;
                }
                mouseEvent->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove && watched == ui->imageLabel) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (m_isMovingElement && (mouseEvent->buttons() & Qt::LeftButton) &&
                m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPointF globalPos = mouseEvent->globalPosition();
#else
                const QPointF globalPos = QPointF(mouseEvent->globalPos());
#endif
                if (!m_elementMovedDuringPress && (globalPos - m_elementDragStartGlobalPos).manhattanLength() > 2.0) {
                    m_elementMovedDuringPress = true;
                    ui->imageLabel->setCursor(Qt::SizeAllCursor);
                }
                if (m_elementMovedDuringPress) {
                    const double effectiveScale = qMax(0.001, m_baseScale * m_zoomFactor);
                    const QPointF deltaGlobal = globalPos - m_elementDragStartGlobalPos;
                    applyElementMoveWithSnap(m_elementDragStartOffset + deltaGlobal / effectiveScale);
                }
                mouseEvent->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                if (m_layers.isEmpty() && !m_hasBackground) {
                    onAddBackgroundClicked();
                    mouseEvent->accept();
                    return true;
                }
                if (watched == ui->imageLabel && m_isMovingElement) {
                    m_isMovingElement = false;
                    ui->imageLabel->unsetCursor();
                    hideSnapGuideLines();
                    if (m_elementMovedDuringPress) {
                        if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size() &&
                            m_activeLayerIndex < m_elementEditStartSnapshot.layers.size() &&
                            m_layers.at(m_activeLayerIndex).offset != m_elementEditStartSnapshot.layers.at(m_activeLayerIndex).offset) {
                            m_undoStack.push(m_elementEditStartSnapshot);
                            m_redoStack.clear();
                        }
                        updateImageDisplay(true);
                        updateActionStates();
                    }
                    m_elementMovedDuringPress = false;
                    mouseEvent->accept();
                    return true;
                }
            }
        }
    }

    // 【攔截 1】影像工作區尺寸變動：同步調整拖曳遮罩大小並動態重算 100% 最佳比例
    if (watched == ui->imageScrollArea && event->type() == QEvent::Resize) {
        if (m_dropOverlayLabel) {
            m_dropOverlayLabel->setGeometry(ui->imageScrollArea->rect());
        }
        updateCursorCoordPosition();
        if (!m_currentPixmap.isNull()) {
            m_baseScale = calculateFitScale();
            const bool isAnimating = m_sidebarAnimation &&
                                     m_sidebarAnimation->state() == QAbstractAnimation::Running;
            updateImageDisplay(!isAnimating);
        }
        return false;
    }

    // 【攔截 1.5】imageLabel 真正完成排版縮放後重新同步選取邊框，避免使用到舊尺寸導致邊框偏移
    if (watched == ui->imageLabel && event->type() == QEvent::Resize) {
        updateSelectionOverlay();
        return false;
    }

    // 【攔截 1.6】主要工作區鼠標座標指示（離開主要工作區時不計算並重置顯示）
    if (watched == ui->imageLabel && event->type() == QEvent::MouseMove) {
        if (m_cursorCoordLabel && !m_currentPixmap.isNull() && !m_displayedImageSize.isEmpty()) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const QPointF labelPos = mouseEvent->position();
#else
            const QPointF labelPos = mouseEvent->localPos();
#endif
            const double effectiveScale = qMax(0.001, m_baseScale * m_zoomFactor);
            const double scaleX = (m_currentPixmap.width() > 0)
                                      ? static_cast<double>(m_displayedImageSize.width()) / m_currentPixmap.width()
                                      : effectiveScale;
            const double scaleY = (m_currentPixmap.height() > 0)
                                      ? static_cast<double>(m_displayedImageSize.height()) / m_currentPixmap.height()
                                      : effectiveScale;
            const double pixmapOffsetX = (ui->imageLabel->width() - m_displayedImageSize.width()) / 2.0;
            const double pixmapOffsetY = (ui->imageLabel->height() - m_displayedImageSize.height()) / 2.0;

            const QPointF canvasPos(
                (labelPos.x() - pixmapOffsetX) / scaleX + m_canvasOrigin.x(),
                (labelPos.y() - pixmapOffsetY) / scaleY + m_canvasOrigin.y());
            const QRectF refRect = backgroundContentRect();
            const QPointF displayPos = (refRect.isValid() && !refRect.isEmpty())
                                           ? (canvasPos - refRect.topLeft())
                                           : canvasPos;

            m_cursorCoordLabel->setText(
                QStringLiteral("X: %1, Y: %2").arg(qRound(displayPos.x())).arg(qRound(displayPos.y())));
            updateCursorCoordPosition();
        }
    } else if ((watched == ui->imageLabel || watched == ui->imageScrollArea->viewport() || watched == ui->imageScrollArea) &&
               event->type() == QEvent::Leave) {
        if (m_cursorCoordLabel) {
            m_cursorCoordLabel->setText(QStringLiteral("X: --, Y: --"));
            updateCursorCoordPosition();
        }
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
    QImage imageToSave = m_currentImage;
    if (m_hasBackground && m_backgroundSize.isValid() && !m_backgroundSize.isEmpty() &&
        imageToSave.size() != m_backgroundSize) {
        imageToSave = imageToSave.copy(QRect(QPoint(0, 0), m_backgroundSize));
    }

    if (!imageToSave.save(filePath)) {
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
    finalizePendingLayerDrop();
    if (m_originalImage.isNull()) {
        return;
    }

    pushUndoSnapshot();
    m_redoStack.clear();

    m_layers.clear();
    LayerItem firstLayer;
    firstLayer.name = formatDefaultLayerName(1);
    firstLayer.image = m_originalImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    firstLayer.sourceImage = firstLayer.image;
    firstLayer.cropRect = firstLayer.sourceImage.rect();
    firstLayer.visible = true;
    firstLayer.opacity = 1.0;
    firstLayer.isBackground = false;
    firstLayer.isCustomName = false;
    m_layers.append(firstLayer);

    m_activeLayerIndex = 0;
    m_hasBackground = false;
    m_backgroundVisible = true;
    m_backgroundName.clear();
    m_isBackgroundCustomName = false;
    m_backgroundSize = QSize();
    m_backgroundImage = QImage();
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
    finalizePendingLayerDrop();
    if (m_undoStack.isEmpty()) {
        return;
    }

    CanvasSnapshot currentSnapshot;
    currentSnapshot.layers = m_layers;
    currentSnapshot.activeLayerIndex = m_activeLayerIndex;
    currentSnapshot.hasBackground = m_hasBackground;
    currentSnapshot.backgroundVisible = m_backgroundVisible;
    currentSnapshot.backgroundName = m_backgroundName;
    currentSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
    currentSnapshot.backgroundSize = m_backgroundSize;
    currentSnapshot.backgroundImage = m_backgroundImage;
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
    finalizePendingLayerDrop();
    if (m_redoStack.isEmpty()) {
        return;
    }

    CanvasSnapshot currentSnapshot;
    currentSnapshot.layers = m_layers;
    currentSnapshot.activeLayerIndex = m_activeLayerIndex;
    currentSnapshot.hasBackground = m_hasBackground;
    currentSnapshot.backgroundVisible = m_backgroundVisible;
    currentSnapshot.backgroundName = m_backgroundName;
    currentSnapshot.isBackgroundCustomName = m_isBackgroundCustomName;
    currentSnapshot.backgroundSize = m_backgroundSize;
    currentSnapshot.backgroundImage = m_backgroundImage;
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

    // 停用檢視的圖層不可編輯，僅能套用至已選取且開啟檢視的作用中圖層
    if (!m_layers.isEmpty()) {
        if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size() ||
            !m_layers.at(m_activeLayerIndex).visible) {
            ui->statusbar->showMessage(
                localizedText(
                    QStringLiteral("請先選取一個已開啟檢視的圖層再進行編輯"),
                    QStringLiteral("Please select a visible layer before editing")),
                3000);
            return;
        }
        pushUndoSnapshot();
    }
    m_redoStack.clear();

    const QImage converted = newImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (m_layers.isEmpty()) {
        LayerItem firstLayer;
        firstLayer.name = formatDefaultLayerName(1);
        firstLayer.image = converted;
        firstLayer.sourceImage = converted;
        firstLayer.cropRect = converted.rect();
        firstLayer.visible = true;
        firstLayer.opacity = 1.0;
        firstLayer.isBackground = false;
        firstLayer.isCustomName = false;
        m_layers.append(firstLayer);
        m_activeLayerIndex = 0;
    } else {
        m_layers[m_activeLayerIndex].image = converted;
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
    ui->imageLabel->unsetCursor();

    const double effectiveScale = m_baseScale * m_zoomFactor;
    const int targetWidth = qMax(1, qRound(m_currentPixmap.width() * effectiveScale));
    const int targetHeight = qMax(1, qRound(m_currentPixmap.height() * effectiveScale));

    QPixmap scaledPixmap = m_currentPixmap.scaled(
        targetWidth,
        targetHeight,
        Qt::KeepAspectRatio,
        smooth ? Qt::SmoothTransformation : Qt::FastTransformation
        );
    if (m_hasBackground && m_backgroundImage.isNull() && scaledPixmap.width() > 1 && scaledPixmap.height() > 1) {
        // 僅於純色／透明矩形背景的預覽畫面描繪邊框線（不規則或圓形圖片背景不加方框，且不影響儲存成品）
        QPainter borderPainter(&scaledPixmap);
        borderPainter.setPen(QPen(QColor(135, 135, 145), 1));
        borderPainter.setBrush(Qt::NoBrush);
        borderPainter.drawRect(0, 0, scaledPixmap.width() - 1, scaledPixmap.height() - 1);
    }
    m_displayedImageSize = scaledPixmap.size();
    ui->imageLabel->setPixmap(scaledPixmap);

    updateSelectionOverlay();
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
    ui->addBackgroundButton->setText(
        m_hasBackground
            ? localizedText(QStringLiteral("移除背景"), QStringLiteral("Remove Background"))
            : localizedText(QStringLiteral("新增背景"), QStringLiteral("Add Background")));

    const bool hasEditableElement = (m_activeLayerIndex >= 0 &&
                                     m_activeLayerIndex < m_layers.size() &&
                                     m_layers.at(m_activeLayerIndex).visible &&
                                     !m_layers.at(m_activeLayerIndex).image.isNull());
    if (m_opacitySlider) {
        m_opacitySlider->setEnabled(hasEditableElement);
        const int pct = hasEditableElement
                            ? qRound(qBound(0.0, m_layers.at(m_activeLayerIndex).opacity, 1.0) * 100.0)
                            : 100;
        const QSignalBlocker blocker(m_opacitySlider);
        m_opacitySlider->setValue(pct);
        if (m_opacityPercentLabel) {
            m_opacityPercentLabel->setText(QStringLiteral("%1%").arg(pct));
        }
    }
    if (m_cropElementButton) {
        m_cropElementButton->setEnabled(hasEditableElement);
    }
    updateElementInfoPanel();
}