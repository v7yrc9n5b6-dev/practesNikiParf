#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "rlecompressor.h"
#include "huffmancompressor.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QDir>
#include <QDebug>
#include <QDateTime>

// ============================================
// XOR ШИФРОВАНИЕ / ДЕШИФРОВАНИЕ
// ============================================
static QByteArray xorEncryptDecrypt(const QByteArray &data, const QString &password)
{
    if (password.isEmpty() || data.isEmpty()) {
        return data;
    }

    QByteArray result = data;
    QByteArray pwd = password.toUtf8();
    int pwdLen = pwd.size();

    for (int i = 0; i < result.size(); ++i) {
        result[i] = result[i] ^ pwd[i % pwdLen];
    }

    return result;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    qDebug() << "=== MainWindow Constructor START ===";
    ui->setupUi(this);
    qDebug() << "setupUi completed";

    connect(ui->addFilesButton, &QPushButton::clicked, this, &MainWindow::onAddFilesClicked);
    connect(ui->addFolderButton, &QPushButton::clicked, this, &MainWindow::onAddFolderClicked);
    connect(ui->removeFileButton, &QPushButton::clicked, this, &MainWindow::onRemoveFileClicked);
    connect(ui->clearListButton, &QPushButton::clicked, this, &MainWindow::onClearListClicked);
    connect(ui->browseOutputButton, &QPushButton::clicked, this, &MainWindow::onBrowseOutputClicked);
    connect(ui->browseExtractButton, &QPushButton::clicked, this, &MainWindow::onBrowseExtractClicked);
    connect(ui->archiveButton, &QPushButton::clicked, this, &MainWindow::onArchiveClicked);
    connect(ui->extractButton, &QPushButton::clicked, this, &MainWindow::onExtractClicked);
    connect(ui->extractSingleFileButton, &QPushButton::clicked, this, &MainWindow::onExtractSingleFileClicked);

    connect(ui->actionAddFiles, &QAction::triggered, this, &MainWindow::onAddFilesClicked);
    connect(ui->actionAddFolder, &QAction::triggered, this, &MainWindow::onAddFolderClicked);
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::onExitClicked);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::onAboutClicked);

    connect(ui->useEncryptionCheckBox, &QCheckBox::toggled, ui->passwordEdit, &QLineEdit::setEnabled);

    ui->statusLabel->setText("Готов к работе");
    qDebug() << "=== MainWindow Constructor END ===";
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onAddFilesClicked()
{
    QStringList files = QFileDialog::getOpenFileNames(this, "Выберите файлы для архивации");
    for (const QString &file : files) {
        ui->fileListWidget->addItem(file);
    }
    ui->statusLabel->setText("Добавлено файлов: " + QString::number(ui->fileListWidget->count()));
}

void MainWindow::onAddFolderClicked()
{
    QString folder = QFileDialog::getExistingDirectory(this, "Выберите папку для архивации");
    if (!folder.isEmpty()) {
        ui->fileListWidget->addItem(folder);
    }
    ui->statusLabel->setText("Добавлено: " + QString::number(ui->fileListWidget->count()));
}

void MainWindow::onRemoveFileClicked()
{
    QListWidgetItem *item = ui->fileListWidget->currentItem();
    if (item) {
        delete ui->fileListWidget->takeItem(ui->fileListWidget->row(item));
    }
    ui->statusLabel->setText("Всего: " + QString::number(ui->fileListWidget->count()));
}

void MainWindow::onClearListClicked()
{
    ui->fileListWidget->clear();
    ui->statusLabel->setText("Список очищен");
}

void MainWindow::onBrowseOutputClicked()
{
    QString folder = QFileDialog::getExistingDirectory(this, "Выберите папку для сохранения архива");
    if (!folder.isEmpty()) {
        ui->outputPathEdit->setText(folder);
        qDebug() << "Выбрана папка для сохранения:" << folder;
    }
}

void MainWindow::onBrowseExtractClicked()
{
    QString folder = QFileDialog::getExistingDirectory(this, "Выберите папку для распаковки");
    if (!folder.isEmpty()) {
        ui->extractPathEdit->setText(folder);
        qDebug() << "Выбрана папка для распаковки:" << folder;
    }
}

static bool containsCyrillic(const QByteArray &data)
{
    if (data.isEmpty()) return false;
    int checkSize = qMin(data.size(), 1000);
    int cyrillicCount = 0;
    for (int i = 0; i < checkSize - 1; ++i) {
        unsigned char c = static_cast<unsigned char>(data[i]);
        if ((c >= 0xD0 && c <= 0xDF)) cyrillicCount++;
    }
    return (cyrillicCount > 5);
}

static QString detectFileExtension(const QByteArray &data)
{
    if (data.size() < 4) return ".bin";

    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(data.constData());

    if (data.size() > 5 && data[0] == '{' && data[1] == '\\' && data[2] == 'r' && data[3] == 't' && data[4] == 'f')
        return ".rtf";
    if (data[0] == '%' && data[1] == 'P' && data[2] == 'D' && data[3] == 'F')
        return ".pdf";
    if (bytes[0] == 0x89 && bytes[1] == 0x50 && bytes[2] == 0x4E && bytes[3] == 0x47)
        return ".png";
    if (bytes[0] == 0xFF && bytes[1] == 0xD8 && bytes[2] == 0xFF)
        return ".jpg";
    if ((data[0] == 'G' && data[1] == 'I' && data[2] == 'F' && data[3] == '8') &&
        (data[4] == '7' || data[4] == '9') && data[5] == 'a')
        return ".gif";
    if (data[0] == 'B' && data[1] == 'M')
        return ".bmp";
    if (data[0] == 'P' && data[1] == 'K')
        return ".zip";
    if (data.size() > 5 && data[0] == '<' && data[1] == '?' && data[2] == 'x' && data[3] == 'm' && data[4] == 'l')
        return ".xml";
    if (data.size() > 6 && data[0] == '<' && (data[1] == 'h' || data[1] == '!' || data[1] == 'H'))
        return ".html";

    bool isText = true;
    int checkSize = qMin(data.size(), 500);
    for (int i = 0; i < checkSize; ++i) {
        unsigned char c = static_cast<unsigned char>(data[i]);
        if (c < 9 || (c > 13 && c < 32)) {
            isText = false;
            break;
        }
    }
    if (isText) return ".txt";
    return ".bin";
}

void MainWindow::onArchiveClicked()
{
    qDebug() << "=== onArchiveClicked START ===";

    if (ui->fileListWidget->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Добавьте хотя бы один файл!");
        return;
    }

    if (ui->outputPathEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите папку для сохранения архива!");
        return;
    }

    QStringList files;
    for (int i = 0; i < ui->fileListWidget->count(); ++i) {
        files.append(ui->fileListWidget->item(i)->text());
    }

    QString outputDir = ui->outputPathEdit->text();
    QString method = ui->compressionMethodCombo->currentText();

    QString dateTime = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    QString archiveName = "archive_" + method + "_" + dateTime + ".dat";
    QString archivePath = outputDir + "/" + archiveName;

    ui->progressBar->setValue(0);
    ui->statusLabel->setText("Архивация...");

    QByteArray archiveData;
    int totalFiles = files.size();

    for (int idx = 0; idx < totalFiles; ++idx) {
        QString filePath = files[idx];

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть: " + filePath);
            return;
        }

        QByteArray fileData = file.readAll();
        file.close();

        QByteArray compressedData;
        QString usedMethod;

        bool hasCyrillic = containsCyrillic(fileData);

        if (hasCyrillic) {
            compressedData = fileData;
            usedMethod = "Store";
        } else {
            QByteArray testCompressed;
            QString testMethod;

            if (method == "RLE (Run-Length Encoding)") {
                testCompressed = rle_compress(fileData);
                testMethod = "RLE";
            } else {
                testCompressed = huffman_compress(fileData);
                testMethod = "Huffman";
            }

            if (testCompressed.size() < fileData.size()) {
                compressedData = testCompressed;
                usedMethod = testMethod;
            } else {
                compressedData = fileData;
                usedMethod = "Store";
            }
        }

        // ===== ШИФРОВАНИЕ =====
        if (ui->useEncryptionCheckBox->isChecked() && !ui->passwordEdit->text().isEmpty()) {
            compressedData = xorEncryptDecrypt(compressedData, ui->passwordEdit->text());
            qDebug() << "Encrypted, size:" << compressedData.size();
        }

        QFileInfo info(filePath);

        archiveData.append(info.fileName().toUtf8());
        archiveData.append('\0');

        archiveData.append(usedMethod.toUtf8());
        archiveData.append('\0');

        quint32 originalSize = static_cast<quint32>(fileData.size());
        archiveData.append(reinterpret_cast<const char*>(&originalSize), sizeof(quint32));

        quint32 compressedSize = static_cast<quint32>(compressedData.size());
        archiveData.append(reinterpret_cast<const char*>(&compressedSize), sizeof(quint32));

        archiveData.append(compressedData);

        int progress = ((idx + 1) * 100) / totalFiles;
        ui->progressBar->setValue(progress);
    }

    QFile outputFile(archivePath);
    if (!outputFile.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось создать архив!");
        return;
    }
    outputFile.write(archiveData);
    outputFile.close();

    ui->progressBar->setValue(100);
    ui->statusLabel->setText("Архив создан: " + archiveName);

    QMessageBox::information(this, "Успех",
                             "Архив создан!\n"
                             "Файлов: " + QString::number(totalFiles) + "\n"
                                                                 "Размер архива: " + QString::number(archiveData.size()) + " байт\n"
                                                                         "Шифрование: " + QString(ui->useEncryptionCheckBox->isChecked() ? "Включено" : "Отключено") + "\n"
                                                                                                                "Путь: " + archivePath);

    qDebug() << "=== onArchiveClicked END ===";
}

void MainWindow::onExtractClicked()
{
    qDebug() << "=== onExtractClicked START ===";

    if (ui->extractPathEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите папку для распаковки!");
        return;
    }

    QString archivePath = QFileDialog::getOpenFileName(this,
                                                       "Выберите архив для распаковки",
                                                       QString(),
                                                       "Архивы (*.dat *.enc)");

    if (archivePath.isEmpty()) return;

    QFile archiveFile(archivePath);
    if (!archiveFile.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть архив!");
        return;
    }

    QByteArray archiveData = archiveFile.readAll();
    archiveFile.close();

    ui->progressBar->setValue(0);
    ui->statusLabel->setText("Распаковка...");

    int pos = 0;
    int fileCount = 0;
    QString outputDir = ui->extractPathEdit->text();

    while (pos < archiveData.size()) {
        int nameEnd = archiveData.indexOf('\0', pos);
        if (nameEnd == -1) break;
        QString fileName = QString::fromUtf8(archiveData.mid(pos, nameEnd - pos));
        pos = nameEnd + 1;

        int methodEnd = archiveData.indexOf('\0', pos);
        if (methodEnd == -1) break;
        QString method = QString::fromUtf8(archiveData.mid(pos, methodEnd - pos));
        pos = methodEnd + 1;

        if (pos + 4 > archiveData.size()) break;
        quint32 originalSize;
        memcpy(&originalSize, archiveData.data() + pos, sizeof(quint32));
        pos += 4;

        if (pos + 4 > archiveData.size()) break;
        quint32 compressedSize;
        memcpy(&compressedSize, archiveData.data() + pos, sizeof(quint32));
        pos += 4;

        if (pos + compressedSize > archiveData.size()) break;
        QByteArray compressedData = archiveData.mid(pos, compressedSize);
        pos += compressedSize;

        // ===== ДЕШИФРОВАНИЕ =====
        if (!ui->passwordEdit->text().isEmpty()) {
            compressedData = xorEncryptDecrypt(compressedData, ui->passwordEdit->text());
            qDebug() << "Decrypted, size:" << compressedData.size();
        }

        qDebug() << "Extracting:" << fileName
                 << "method:" << method
                 << "orig:" << originalSize
                 << "comp:" << compressedSize;

        QByteArray decompressedData;

        if (method == "RLE") {
            decompressedData = rle_decompress(compressedData);
        } else if (method == "Huffman") {
            decompressedData = huffman_decompress(compressedData);
        } else {
            decompressedData = compressedData;
        }

        if (decompressedData.size() != originalSize && originalSize > 0) {
            qDebug() << "Size mismatch, adjusting...";
            decompressedData.resize(originalSize);
        }

        QString outputPath = outputDir + "/" + fileName;
        if (QFileInfo(fileName).suffix().isEmpty()) {
            outputPath += detectFileExtension(decompressedData);
        }

        QFile outputFile(outputPath);
        if (outputFile.open(QIODevice::WriteOnly)) {
            outputFile.write(decompressedData);
            outputFile.close();
            qDebug() << "Saved:" << outputPath << "size:" << decompressedData.size();
        }

        fileCount++;
        int progress = (fileCount * 100) / 10;
        ui->progressBar->setValue(progress);
    }

    ui->progressBar->setValue(100);
    ui->statusLabel->setText("Распаковка завершена");

    QMessageBox::information(this, "Успех",
                             "Распаковка завершена!\n"
                             "Восстановлено файлов: " + QString::number(fileCount) + "\n"
                                                                "Папка: " + outputDir);

    qDebug() << "=== onExtractClicked END ===";
}

void MainWindow::onExtractSingleFileClicked()
{
    qDebug() << "=== onExtractSingleFileClicked START ===";

    QString compressedFilePath = QFileDialog::getOpenFileName(this,
                                                              "Выберите сжатый файл для распаковки",
                                                              QString(),
                                                              "Сжатые файлы (*.rle *.huff)");

    if (compressedFilePath.isEmpty()) return;

    QFileInfo fileInfo(compressedFilePath);
    QString ext = fileInfo.suffix().toLower();

    if (ext != "rle" && ext != "huff") {
        QMessageBox::warning(this, "Ошибка",
                             "Это не сжатый файл!\n"
                             "Используйте 'Распаковать архив' для .dat файлов.");
        return;
    }

    if (!fileInfo.exists() || fileInfo.size() == 0) {
        QMessageBox::warning(this, "Ошибка", "Файл пуст или не существует!");
        return;
    }

    QString outputDir = QFileDialog::getExistingDirectory(this,
                                                          "Выберите папку для сохранения распакованного файла");

    if (outputDir.isEmpty()) return;

    QFile compressedFile(compressedFilePath);
    if (!compressedFile.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл!");
        return;
    }

    QByteArray compressedData = compressedFile.readAll();
    compressedFile.close();

    // ===== ДЕШИФРОВАНИЕ (если есть пароль) =====
    if (!ui->passwordEdit->text().isEmpty()) {
        compressedData = xorEncryptDecrypt(compressedData, ui->passwordEdit->text());
    }

    QString method = (ext == "rle") ? "RLE" : "Huffman";

    QByteArray decompressedData;
    if (method == "RLE") {
        decompressedData = rle_decompress(compressedData);
    } else {
        decompressedData = huffman_decompress(compressedData);
    }

    if (decompressedData.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Распаковка не удалась!");
        return;
    }

    QString detectedExt = detectFileExtension(decompressedData);
    QString originalName = fileInfo.baseName();
    QString outputPath = outputDir + "/" + originalName + "_decompressed" + detectedExt;

    QFile outputFile(outputPath);
    if (outputFile.open(QIODevice::WriteOnly)) {
        outputFile.write(decompressedData);
        outputFile.close();
    }

    ui->statusLabel->setText("Файл распакован: " + QFileInfo(outputPath).fileName());

    QMessageBox::information(this, "Успех",
                             "Файл успешно распакован!\n"
                             "Метод: " + method + "\n"
                                            "Путь: " + outputPath);
}

void MainWindow::onExitClicked()
{
    close();
}

void MainWindow::onAboutClicked()
{
    QMessageBox::about(this, "О программе",
                       "📦 Архиватор с шифрованием\n"
                       "Версия 2.0\n\n"
                       "Реализовано:\n"
                       "✅ Сжатие RLE\n"
                       "✅ Сжатие Хаффмана\n"
                       "✅ Упаковка нескольких файлов\n"
                       "✅ Распаковка архива\n"
                       "✅ Распаковка отдельного файла\n"
                       "✅ Шифрование XOR\n"
                       "✅ Сохранение оригинального размера\n\n"
                       "Автор: Никифоров Илья");
}