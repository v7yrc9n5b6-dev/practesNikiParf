#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "rlecompressor.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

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
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ============================================
// СЛОТЫ С РЕАЛЬНОЙ ЛОГИКОЙ RLE
// ============================================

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
    QString folder = QFileDialog::getExistingDirectory(this, "Выберите папку для сохранения");
    if (!folder.isEmpty()) {
        ui->outputPathEdit->setText(folder);
    }
}

void MainWindow::onBrowseExtractClicked()
{
    QString folder = QFileDialog::getExistingDirectory(this, "Выберите папку для распаковки");
    if (!folder.isEmpty()) {
        ui->extractPathEdit->setText(folder);
    }
}

// ============================================
// ГЛАВНАЯ КНОПКА: СОЗДАТЬ АРХИВ (С RLE СЖАТИЕМ)
// ============================================

void MainWindow::onArchiveClicked()
{
    // ===== ПРОВЕРКА ВВОДА =====
    if (ui->fileListWidget->count() == 0) {
        QMessageBox::warning(this, "Ошибка", "Добавьте хотя бы один файл!");
        return;
    }

    if (ui->outputPathEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите папку для сохранения архива!");
        return;
    }

    // ===== ПОДГОТОВКА К АРХИВАЦИИ =====
    QStringList files;
    for (int i = 0; i < ui->fileListWidget->count(); ++i) {
        files.append(ui->fileListWidget->item(i)->text());
    }

    QString outputDir = ui->outputPathEdit->text();
    QString archiveName = "archive_rle.enc";
    QString archivePath = outputDir + "/" + archiveName;

    ui->progressBar->setValue(0);
    ui->statusLabel->setText("Архивация (RLE)...");

    // ===== АРХИВАЦИЯ С RLE =====
    QByteArray archiveData;
    int totalFiles = files.size();
    int currentFile = 0;

    for (const QString &filePath : files) {
        // Читаем файл
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть: " + filePath);
            return;
        }

        QByteArray fileData = file.readAll();
        file.close();

        // СЖАТИЕ RLE
        QByteArray compressedData = RLECompressor::compress(fileData);

        // Сохраняем в архив
        QFileInfo fileInfo(filePath);
        archiveData.append(fileInfo.fileName().toUtf8());
        archiveData.append('\0');  // Разделитель имени
        archiveData.append(compressedData);
        archiveData.append('\0');  // Разделитель данных

        currentFile++;
        int progress = (currentFile * 100) / totalFiles;
        ui->progressBar->setValue(progress);

        // Показываем информацию о сжатии
        QString info = RLECompressor::getCompressionInfo(fileData, compressedData);
        qDebug() << fileInfo.fileName() << ":\n" << info;
    }

    // ===== СОХРАНЕНИЕ АРХИВА =====
    QFile outputFile(archivePath);
    if (!outputFile.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось создать архив!");
        return;
    }
    outputFile.write(archiveData);
    outputFile.close();

    // ===== РЕЗУЛЬТАТ =====
    ui->progressBar->setValue(100);
    ui->statusLabel->setText("Архив создан: " + archiveName);

    QMessageBox::information(this, "Успех",
                             "Архив создан!\n"
                             "Файлов: " + QString::number(totalFiles) + "\n"
                                                                 "Размер архива: " + QString::number(archiveData.size()) + " байт\n"
                                                                         "Путь: " + archivePath);
}

// ============================================
// КНОПКА: РАСПАКОВАТЬ АРХИВ (С RLE РАСПАКОВКОЙ)
// ============================================

void MainWindow::onExtractClicked()
{
    if (ui->extractPathEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите папку для распаковки!");
        return;
    }

    // ===== ВЫБОР АРХИВА =====
    QString archivePath = QFileDialog::getOpenFileName(this,
                                                       "Выберите архив для распаковки",
                                                       QString(),
                                                       "Архивы (*.enc)");

    if (archivePath.isEmpty()) {
        return;
    }

    // ===== ЧТЕНИЕ АРХИВА =====
    QFile archiveFile(archivePath);
    if (!archiveFile.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть архив!");
        return;
    }

    QByteArray archiveData = archiveFile.readAll();
    archiveFile.close();

    ui->progressBar->setValue(0);
    ui->statusLabel->setText("Распаковка (RLE)...");

    // ===== РАСПАКОВКА =====
    QByteArray data = archiveData;
    int fileCount = 0;
    int pos = 0;
    QString outputDir = ui->extractPathEdit->text();

    while (pos < data.size()) {
        // Ищем имя файла
        int nameEnd = data.indexOf('\0', pos);
        if (nameEnd == -1) break;

        QString fileName = QString::fromUtf8(data.mid(pos, nameEnd - pos));
        pos = nameEnd + 1;

        // Ищем конец данных
        int dataEnd = data.indexOf('\0', pos);
        if (dataEnd == -1) break;

        QByteArray compressedData = data.mid(pos, dataEnd - pos);
        pos = dataEnd + 1;

        // РАСПАКОВКА RLE
        QByteArray decompressedData = RLECompressor::decompress(compressedData);

        // Сохраняем файл
        QString outputPath = outputDir + "/" + fileName;
        QFile outputFile(outputPath);
        if (outputFile.open(QIODevice::WriteOnly)) {
            outputFile.write(decompressedData);
            outputFile.close();
        }

        fileCount++;
        int progress = (fileCount * 100) / 10;  // Примерный прогресс
        ui->progressBar->setValue(progress);
    }

    // ===== РЕЗУЛЬТАТ =====
    ui->progressBar->setValue(100);
    ui->statusLabel->setText("Распаковка завершена");

    QMessageBox::information(this, "Успех",
                             "Распаковка завершена!\n"
                             "Восстановлено файлов: " + QString::number(fileCount) + "\n"
                                                                "Папка: " + outputDir);
}

void MainWindow::onExitClicked()
{
    close();
}

void MainWindow::onAboutClicked()
{
    QMessageBox::about(this, "О программе",
                       "📦 Архиватор с шифрованием\n"
                       "Версия 1.0\n\n"
                       "Реализовано:\n"
                       "✅ Сжатие RLE\n"
                       "✅ Упаковка нескольких файлов\n"
                       "✅ Распаковка архивов\n\n"
                       "В разработке:\n"
                       "⏳ Сжатие Хаффмана\n"
                       "⏳ Шифрование");
}