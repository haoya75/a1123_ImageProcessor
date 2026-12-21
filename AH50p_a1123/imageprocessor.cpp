// imageprocessor.cpp
#include "imageprocessor.h"
#include <algorithm>

ImageProcessor::HistogramResult ImageProcessor::computeGrayscaleHistogram(const QImage &image)
{
    HistogramResult result{};

    // 邊界條件防呆：空圖直接回傳全 0 結果
    if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
        return result;
    }

    // 轉為 8-bit 灰階格式（若原本即為 Grayscale8 則零拷貝，且不影響原圖尺寸）
    const QImage gray = (image.format() == QImage::Format_Grayscale8)
                            ? image
                            : image.convertToFormat(QImage::Format_Grayscale8);

    const int w = gray.width();
    const int h = gray.height();
    result.width = w;
    result.height = h;
    result.totalPixels = static_cast<qint64>(w) * static_cast<qint64>(h);

    for (int y = 0; y < h; ++y) {
        const uchar *line = gray.constScanLine(y);
        for (int x = 0; x < w; ++x) {
            result.bins[line[x]] += 1;
        }
    }

    const auto it = std::max_element(result.bins.cbegin(), result.bins.cend());
    result.maxCount = (it != result.bins.cend()) ? *it : 0;

    return result;
}