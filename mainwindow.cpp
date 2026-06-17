#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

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

// ===== ВСЕ СЛОТЫ - ЗАГЛУШКИ =====

void MainWindow::onAddFilesClicked()
{
    QMessageBox::information(this, "Заглушка", "Добавить файлы (заглушка)");
}

void MainWindow::onAddFolderClicked()
{
    QMessageBox::information(this, "Заглушка", "Добавить папку (заглушка)");
}

void MainWindow::onRemoveFileClicked()
{
    QMessageBox::information(this, "Заглушка", "Удалить файл (заглушка)");
}

void MainWindow::onClearListClicked()
{
    QMessageBox::information(this, "Заглушка", "Очистить список (заглушка)");
}

void MainWindow::onBrowseOutputClicked()
{
    QMessageBox::information(this, "Заглушка", "Выбор папки для сохранения (заглушка)");
}

void MainWindow::onBrowseExtractClicked()
{
    QMessageBox::information(this, "Заглушка", "Выбор папки для распаковки (заглушка)");
}

void MainWindow::onArchiveClicked()
{
    QMessageBox::information(this, "Заглушка", "Создание архива (заглушка)");
}

void MainWindow::onExtractClicked()
{
    QMessageBox::information(this, "Заглушка", "Распаковка архива (заглушка)");
}

void MainWindow::onExitClicked()
{
    close();
}

void MainWindow::onAboutClicked()
{
    QMessageBox::about(this, "О программе",
                       "📦 Архиватор с шифрованием\n"
                       "Версия 1.0 (только интерфейс)\n\n"
                       "Функции (будут реализованы позже):\n"
                       "• Сжатие RLE и Хаффман\n"
                       "• Шифрование по паролю\n"
                       "• Упаковка нескольких файлов\n"
                       "• Распаковка архивов");
}