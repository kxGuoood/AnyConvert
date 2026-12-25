#include "HcFrameScanner.h"

#include <QByteArray>
#include <QIODevice>

#include <algorithm>
#include <stdexcept>

namespace hc {
namespace {

constexpr qint64 ChunkSize = 64 * 1024;
constexpr int HeaderSize = 22;
constexpr int ChecksumSize = 4;

const QByteArray& syncWord()
{
    static const QByteArray value = QByteArray::fromHex("aacc4843");
    return value;
}

bool isKnownMessageId(quint16 messageId)
{
    switch (messageId) {
    case 0x0101:
    case 0x0107:
    case 0x0108:
    case 0x0103:
    case 0x0201:
    case 0x1201:
    case 0x0106:
    case 0x0104:
        return true;
    default:
        return false;
    }
}

quint16 readLittleEndianU16(const char* data)
{
    const auto low = static_cast<quint8>(data[0]);
    const auto high = static_cast<quint8>(data[1]);
    return static_cast<quint16>(low | (high << 8));
}

}

QString protocolName(quint16 messageId)
{
    switch (messageId) {
    case 0x0101:
        return QStringLiteral("HCRAWGNSSPVATB");
    case 0x0107:
        return QStringLiteral("HCRAWIMUB");
    case 0x0108:
        return QStringLiteral("HCRAWIMUVB");
    case 0x0103:
        return QStringLiteral("HCRAWODOB");
    case 0x0201:
        return QStringLiteral("HCINSPVATB");
    case 0x1201:
        return QStringLiteral("HCINSPVATZCB");
    case 0x0106:
        return QStringLiteral("HCRAWRTCMB");
    case 0x0104:
        return QStringLiteral("HCRAWRTCMPB");
    default:
        return QStringLiteral("Unknown");
    }
}

ScanResult scan(QIODevice& source,
                qint64 totalBytes,
                const std::atomic_bool& cancelled,
                const ProgressCallback& progress,
                const FrameCallback& frameCallback)
{
    if (!source.isOpen() || !source.isReadable()) {
        throw std::runtime_error("Input device is not open for reading.");
    }

    ScanResult result;
    QByteArray buffer;
    buffer.reserve(static_cast<int>(ChunkSize) + 65561);
    qint64 bytesRead = 0;

    const auto consumeBuffer = [&result, &buffer, &cancelled, &frameCallback](bool atEnd) {
        while (!cancelled.load()) {
            const int syncPosition = buffer.indexOf(syncWord());
            if (syncPosition < 0) {
                if (atEnd) {
                    buffer.clear();
                } else if (buffer.size() > syncWord().size() - 1) {
                    buffer.remove(0, buffer.size() - (syncWord().size() - 1));
                }
                return;
            }

            if (syncPosition > 0) {
                buffer.remove(0, syncPosition);
            }

            if (buffer.size() < HeaderSize) {
                if (atEnd) {
                    buffer.clear();
                }
                return;
            }

            const quint16 messageLength = readLittleEndianU16(buffer.constData() + 4);
            const quint16 messageId = readLittleEndianU16(buffer.constData() + 6);
            if (!isKnownMessageId(messageId)) {
                buffer.remove(0, 1);
                continue;
            }

            const qint64 frameSize = HeaderSize + messageLength + ChecksumSize;
            if (buffer.size() < frameSize) {
                if (!atEnd) {
                    return;
                }

                ++result.detectedIds[messageId];
                ++result.truncatedFrames;
                buffer.remove(0, 1);
                continue;
            }

            ++result.detectedIds[messageId];
            ++result.completeFrames;
            if (frameCallback) {
                const FrameDisposition disposition =
                    frameCallback(messageId, buffer.left(static_cast<int>(frameSize)));
                if (disposition == FrameDisposition::Converted) {
                    ++result.convertedFrames;
                } else if (disposition == FrameDisposition::ChecksumMismatch) {
                    ++result.checksumFailures;
                }
            }
            buffer.remove(0, static_cast<int>(frameSize));
        }
    };

    while (!cancelled.load()) {
        const QByteArray chunk = source.read(ChunkSize);
        if (chunk.isEmpty()) {
            if (!source.atEnd()) {
                throw std::runtime_error(source.errorString().toStdString());
            }
            break;
        }

        bytesRead += chunk.size();
        buffer.append(chunk);
        consumeBuffer(false);

        if (progress) {
            progress(bytesRead, totalBytes);
        }
    }

    result.cancelled = cancelled.load();
    if (!result.cancelled) {
        consumeBuffer(true);
    }

    if (progress && !result.cancelled) {
        progress(bytesRead, totalBytes);
    }
    return result;
}

}
