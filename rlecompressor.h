#ifndef RLECOMPRESSOR_H
#define RLECOMPRESSOR_H

#include <QByteArray>
#include <QString>

// ============================================
// ОСНОВНЫЕ ФУНКЦИИ
// ============================================

QByteArray rle_compress(const QByteArray &data);
QByteArray rle_decompress(const QByteArray &data);

// ============================================
// ДОПОЛНИТЕЛЬНЫЕ ФУНКЦИИ
// ============================================

// Проверка, является ли файл сжатым RLE (эвристика, для UI)
bool rle_is_compressed(const QByteArray &data);

// Информация о сжатии (размеры, коэффициент)
struct CompressionInfo {
    qint64 original_size;
    qint64 compressed_size;
    double ratio;
    double saved_percent;
};

CompressionInfo rle_get_info(const QByteArray &original, const QByteArray &compressed);
QString rle_info_to_string(const CompressionInfo &info);

#endif // RLECOMPRESSOR_H
