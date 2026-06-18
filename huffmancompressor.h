#ifndef HUFFMANCOMPRESSOR_H
#define HUFFMANCOMPRESSOR_H

#include <QByteArray>
#include <QString>
#include <QMap>

class HuffmanCompressor
{
public:
    HuffmanCompressor();
    ~HuffmanCompressor();

    static QByteArray compress(const QByteArray &data);
    static QByteArray decompress(const QByteArray &compressedData);
    static QString getCompressionInfo(const QByteArray &original,
                                      const QByteArray &compressed);

private:
    struct Node {
        char symbol;
        int freq;
        Node* left;
        Node* right;
        Node(char s, int f) : symbol(s), freq(f), left(nullptr), right(nullptr) {}
        Node(Node* l, Node* r) : symbol(0), freq(l->freq + r->freq), left(l), right(r) {}
    };

    static Node* buildTree(const QMap<char, int>& freq);
    static void generateCodes(Node* node, QString code, QMap<char, QString>& codes);
    static void deleteTree(Node* node);
};

#endif // HUFFMANCOMPRESSOR_H