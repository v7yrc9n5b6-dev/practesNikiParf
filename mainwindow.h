#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddFilesClicked();
    void onAddFolderClicked();
    void onRemoveFileClicked();
    void onClearListClicked();
    void onBrowseOutputClicked();
    void onBrowseExtractClicked();
    void onArchiveClicked();
    void onExtractClicked();
    void onExtractSingleFileClicked();   // ← НОВЫЙ СЛОТ
    void onExitClicked();
    void onAboutClicked();

private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H