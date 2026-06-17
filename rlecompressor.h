#ifndef RLECOMPRESSOR_H
#define RLECOMPRESSOR_H

#include <QByteArray>
#include <QString>

class RLECompressor
{
public:
    RLECompressor();
    ~RLECompressor();

    // ===== ОСНОВНЫЕ ФУНКЦИИ =====

    // Сжатие данных алгоритмом RLE
    static QByteArray compress(const QByteArray &data);

    // Распаковка данных (восстановление)
    static QByteArray decompress(const QByteArray &compressedData);

    // Проверка, является ли файл сжатым RLE
    static bool isRLECompressed(const QByteArray &data);

    // Получить информацию о сжатии
    static QString getCompressionInfo(const QByteArray &original,
                                      const QByteArray &compressed);

private:
    // Вспомогательные функции
    static QByteArray encodeRLE(const QByteArray &data);
    static QByteArray decodeRLE(const QByteArray &data);
};

#endif // RLECOMPRESSOR_H