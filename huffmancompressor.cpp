#include "huffmancompressor.h"
#include <QDebug>
#include <QMap>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <cstring>

// ============================================
// СТРУКТУРА УЗЛА ДЕРЕВА
// ============================================

struct HuffmanNode {
    char symbol;
    int freq;
    HuffmanNode* left;
    HuffmanNode* right;

    HuffmanNode(char s, int f)
        : symbol(s), freq(f), left(nullptr), right(nullptr) {}

    HuffmanNode(HuffmanNode* l, HuffmanNode* r)
        : symbol(0), freq(l->freq + r->freq), left(l), right(r) {}
};

// ============================================
// ВНУТРЕННИЕ ФУНКЦИИ (static)
// ============================================

// Подсчёт частот символов
static QMap<char, int> count_frequencies(const QByteArray &data)
{
    QMap<char, int> freq;
    for (char c : data) {
        freq[c]++;
    }
    return freq;
}

// Построение дерева Хаффмана
static HuffmanNode* build_tree(const QMap<char, int> &freq)
{
    if (freq.isEmpty()) return nullptr;

    QVector<HuffmanNode*> nodes;
    for (auto it = freq.begin(); it != freq.end(); ++it) {
        nodes.append(new HuffmanNode(it.key(), it.value()));
    }

    if (nodes.size() == 1) return nodes[0];

    while (nodes.size() > 1) {
        std::sort(nodes.begin(), nodes.end(), [](HuffmanNode* a, HuffmanNode* b) {
            return a->freq < b->freq;
        });

        HuffmanNode* left = nodes[0];
        HuffmanNode* right = nodes[1];
        nodes.remove(0, 2);

        HuffmanNode* parent = new HuffmanNode(left, right);

        auto pos = std::lower_bound(nodes.begin(), nodes.end(), parent,
                                    [](HuffmanNode* a, HuffmanNode* b) {
                                        return a->freq < b->freq;
                                    });
        nodes.insert(pos, parent);
    }

    return nodes[0];
}

// Генерация кодов Хаффмана
static void generate_codes(HuffmanNode* node, const QString &code, QMap<char, QString> &codes)
{
    if (!node) return;

    if (node->left == nullptr && node->right == nullptr) {
        codes[node->symbol] = code.isEmpty() ? "0" : code;
        return;
    }

    generate_codes(node->left, code + "0", codes);
    generate_codes(node->right, code + "1", codes);
}

// Удаление дерева
static void delete_tree(HuffmanNode* node)
{
    if (node) {
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }
}

// Вычисление глубины дерева
static int tree_depth(HuffmanNode* node)
{
    if (!node) return 0;
    if (node->left == nullptr && node->right == nullptr) return 1;
    return 1 + std::max(tree_depth(node->left), tree_depth(node->right));
}

// ============================================
// СЕРИАЛИЗАЦИЯ / ДЕСЕРИАЛИЗАЦИЯ БИТОВ
// ============================================

static QByteArray bits_to_bytes(const QString &bits)
{
    QByteArray result;
    int bitIndex = 0;
    char currentByte = 0;

    for (int i = 0; i < bits.size(); ++i) {
        if (bits[i] == '1') {
            currentByte |= (1 << (7 - bitIndex));
        }
        bitIndex++;

        if (bitIndex == 8 || i == bits.size() - 1) {
            result.append(currentByte);
            currentByte = 0;
            bitIndex = 0;
        }
    }

    return result;
}

static QString bytes_to_bits(const QByteArray &bytes, int bitCount)
{
    QString result;
    result.reserve(bitCount);

    for (int i = 0; i < bitCount; ++i) {
        int byteIndex = i / 8;
        int bitIndex = 7 - (i % 8);
        if ((bytes[byteIndex] >> bitIndex) & 1) {
            result.append('1');
        } else {
            result.append('0');
        }
    }

    return result;
}

// ============================================
// ФОРМАТ СЖАТЫХ ДАННЫХ (всегда одинаковый заголовок!)
//
//   [quint32 uniqueSymbolCount]
//   { [char symbol][quint32 freq] } * uniqueSymbolCount
//
//   если uniqueSymbolCount == 1:
//       -- больше ничего не пишем, символ повторяется freq раз
//   иначе:
//       [quint32 encodedBitLength]
//       [биты закодированных данных, упакованные в байты]
//
// Раньше для случая "один уникальный символ" использовался ДРУГОЙ,
// укороченный формат без заголовка, а декомпрессор всегда читал
// заголовок безусловно - это и было причиной повреждения файлов
// (а ещё в дереве с одним листом ломался битовый decode-цикл).
// Теперь формат всегда единообразен и однозначен.
// ============================================

QByteArray huffman_compress(const QByteArray &data)
{
    qDebug() << "=== Huffman Compress START ===";
    qDebug() << "Input size:" << data.size();

    QByteArray result;
    if (data.isEmpty()) {
        qDebug() << "Empty data, returning empty";
        return result;
    }

    // 1. Подсчёт частот
    QMap<char, int> freq = count_frequencies(data);
    qDebug() << "Unique symbols:" << freq.size();

    // 2. Заголовок: количество уникальных символов
    quint32 count = static_cast<quint32>(freq.size());
    result.append(reinterpret_cast<const char*>(&count), sizeof(quint32));

    // 3. Таблица частот
    for (auto it = freq.begin(); it != freq.end(); ++it) {
        result.append(it.key());
        quint32 f = static_cast<quint32>(it.value());
        result.append(reinterpret_cast<const char*>(&f), sizeof(quint32));
    }

    // 4. Особый случай: один уникальный символ - битовый поток не нужен,
    //    при распаковке просто повторим символ freq раз
    if (freq.size() == 1) {
        qDebug() << "Single unique symbol, no bitstream needed";
        qDebug() << "Compressed size:" << result.size();
        qDebug() << "=== Huffman Compress END ===";
        return result;
    }

    // 5. Построение дерева и генерация кодов
    HuffmanNode* root = build_tree(freq);
    if (!root) {
        qDebug() << "Tree build failed";
        return QByteArray();
    }

    QMap<char, QString> codes;
    generate_codes(root, "", codes);
    qDebug() << "Codes generated:" << codes.size();

    // 6. Кодирование данных
    QString encoded;
    encoded.reserve(data.size() * 2);
    for (char c : data) {
        encoded += codes.value(c);
    }
    qDebug() << "Encoded length:" << encoded.size();

    // 7. Длина закодированной строки + сами данные
    quint32 len = static_cast<quint32>(encoded.size());
    result.append(reinterpret_cast<const char*>(&len), sizeof(quint32));
    result.append(bits_to_bytes(encoded));

    delete_tree(root);

    qDebug() << "Compressed size:" << result.size();
    qDebug() << "=== Huffman Compress END ===";

    return result;
}

QByteArray huffman_decompress(const QByteArray &data)
{
    qDebug() << "=== Huffman Decompress START ===";
    qDebug() << "Input size:" << data.size();

    QByteArray result;
    if (data.isEmpty()) {
        qDebug() << "Empty data, returning empty";
        return result;
    }

    int pos = 0;

    // 1. Читаем количество уникальных символов
    if (pos + static_cast<int>(sizeof(quint32)) > data.size()) {
        qDebug() << "Corrupted data: header too small";
        return result;
    }
    quint32 count;
    memcpy(&count, data.constData() + pos, sizeof(quint32));
    pos += sizeof(quint32);
    qDebug() << "Symbol count:" << count;

    if (count == 0) {
        qDebug() << "Corrupted data: zero symbol count";
        return result;
    }

    // 2. Читаем таблицу частот
    QMap<char, int> freq;
    for (quint32 i = 0; i < count; ++i) {
        if (pos + 1 + static_cast<int>(sizeof(quint32)) > data.size()) {
            qDebug() << "Corrupted data: frequency table truncated";
            return result;
        }
        char symbol = data[pos];
        pos += 1;
        quint32 f;
        memcpy(&f, data.constData() + pos, sizeof(quint32));
        pos += sizeof(quint32);
        freq[symbol] = static_cast<int>(f);
    }
    qDebug() << "Frequencies read:" << freq.size();

    // 3. Особый случай: один уникальный символ - просто повторяем его
    if (count == 1) {
        const char symbol = freq.firstKey();
        const int repeatCount = freq.first();
        if (repeatCount > 0) {
            result.fill(symbol, repeatCount);
        }
        qDebug() << "Single symbol decompressed, size:" << result.size();
        qDebug() << "=== Huffman Decompress END ===";
        return result;
    }

    // 4. Читаем длину закодированной строки
    if (pos + static_cast<int>(sizeof(quint32)) > data.size()) {
        qDebug() << "Corrupted data: missing encoded length";
        return result;
    }
    quint32 encodedLen;
    memcpy(&encodedLen, data.constData() + pos, sizeof(quint32));
    pos += sizeof(quint32);
    qDebug() << "Encoded length:" << encodedLen;

    // 5. Читаем закодированные данные
    const int byteCount = (encodedLen + 7) / 8;
    if (pos + byteCount > data.size()) {
        qDebug() << "Corrupted data: encoded bytes truncated";
        return result;
    }
    QByteArray encodedBytes = data.mid(pos, byteCount);
    QString encoded = bytes_to_bits(encodedBytes, encodedLen);
    qDebug() << "Encoded bits restored, size:" << encoded.size();

    // 6. Восстанавливаем дерево
    HuffmanNode* root = build_tree(freq);
    if (!root || (!root->left && !root->right)) {
        // count > 1 гарантирует, что дерево не должно быть одиночным листом,
        // но проверяем на всякий случай, чтобы не разыменовать nullptr ниже
        qDebug() << "Tree build failed or degenerate tree";
        delete_tree(root);
        return result;
    }

    // 7. Декодирование
    result.reserve(encodedLen); // верхняя оценка
    HuffmanNode* current = root;
    for (int i = 0; i < encoded.size(); ++i) {
        current = (encoded[i] == '0') ? current->left : current->right;

        if (!current) {
            qDebug() << "Decode error: invalid bit sequence at" << i;
            break;
        }

        if (current->left == nullptr && current->right == nullptr) {
            result.append(current->symbol);
            current = root;
        }
    }

    delete_tree(root);

    qDebug() << "Decompressed size:" << result.size();
    qDebug() << "=== Huffman Decompress END ===";

    return result;
}

// ============================================
// ДОПОЛНИТЕЛЬНЫЕ ФУНКЦИИ
// ============================================

HuffmanInfo huffman_get_info(const QByteArray &original, const QByteArray &compressed)
{
    HuffmanInfo info{};

    info.original_size = original.size();
    info.compressed_size = compressed.size();

    if (info.original_size > 0 && info.compressed_size > 0) {
        info.ratio = static_cast<double>(info.compressed_size) / info.original_size;
        info.saved_percent = (1.0 - info.ratio) * 100.0;
    } else {
        info.ratio = 1.0;
        info.saved_percent = 0.0;
    }

    QMap<char, int> freq = count_frequencies(original);
    info.unique_symbols = freq.size();

    if (compressed.size() >= static_cast<int>(sizeof(quint32))) {
        int pos = 0;
        quint32 count;
        memcpy(&count, compressed.constData() + pos, sizeof(quint32));
        pos += sizeof(quint32);

        QMap<char, int> f;
        bool ok = true;
        for (quint32 i = 0; i < count && ok; ++i) {
            if (pos + 1 + static_cast<int>(sizeof(quint32)) > compressed.size()) {
                ok = false;
                break;
            }
            char symbol = compressed[pos];
            pos += 1;
            quint32 freqVal;
            memcpy(&freqVal, compressed.constData() + pos, sizeof(quint32));
            pos += sizeof(quint32);
            f[symbol] = static_cast<int>(freqVal);
        }

        if (ok && !f.isEmpty()) {
            HuffmanNode* root = build_tree(f);
            info.tree_depth = tree_depth(root);
            delete_tree(root);
        } else {
            info.tree_depth = 0;
        }
    } else {
        info.tree_depth = 0;
    }

    return info;
}

QString huffman_info_to_string(const HuffmanInfo &info)
{
    return QString("=== Huffman Compression Info ===\n"
                   "Original size: %1 bytes\n"
                   "Compressed size: %2 bytes\n"
                   "Compression ratio: %3\n"
                   "Saved: %4%\n"
                   "Unique symbols: %5\n"
                   "Tree depth: %6")
        .arg(info.original_size)
        .arg(info.compressed_size)
        .arg(info.ratio, 0, 'f', 2)
        .arg(info.saved_percent, 0, 'f', 1)
        .arg(info.unique_symbols)
        .arg(info.tree_depth);
}
