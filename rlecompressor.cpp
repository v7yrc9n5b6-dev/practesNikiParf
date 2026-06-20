#include "rlecompressor.h"
#include <QDebug>

// ============================================
// RLE (Run-Length Encoding)
//
// Формат: последовательность записей фиксированной длины:
//   [байт-символ (1 байт)] [количество повторов (1 байт, 1..255)]
//
// Работаем строго с сырыми байтами (unsigned char), НЕ интерпретируем
// данные как UTF-8 текст — это бинарные данные любого файла,
// поэтому никаких "угадываний" длины символа быть не должно.
// Формат всегда однозначен при распаковке.
// ============================================

QByteArray rle_compress(const QByteArray &data)
{
    qDebug() << "=== RLE Compress START ===";
    qDebug() << "Input size:" << data.size();

    QByteArray result;
    if (data.isEmpty()) {
        qDebug() << "Empty data, returning empty";
        return result;
    }

    const int size = data.size();
    result.reserve(size); // грубая оценка
    int i = 0;

    while (i < size) {
        const unsigned char symbol = static_cast<unsigned char>(data[i]);
        int runLength = 1;

        // Считаем повтор, но не больше 255 - столько влезает в 1 байт
        while (i + runLength < size &&
               static_cast<unsigned char>(data[i + runLength]) == symbol &&
               runLength < 255) {
            ++runLength;
        }

        result.append(static_cast<char>(symbol));
        result.append(static_cast<char>(runLength));

        i += runLength;
    }

    qDebug() << "Compressed size:" << result.size();
    qDebug() << "=== RLE Compress END ===";
    return result;
}

QByteArray rle_decompress(const QByteArray &data)
{
    qDebug() << "=== RLE Decompress START ===";
    qDebug() << "Input size:" << data.size();

    QByteArray result;
    if (data.isEmpty()) {
        qDebug() << "Empty data, returning empty";
        return result;
    }

    if (data.size() % 2 != 0) {
        qDebug() << "Corrupted RLE stream: odd length (" << data.size() << ")";
        return result;
    }

    result.reserve(data.size() * 2); // грубая оценка
    int pos = 0;

    while (pos + 1 < data.size()) {
        const unsigned char symbol = static_cast<unsigned char>(data[pos]);
        const unsigned char count  = static_cast<unsigned char>(data[pos + 1]);
        pos += 2;

        if (count == 0) {
            qDebug() << "Corrupted RLE stream: zero run length at pos" << pos;
            break;
        }

        result.append(static_cast<qsizetype>(count), static_cast<char>(symbol));
    }

    qDebug() << "Decompressed size:" << result.size();
    qDebug() << "=== RLE Decompress END ===";
    return result;
}

// ============================================
// ДОПОЛНИТЕЛЬНЫЕ ФУНКЦИИ
// ============================================

bool rle_is_compressed(const QByteArray &data)
{
    // Чисто эвристическая проверка: чётная длина и не пусто.
    // Стопроцентно надёжно отличить RLE-поток от произвольных данных
    // в этом формате невозможно — используется только для подсказки UI.
    return data.size() >= 2 && data.size() % 2 == 0;
}

CompressionInfo rle_get_info(const QByteArray &original, const QByteArray &compressed)
{
    CompressionInfo info;

    info.original_size = original.size();
    info.compressed_size = compressed.size();

    if (info.original_size > 0 && info.compressed_size > 0) {
        info.ratio = static_cast<double>(info.compressed_size) / info.original_size;
        info.saved_percent = (1.0 - info.ratio) * 100.0;
    } else {
        info.ratio = 1.0;
        info.saved_percent = 0.0;
    }

    return info;
}

QString rle_info_to_string(const CompressionInfo &info)
{
    return QString("=== RLE Compression Info ===\n"
                   "Original size: %1 bytes\n"
                   "Compressed size: %2 bytes\n"
                   "Compression ratio: %3\n"
                   "Saved: %4%")
        .arg(info.original_size)
        .arg(info.compressed_size)
        .arg(info.ratio, 0, 'f', 2)
        .arg(info.saved_percent, 0, 'f', 1);
}
