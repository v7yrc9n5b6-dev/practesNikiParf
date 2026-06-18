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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    qDebug() << "=== MainWindow Constructor START ===";

    ui->setupUi(this);
    qDebug() << "setupUi completed";

    // ===== ПОДКЛЮЧЕНИЕ СИГНАЛОВ =====
    connect(ui->addFilesButton, &QPushButton::clicked, this, &MainWindow::onAddFilesClicked);
    connect(ui->addFolderButton, &QPushButton::clicked, this, &MainWindow::onAddFolderClicked);
    connect(ui->removeFileButton, &QPushButton::clicked, this, &MainWindow::onRemoveFileClicked);
    connect(ui->clearListButton, &QPushButton::clicked, this, &MainWindow::onClearListClicked);
    connect(ui->browseOutputButton, &QPushButton::clicked, this, &MainWindow::onBrowseOutputClicked);
    connect(ui->browseExtractButton, &QPushButton::clicked, this, &MainWindow::onBrowseExtractClicked);
    connect(ui->archiveButton, &QPushButton::clicked, this, &MainWindow::onArchiveClicked);
    connect(ui->extractButton, &QPushButton::clicked, this, &MainWindow::onExtractClicked);

    // Меню
    connect(ui->actionAddFiles, &QAction::triggered, this, &MainWindow::onAddFilesClicked);
    connect(ui->actionAddFolder, &QAction::triggered, this, &MainWindow::onAddFolderClicked);
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::onExitClicked);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::onAboutClicked);

    // Включение/отключение поля пароля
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

// ============================================
// ГЛАВНАЯ ФУНКЦИЯ АРХИВАЦИИ
// ============================================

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

    // ===== ПОЛУЧАЕМ ПАРАМЕТРЫ =====
    QString outputDir = ui->outputPathEdit->text();
    QString method = ui->compressionMethodCombo->currentText();
    bool useEncryption = ui->useEncryptionCheckBox->isChecked();
    QString password = ui->passwordEdit->text();

    // ===== ФОРМИРУЕМ УНИКАЛЬНОЕ ИМЯ АРХИВА =====
    QString dateTime = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    QString archiveName = "archive_" + method + "_" + dateTime + ".dat";
    QString archivePath = outputDir + "/" + archiveName;

    qDebug() << "Method:" << method;
    qDebug() << "Encryption:" << useEncryption;
    qDebug() << "Archive path:" << archivePath;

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
        qDebug() << "File size:" << fileData.size();

        // ===== ВЫБОР МЕТОДА СЖАТИЯ =====
        QByteArray compressedData;
        QString usedMethod;

        if (method == "RLE (Run-Length Encoding)") {
            compressedData = RLECompressor::compress(fileData);
            usedMethod = "RLE";
        } else if (method == "Хаффман") {
            compressedData = HuffmanCompressor::compress(fileData);
            usedMethod = "Huffman";
        } else {
            // Автоматический выбор
            if (fileData.size() < 1024) {
                compressedData = RLECompressor::compress(fileData);
                usedMethod = "RLE";
            } else {
                compressedData = HuffmanCompressor::compress(fileData);
                usedMethod = "Huffman";
            }
        }

        qDebug() << "Compressed size:" << compressedData.size();

        // ШИФРОВАНИЕ
        if (useEncryption && !password.isEmpty()) {
            QByteArray encrypted = compressedData;
            for (int i = 0; i < encrypted.size(); ++i) {
                encrypted[i] = encrypted[i] ^ password[i % password.size()].toLatin1();
            }
            compressedData = encrypted;
        }

        // СОХРАНЕНИЕ В АРХИВ
        QFileInfo info(filePath);
        archiveData.append(info.fileName().toUtf8());
        archiveData.append('\0');
        archiveData.append(usedMethod.toUtf8());
        archiveData.append('\0');
        archiveData.append(compressedData);
        archiveData.append('\0');

        int progress = ((idx + 1) * 100) / totalFiles;
        ui->progressBar->setValue(progress);
    }

    // СОХРАНЕНИЕ АРХИВА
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
                                                                         "Метод: " + method + "\n"
                                            "Имя: " + archiveName + "\n"
                                                 "Путь: " + archivePath);

    qDebug() << "=== onArchiveClicked END ===";
}

// ============================================
// РАСПАКОВКА
// ============================================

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

    if (archivePath.isEmpty()) {
        return;
    }

    QFile archiveFile(archivePath);
    if (!archiveFile.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть архив!");
        return;
    }

    QByteArray archiveData = archiveFile.readAll();
    archiveFile.close();

    ui->progressBar->setValue(0);
    ui->statusLabel->setText("Распаковка...");

    QByteArray data = archiveData;
    int fileCount = 0;
    int pos = 0;
    QString outputDir = ui->extractPathEdit->text();

    while (pos < data.size()) {
        int nameEnd = data.indexOf('\0', pos);
        if (nameEnd == -1) break;

        QString fileName = QString::fromUtf8(data.mid(pos, nameEnd - pos));
        pos = nameEnd + 1;

        int methodEnd = data.indexOf('\0', pos);
        if (methodEnd == -1) break;

        QString method = QString::fromUtf8(data.mid(pos, methodEnd - pos));
        pos = methodEnd + 1;

        int dataEnd = data.indexOf('\0', pos);
        if (dataEnd == -1) break;

        QByteArray compressedData = data.mid(pos, dataEnd - pos);
        pos = dataEnd + 1;

        qDebug() << "Extracting:" << fileName << "method:" << method;

        QByteArray decompressedData;

        if (method == "RLE") {
            decompressedData = RLECompressor::decompress(compressedData);
        } else if (method == "Huffman") {
            decompressedData = HuffmanCompressor::decompress(compressedData);
        } else {
            decompressedData = compressedData;
        }

        QString outputPath = outputDir + "/" + fileName;
        QFile outputFile(outputPath);
        if (outputFile.open(QIODevice::WriteOnly)) {
            outputFile.write(decompressedData);
            outputFile.close();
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
                       "✅ Распаковка архивов\n\n"
                       "Автор: Никифоров Илья");
}