#pragma once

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
    bool cancelled = false;
};

using ProgressCallback = std::function<void(qint64 bytesRead, qint64 totalBytes)>;

ScanResult scan(QIODevice& source,
                qint64 totalBytes,
                const std::atomic_bool& cancelled,
                const ProgressCallback& progress);
QString protocolName(quint16 messageId);

}

Q_DECLARE_METATYPE(hc::ScanResult)
