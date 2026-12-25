#pragma once

#include "HcFrameScanner.h"

#include <QSet>
#include <QThread>

#include <atomic>

class ScanWorker final : public QThread
{
    Q_OBJECT

public:
    explicit ScanWorker(QString filePath,
                        bool convert,
                        QSet<quint16> selectedIds = {},
                        QObject* parent = nullptr);
    void cancel();

signals:
    void progressUpdated(qint64 bytesRead, qint64 totalBytes);
    void scanCompleted(hc::ScanResult result);
    void scanFailed(QString message);

protected:
    void run() override;

private:
    QString m_filePath;
    bool m_convert = false;
    QSet<quint16> m_selectedIds;
    std::atomic_bool m_cancelled{false};
};
