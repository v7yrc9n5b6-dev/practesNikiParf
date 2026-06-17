#include "rlecompressor.h"
#include <QDebug>
#include <QMap>

RLECompressor::RLECompressor()
{
}

RLECompressor::~RLECompressor()
{
}

// ============================================
// ОСНОВНАЯ ФУНКЦИЯ СЖАТИЯ RLE
// ============================================

QByteArray RLECompressor::compress(const QByteArray &data)
{
    if (data.isEmpty()) {
        return QByteArray();
    }

    QByteArray compressed;
    int i = 0;
    int dataSize = data.size();

    while (i < dataSize) {
        int count = 1;
        char currentChar = data[i];

        // Подсчёт повторяющихся символов
        while (i + count < dataSize && data[i + count] == currentChar) {
            count++;
        }

        // Записываем символ
        compressed.append(currentChar);

        // Записываем количество (если больше 1)
        if (count > 1) {
            compressed.append(static_cast<char>(count));
        }

        i += count;
    }

    return compressed;
}

// ============================================
// ФУНКЦИЯ РАСПАКОВКИ RLE
// ============================================

QByteArray RLECompressor::decompress(const QByteArray &compressedData)
{
    if (compressedData.isEmpty()) {
        return QByteArray();
    }

    QByteArray decompressed;
    int i = 0;
    int dataSize = compressedData.size();

    while (i < dataSize) {
        char currentChar = compressedData[i];
        i++;

        int count = 1;

        // Если есть следующий байт, проверяем, не является ли он числом
        if (i < dataSize) {
            char nextByte = compressedData[i];
            // Если следующий байт - число (количество повторений)
            if (nextByte >= 2 && nextByte <= 255) {
                count = static_cast<unsigned char>(nextByte);
                i++;
            }
        }

        // Добавляем символ count раз
        for (int j = 0; j < count; j++) {
            decompressed.append(currentChar);
        }
    }

    return decompressed;
}

// ============================================
// ПРОВЕРКА, ЯВЛЯЕТСЯ ЛИ ДАННЫЕ СЖАТЫМИ RLE
// ============================================

bool RLECompressor::isRLECompressed(const QByteArray &data)
{
    if (data.isEmpty()) {
        return false;
    }

    // Простая проверка: сжатые данные обычно короче
    // и содержат повторяющиеся паттерны
    // Это упрощённая проверка
    return data.size() > 0;
}

// ============================================
// ИНФОРМАЦИЯ О СЖАТИИ
// ============================================

QString RLECompressor::getCompressionInfo(const QByteArray &original,
                                          const QByteArray &compressed)
{
    qint64 originalSize = original.size();
    qint64 compressedSize = compressed.size();
    double compressionRatio = 0.0;

    if (originalSize > 0) {
        compressionRatio = (1.0 - (double)compressedSize / originalSize) * 100.0;
    }

    return QString("Оригинальный размер: %1 байт\n"
                   "Сжатый размер: %2 байт\n"
                   "Сжатие: %3%")
        .arg(originalSize)
        .arg(compressedSize)
        .arg(compressionRatio, 0, 'f', 1);
}

// ============================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================

QByteArray RLECompressor::encodeRLE(const QByteArray &data)
{
    // Упрощённая версия сжатия (для совместимости)
    return compress(data);
}

QByteArray RLECompressor::decodeRLE(const QByteArray &data)
{
    // Упрощённая версия распаковки (для совместимости)
    return decompress(data);
}