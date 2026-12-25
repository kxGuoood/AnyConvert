#include "ScanWorker.h"

#include <QFile>

#include <exception>
#include <utility>

ScanWorker::ScanWorker(QString filePath, QObject* parent)
    : QThread(parent)
    , m_filePath(std::move(filePath))
{
}

void ScanWorker::cancel()
{
    m_cancelled.store(true);
}

void ScanWorker::run()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        emit scanFailed(file.errorString());
        return;
    }

    try {
        const hc::ScanResult result = hc::scan(
            file,
            file.size(),
            m_cancelled,
            [this](qint64 bytesRead, qint64 totalBytes) {
                emit progressUpdated(bytesRead, totalBytes);
            });

        if (file.error() != QFileDevice::NoError) {
            emit scanFailed(file.errorString());
            return;
        }

        emit scanCompleted(result);
    } catch (const std::exception& exception) {
        emit scanFailed(QString::fromUtf8(exception.what()));
    }
}
