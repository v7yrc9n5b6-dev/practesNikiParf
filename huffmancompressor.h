#ifndef HUFFMANCOMPRESSOR_H
#define HUFFMANCOMPRESSOR_H

#include <QByteArray>
#include <QString>

// ============================================
// ОСНОВНЫЕ ФУНКЦИИ
// ============================================

QByteArray huffman_compress(const QByteArray &data);
QByteArray huffman_decompress(const QByteArray &data);

// ============================================
// ДОПОЛНИТЕЛЬНЫЕ ФУНКЦИИ
// ============================================

// Информация о сжатии
struct HuffmanInfo {
    qint64 original_size;
    qint64 compressed_size;
    double ratio;
    double saved_percent;
    int unique_symbols;
    int tree_depth;
};

HuffmanInfo huffman_get_info(const QByteArray &original, const QByteArray &compressed);
QString huffman_info_to_string(const HuffmanInfo &info);

#endif // HUFFMANCOMPRESSOR_H
