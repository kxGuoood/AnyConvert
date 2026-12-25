#pragma once

#include "HcFrameScanner.h"

#include <QMainWindow>
#include <QLineEdit>
#include <QSet>

class QCloseEvent;
class QDragEnterEvent;
class QDropEvent;
class QLabel;
class QProgressBar;
class QPushButton;
class QTableWidget;
class ScanWorker;

class FileDropLineEdit final : public QLineEdit
{
    Q_OBJECT

public:
    explicit FileDropLineEdit(QWidget* parent = nullptr);

signals:
    void fileDropped(const QString& path);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
};

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void browseForFile();
    void importFile(const QString& path);
    void scanSelectedFile();
    void startConversion();
    void showResults(const hc::ScanResult& result);
    void showConversionResults(const hc::ScanResult& result);
    void setBusy(bool busy);

    FileDropLineEdit* m_filePath = nullptr;
    QPushButton* m_browseButton = nullptr;
    QPushButton* m_convertButton = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_fileInfoLabel = nullptr;
    QTableWidget* m_resultsTable = nullptr;
    ScanWorker* m_worker = nullptr;
    bool m_hasScanResult = false;
    bool m_conversionRunning = false;
};
