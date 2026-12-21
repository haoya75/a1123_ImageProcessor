// imageprocessor.h
#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QImage>
#include <array>

/**
 * @brief 純影像資料處理類別（不耦合任何 UI 元件）
 */
class ImageProcessor
{
public:
    struct HistogramResult
    {
        std::array<int, 256> bins{}; // 0~255 各灰階出現次數，預設全為 0
        int maxCount = 0;            // 最大 bin 的像素數
        qint64 totalPixels = 0;      // 總像素數（寬 × 高）
        int width = 0;
        int height = 0;

        [[nodiscard]] bool isEmpty() const noexcept { return totalPixels == 0; }
    };

    /**
     * @brief 從原始未縮放的 QImage 統計 256 階灰階直方圖
     * @param image 原始 QImage（若為空圖則回傳全 0 的結果）
     */
    [[nodiscard]] static HistogramResult computeGrayscaleHistogram(const QImage &image);
};

#endif // IMAGEPROCESSOR_H