#include "MainWindow.h"

#include "ScanWorker.h"

#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QMimeData>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QUrl>
#include <QWidget>

#include <algorithm>

namespace {

QString formatSize(qint64 bytes)
{
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }
    if (bytes < 1024 * 1024) {
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    }
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

}

FileDropLineEdit::FileDropLineEdit(QWidget* parent)
    : QLineEdit(parent)
{
    setAcceptDrops(true);
}

void FileDropLineEdit::dragEnterEvent(QDragEnterEvent* event)
{
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls() && mimeData->urls().size() == 1
        && mimeData->urls().constFirst().isLocalFile()) {
        event->acceptProposedAction();
        return;
    }

    event->ignore();
}

void FileDropLineEdit::dropEvent(QDropEvent* event)
{
    const QMimeData* mimeData = event->mimeData();
    if (!mimeData->hasUrls() || mimeData->urls().size() != 1
        || !mimeData->urls().constFirst().isLocalFile()) {
        event->ignore();
        return;
    }

    const QString path = mimeData->urls().constFirst().toLocalFile();
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        event->ignore();
        return;
    }

    emit fileDropped(info.absoluteFilePath());
    event->acceptProposedAction();
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("AnyConvert"));
    setMinimumSize(850, 610);
    resize(980, 700);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(32, 26, 32, 24);
    root->setSpacing(18);

    auto* heading = new QLabel(QStringLiteral("HC Decode"), central);
    heading->setObjectName(QStringLiteral("heading"));
    root->addWidget(heading);

    auto* fileCard = new QWidget(central);
    fileCard->setObjectName(QStringLiteral("card"));
    auto* fileLayout = new QVBoxLayout(fileCard);
    fileLayout->setContentsMargins(18, 16, 18, 16);
    fileLayout->setSpacing(10);

    auto* fileTitle = new QLabel(QStringLiteral("输入文件"), fileCard);
    fileTitle->setObjectName(QStringLiteral("sectionTitle"));
    fileLayout->addWidget(fileTitle);

    auto* fileRow = new QHBoxLayout();
    fileRow->setSpacing(10);
    m_filePath = new FileDropLineEdit(fileCard);
    m_filePath->setPlaceholderText(QStringLiteral("将文件拖到此处，或点击浏览文件"));
    m_filePath->setClearButtonEnabled(true);
    m_filePath->setToolTip(QStringLiteral("拖入一个本地文件后将自动开始识别"));
    m_browseButton = new QPushButton(QStringLiteral("浏览文件"), fileCard);
    m_browseButton->setObjectName(QStringLiteral("secondaryButton"));
    fileRow->addWidget(m_filePath, 1);
    fileRow->addWidget(m_browseButton);
    fileLayout->addLayout(fileRow);

    m_fileInfoLabel = new QLabel(QStringLiteral("尚未选择文件"), fileCard);
    m_fileInfoLabel->setObjectName(QStringLiteral("mutedLabel"));
    fileLayout->addWidget(m_fileInfoLabel);
    root->addWidget(fileCard);

    auto* progressCard = new QWidget(central);
    progressCard->setObjectName(QStringLiteral("card"));
    auto* progressLayout = new QVBoxLayout(progressCard);
    progressLayout->setContentsMargins(18, 14, 18, 14);
    progressLayout->setSpacing(9);
    auto* progressHeader = new QHBoxLayout();
    auto* progressTitle = new QLabel(QStringLiteral("扫描进度"), progressCard);
    progressTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_statusLabel = new QLabel(QStringLiteral("等待导入文件"), progressCard);
    m_statusLabel->setObjectName(QStringLiteral("mutedLabel"));
    progressHeader->addWidget(progressTitle);
    progressHeader->addStretch();
    progressHeader->addWidget(m_statusLabel);
    progressLayout->addLayout(progressHeader);
    m_progressBar = new QProgressBar(progressCard);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    progressLayout->addWidget(m_progressBar);
    root->addWidget(progressCard);

    auto* resultsTitle = new QLabel(QStringLiteral("识别到的 HC Message ID"), central);
    resultsTitle->setObjectName(QStringLiteral("sectionTitle"));
    root->addWidget(resultsTitle);

    m_resultsTable = new QTableWidget(0, 3, central);
    m_resultsTable->setHorizontalHeaderLabels(
        {QStringLiteral("Message ID"), QStringLiteral("协议名称"), QStringLiteral("报文数量")});
    m_resultsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_resultsTable->verticalHeader()->setVisible(false);
    m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resultsTable->setShowGrid(false);
    m_resultsTable->setAlternatingRowColors(true);
    m_resultsTable->setMinimumHeight(230);
    root->addWidget(m_resultsTable, 1);

    auto* footer = new QLabel(
        QStringLiteral("HC Header：22 字节  ·  小端序  ·  支持 8 种消息 ID  ·  CRC32 暂未校验"),
        central);
    footer->setObjectName(QStringLiteral("footer"));
    root->addWidget(footer);

    setCentralWidget(central);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f4f6f8; color: #253142; font-family: 'Segoe UI'; font-size: 10pt; }"
        "QLabel#heading { font-size: 24pt; font-weight: 700; color: #182230; }"
        "QLabel#mutedLabel, QLabel#footer { color: #687587; }"
        "QLabel#sectionTitle { font-size: 11pt; font-weight: 600; color: #2b3747; }"
        "QLabel#footer { font-size: 9pt; padding-top: 3px; }"
        "QWidget#card { background: #ffffff; border: 1px solid #e1e6ec; border-radius: 10px; }"
        "QLineEdit { background: #ffffff; border: 1px solid #cbd4df; border-radius: 6px; padding: 10px; color: #253142; }"
        "QLineEdit:focus { border: 1px solid #25a98f; }"
        "QPushButton { border: 0; border-radius: 6px; padding: 10px 18px; font-weight: 600; }"
        "QPushButton#secondaryButton { background: #e8edf2; color: #344256; }"
        "QPushButton#secondaryButton:hover { background: #dce4eb; }"
        "QPushButton:disabled { background: #edf0f3; color: #9aa4b1; }"
        "QProgressBar { background: #edf1f5; border: 1px solid #d6dee7; border-radius: 5px; text-align: center; min-height: 18px; color: #344256; }"
        "QProgressBar::chunk { background: #25a98f; border-radius: 4px; }"
        "QTableWidget { background: #ffffff; alternate-background-color: #f7f9fb; border: 1px solid #e1e6ec; border-radius: 8px; padding: 4px; selection-background-color: #d8f1eb; }"
        "QHeaderView::section { background: #eef2f6; color: #526174; border: 0; padding: 10px; font-weight: 600; }"
    ));

    connect(m_browseButton, &QPushButton::clicked, this, &MainWindow::browseForFile);
    connect(m_filePath, &FileDropLineEdit::fileDropped, this, [this](const QString& path) {
        importFile(path);
    });
    connect(m_filePath, &QLineEdit::textChanged, this, [this](const QString& path) {
        const QFileInfo info(path);
        m_fileInfoLabel->setText(info.exists() && info.isFile()
                                     ? QStringLiteral("%1  ·  %2")
                                           .arg(info.fileName(), formatSize(info.size()))
                                     : QStringLiteral("尚未选择有效文件"));
    });
}

MainWindow::~MainWindow()
{
    if (m_worker && m_worker->isRunning()) {
        m_worker->cancel();
        m_worker->wait();
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_worker && m_worker->isRunning()) {
        m_worker->cancel();
        m_worker->wait();
    }
    event->accept();
}

void MainWindow::browseForFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择 HC Binary 文件"),
        QString(),
        QStringLiteral("所有文件 (*.*)"));
    if (!path.isEmpty()) {
        importFile(path);
    }
}

void MainWindow::importFile(const QString& path)
{
    m_filePath->setText(path);
    QTimer::singleShot(0, this, [this]() {
        scanSelectedFile();
    });
}

void MainWindow::scanSelectedFile()
{
    const QString path = m_filePath->text().trimmed();
    const QFileInfo info(path);
    if (path.isEmpty() || !info.exists() || !info.isFile()) {
        QMessageBox::warning(this, QStringLiteral("无法导入文件"),
                             QStringLiteral("请选择一个存在的文件。"));
        return;
    }

    if (m_worker) {
        m_worker->wait();
        delete m_worker;
    }

    m_resultsTable->setRowCount(0);
    m_progressBar->setValue(0);
    m_statusLabel->setText(QStringLiteral("正在读取并识别文件…"));
    setBusy(true);

    m_worker = new ScanWorker(path, this);
    connect(m_worker, &ScanWorker::progressUpdated, this,
            [this](qint64 bytesRead, qint64 totalBytes) {
                const int percent = totalBytes > 0
                                        ? static_cast<int>(std::min<qint64>(
                                              100, bytesRead * 100 / totalBytes))
                                        : 100;
                m_progressBar->setValue(percent);
                m_statusLabel->setText(
                    QStringLiteral("%1 / %2")
                        .arg(formatSize(bytesRead), formatSize(totalBytes)));
            });
    connect(m_worker, &ScanWorker::scanCompleted, this, &MainWindow::showResults);
    connect(m_worker, &ScanWorker::scanFailed, this, [this](const QString& message) {
        m_statusLabel->setText(QStringLiteral("导入失败"));
        QMessageBox::critical(this, QStringLiteral("文件读取失败"), message);
    });
    connect(m_worker, &QThread::finished, this, [this]() {
        setBusy(false);
    });
    m_worker->start();
}

void MainWindow::showResults(const hc::ScanResult& result)
{
    m_resultsTable->setRowCount(result.detectedIds.size());
    int row = 0;
    for (auto it = result.detectedIds.cbegin(); it != result.detectedIds.cend(); ++it, ++row) {
        auto* idItem = new QTableWidgetItem(
            QStringLiteral("0x%1").arg(it.key(), 4, 16, QLatin1Char('0')).toUpper());
        auto* nameItem = new QTableWidgetItem(hc::protocolName(it.key()));
        auto* countItem = new QTableWidgetItem(QString::number(it.value()));
        countItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_resultsTable->setItem(row, 0, idItem);
        m_resultsTable->setItem(row, 1, nameItem);
        m_resultsTable->setItem(row, 2, countItem);
    }

    if (result.cancelled) {
        m_statusLabel->setText(
            QStringLiteral("已取消 · 已扫描 %1 条长度完整报文，%2 条残缺候选")
                .arg(result.completeFrames)
                .arg(result.truncatedFrames));
        return;
    }

    m_progressBar->setValue(100);
    m_statusLabel->setText(
        QStringLiteral("完成 · %1 条长度完整报文，%2 条残缺候选")
            .arg(result.completeFrames)
            .arg(result.truncatedFrames));
}

void MainWindow::setBusy(bool busy)
{
    m_filePath->setEnabled(!busy);
    m_browseButton->setEnabled(!busy);
}
