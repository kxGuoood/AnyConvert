#include "ScanWorker.h"

#include "HcProtocolParseAsc.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <exception>
#include <stdexcept>
#include <utility>

ScanWorker::ScanWorker(QString filePath,
                       bool convert,
                       QSet<quint16> selectedIds,
                       QObject* parent)
    : QThread(parent)
    , m_filePath(std::move(filePath))
    , m_convert(convert)
    , m_selectedIds(std::move(selectedIds))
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
        const QFileInfo inputInfo(m_filePath);
        const QString outputPath = inputInfo.dir().filePath(
            inputInfo.completeBaseName() + QStringLiteral(".asc"));
        if (m_convert && QFileInfo(outputPath).absoluteFilePath() == inputInfo.absoluteFilePath()) {
            emit scanFailed(QStringLiteral("输出文件与输入文件相同，请选择非 ASC 格式的输入文件。"));
            return;
        }

        QSaveFile output(outputPath);
        if (m_convert && !output.open(QIODevice::WriteOnly)) {
            emit scanFailed(output.errorString());
            return;
        }

        const hc::ScanResult result = hc::scan(
            file,
            file.size(),
            m_cancelled,
            [this](qint64 bytesRead, qint64 totalBytes) {
                emit progressUpdated(bytesRead, totalBytes);
            },
            [this, &output](quint16 messageId, const QByteArray& frame) {
                if (!m_convert || !m_selectedIds.contains(messageId)
                    || !hc::supportsAsciiConversion(messageId)) {
                    return hc::FrameDisposition::Ignored;
                }

                const hc::HcAsciiConversion conversion = hc::convertFrame(messageId, frame);
                if (!conversion.checksumValid) {
                    return hc::FrameDisposition::ChecksumMismatch;
                }

                const QByteArray line = conversion.asciiLine.toUtf8() + "\r\n";
                if (output.write(line) != line.size()) {
                    throw std::runtime_error(output.errorString().toStdString());
                }
                return hc::FrameDisposition::Converted;
            });

        if (file.error() != QFileDevice::NoError) {
            emit scanFailed(file.errorString());
            return;
        }

        if (result.cancelled) {
            if (m_convert) {
                output.cancelWriting();
            }
            emit scanCompleted(result);
            return;
        }

        if (m_convert && !output.commit()) {
            emit scanFailed(output.errorString());
            return;
        }

        hc::ScanResult completedResult = result;
        if (m_convert) {
            completedResult.outputPath = outputPath;
        }
        emit scanCompleted(completedResult);
    } catch (const std::exception& exception) {
        emit scanFailed(QString::fromUtf8(exception.what()));
    }
}
