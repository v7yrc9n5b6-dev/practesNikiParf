#include "huffmancompressor.h"
#include <QDebug>
#include <algorithm>

HuffmanCompressor::HuffmanCompressor() {}
HuffmanCompressor::~HuffmanCompressor() {}

// ============================================
// ПОСТРОЕНИЕ ДЕРЕВА ХАФФМАНА
// ============================================

HuffmanCompressor::Node* HuffmanCompressor::buildTree(const QMap<char, int>& freq)
{
    QVector<Node*> nodes;
    for (auto it = freq.begin(); it != freq.end(); ++it) {
        nodes.append(new Node(it.key(), it.value()));
    }

    if (nodes.isEmpty()) return nullptr;
    if (nodes.size() == 1) return nodes[0];

    while (nodes.size() > 1) {
        std::sort(nodes.begin(), nodes.end(), [](Node* a, Node* b) {
            return a->freq < b->freq;
        });

        Node* left = nodes[0];
        Node* right = nodes[1];
        nodes.removeAt(0);
        nodes.removeAt(0);
        nodes.append(new Node(left, right));
    }

    return nodes[0];
}

// ============================================
// ГЕНЕРАЦИЯ КОДОВ
// ============================================

void HuffmanCompressor::generateCodes(Node* node, QString code, QMap<char, QString>& codes)
{
    if (!node) return;
    if (node->left == nullptr && node->right == nullptr) {
        codes[node->symbol] = code.isEmpty() ? "0" : code;
        return;
    }
    generateCodes(node->left, code + "0", codes);
    generateCodes(node->right, code + "1", codes);
}

// ============================================
// УДАЛЕНИЕ ДЕРЕВА
// ============================================

void HuffmanCompressor::deleteTree(Node* node)
{
    if (node) {
        deleteTree(node->left);
        deleteTree(node->right);
        delete node;
    }
}

// ============================================
// СЖАТИЕ ХАФФМАНА
// ============================================

QByteArray HuffmanCompressor::compress(const QByteArray &data)
{
    qDebug() << "=== HuffmanCompressor::compress START ===";

    if (data.isEmpty()) {
        qDebug() << "Data empty";
        return QByteArray();
    }

    qDebug() << "Data size:" << data.size();

    // 1. Подсчет частот
    QMap<char, int> freq;
    for (char c : data) {
        freq[c]++;
    }
    qDebug() << "Unique symbols:" << freq.size();

    // 2. Если один символ
    if (freq.size() == 1) {
        qDebug() << "Only one unique symbol";
        QByteArray result;
        char c = data[0];
        result.append(c);
        result.append('\0');
        result.append(data);
        return result;
    }

    // 3. Построение дерева
    Node* root = buildTree(freq);
    if (!root) {
        qDebug() << "Tree build failed";
        return QByteArray();
    }

    // 4. Генерация кодов
    QMap<char, QString> codes;
    generateCodes(root, "", codes);
    qDebug() << "Codes generated:" << codes.size();

    // 5. Кодирование
    QString encoded;
    for (char c : data) {
        encoded += codes.value(c, "");
    }
    qDebug() << "Encoded length:" << encoded.size();

    // 6. Формирование результата
    QByteArray result;

    // Записываем количество символов
    quint32 count = freq.size();
    result.append((char*)&count, sizeof(quint32));

    // Записываем таблицу частот
    for (auto it = freq.begin(); it != freq.end(); ++it) {
        result.append(it.key()); // символ
        quint32 f = it.value();  // частота
        result.append((char*)&f, sizeof(quint32));
    }

    // Записываем длину закодированной строки
    quint32 len = encoded.size();
    result.append((char*)&len, sizeof(quint32));

    // Записываем закодированные данные (как есть)
    result.append(encoded.toUtf8());

    deleteTree(root);
    qDebug() << "Result size:" << result.size();
    return result;
}

// ============================================
// РАСПАКОВКА ХАФФМАНА
// ============================================

QByteArray HuffmanCompressor::decompress(const QByteArray &compressedData)
{
    qDebug() << "=== HuffmanCompressor::decompress START ===";

    if (compressedData.isEmpty()) {
        qDebug() << "Data empty";
        return QByteArray();
    }

    qDebug() << "Compressed size:" << compressedData.size();

    int pos = 0;

    // 1. Читаем количество символов
    quint32 count;
    memcpy(&count, compressedData.data() + pos, sizeof(quint32));
    pos += sizeof(quint32);
    qDebug() << "Symbol count:" << count;

    // 2. Читаем таблицу частот
    QMap<char, int> freq;
    for (quint32 i = 0; i < count; ++i) {
        char symbol = compressedData[pos];
        pos += 1;
        quint32 f;
        memcpy(&f, compressedData.data() + pos, sizeof(quint32));
        pos += sizeof(quint32);
        freq[symbol] = f;
    }
    qDebug() << "Frequencies read:" << freq.size();

    // 3. Если один символ
    if (count == 1) {
        QByteArray result;
        char c = compressedData[0];
        QByteArray data = compressedData.mid(1);
        for (int i = 0; i < data.size(); ++i) {
            result.append(c);
        }
        return result;
    }

    // 4. Читаем длину закодированной строки
    quint32 encodedLen;
    memcpy(&encodedLen, compressedData.data() + pos, sizeof(quint32));
    pos += sizeof(quint32);
    qDebug() << "Encoded length:" << encodedLen;

    // 5. Читаем закодированные данные
    QByteArray encodedData = compressedData.mid(pos);
    QString encoded = QString::fromUtf8(encodedData);
    qDebug() << "Encoded data size:" << encoded.size();

    // 6. Восстанавливаем дерево
    Node* root = buildTree(freq);
    if (!root) {
        qDebug() << "Tree build failed";
        return QByteArray();
    }

    // 7. Декодирование
    QByteArray result;
    Node* current = root;
    for (int i = 0; i < encoded.size(); ++i) {
        if (encoded[i] == '0') {
            current = current->left;
        } else {
            current = current->right;
        }

        if (current->left == nullptr && current->right == nullptr) {
            result.append(current->symbol);
            current = root;
        }
    }

    deleteTree(root);
    qDebug() << "Decompressed size:" << result.size();
    return result;
}

// ============================================
// ИНФОРМАЦИЯ О СЖАТИИ
// ============================================

QString HuffmanCompressor::getCompressionInfo(const QByteArray &original,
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
                   "Сжатие: %3%\n"
                   "Метод: Хаффман")
        .arg(originalSize)
        .arg(compressedSize)
        .arg(compressionRatio, 0, 'f', 1);
}