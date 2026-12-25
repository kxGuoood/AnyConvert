#pragma once

#include "HcFrameScanner.h"

#include <QThread>

#include <atomic>

class ScanWorker final : public QThread
{
    Q_OBJECT

public:
    explicit ScanWorker(QString filePath, QObject* parent = nullptr);
    void cancel();

signals:
    void progressUpdated(qint64 bytesRead, qint64 totalBytes);
    void scanCompleted(hc::ScanResult result);
    void scanFailed(QString message);

protected:
    void run() override;

private:
    QString m_filePath;
    std::atomic_bool m_cancelled{false};
};
