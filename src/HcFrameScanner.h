#pragma once

#include <QByteArray>
#include <QMap>
#include <QMetaType>
#include <QString>

#include <atomic>
#include <functional>

class QIODevice;

namespace hc {

struct ScanResult {
    QMap<quint16, quint64> detectedIds;
    quint64 completeFrames = 0;
    quint64 truncatedFrames = 0;
    quint64 convertedFrames = 0;
    quint64 checksumFailures = 0;
    bool cancelled = false;
    QString outputPath;
};

using ProgressCallback = std::function<void(qint64 bytesRead, qint64 totalBytes)>;

enum class FrameDisposition {
    Ignored,
    Converted,
    ChecksumMismatch
};

using FrameCallback = std::function<FrameDisposition(quint16 messageId,
                                                     const QByteArray& frame)>;

ScanResult scan(QIODevice& source,
                qint64 totalBytes,
                const std::atomic_bool& cancelled,
                const ProgressCallback& progress,
                const FrameCallback& frameCallback = {});
QString protocolName(quint16 messageId);

}

Q_DECLARE_METATYPE(hc::ScanResult)
