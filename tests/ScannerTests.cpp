#include "HcFrameScanner.h"

#include <QBuffer>

#include <atomic>
#include <stdexcept>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void appendU16(QByteArray& bytes, quint16 value)
{
    bytes.append(static_cast<char>(value & 0xff));
    bytes.append(static_cast<char>((value >> 8) & 0xff));
}

QByteArray makeFrame(quint16 messageId, QByteArray payload)
{
    QByteArray frame = QByteArray::fromHex("aacc4843");
    appendU16(frame, static_cast<quint16>(payload.size()));
    appendU16(frame, messageId);
    frame.append(QByteArray(14, '\0'));
    frame.append(payload);
    frame.append(QByteArray(4, '\0'));
    return frame;
}

hc::ScanResult scanBytes(const QByteArray& bytes, const std::atomic_bool& cancelled)
{
    QBuffer buffer;
    buffer.setData(bytes);
    require(buffer.open(QIODevice::ReadOnly), "Could not open in-memory input.");
    return hc::scan(buffer, bytes.size(), cancelled, {});
}

void detectsMultipleMessagesAndSkipsNoise()
{
    QByteArray input = QByteArray::fromHex("102030");
    input += makeFrame(0x0101, QByteArray::fromHex("112233"));
    input += QByteArray::fromHex("aacc484300000000000000000000000000000000000000000000");
    input += makeFrame(0x0107, QByteArray::fromHex("aabb"));
    input += makeFrame(0x0101, QByteArray::fromHex("55"));

    const std::atomic_bool cancelled{false};
    const hc::ScanResult result = scanBytes(input, cancelled);
    require(result.completeFrames == 3, "Expected three complete HC frames.");
    require(result.detectedIds.value(0x0101) == 2, "Expected two 0x0101 frames.");
    require(result.detectedIds.value(0x0107) == 1, "Expected one 0x0107 frame.");
    require(result.truncatedFrames == 0, "Did not expect a truncated frame.");
}

void reportsTruncatedKnownMessage()
{
    const QByteArray truncated = makeFrame(0x0201, QByteArray::fromHex("010203")).left(27);
    const std::atomic_bool cancelled{false};
    const hc::ScanResult result = scanBytes(truncated, cancelled);
    require(result.completeFrames == 0, "Truncated data must not count as a complete frame.");
    require(result.truncatedFrames == 1, "Expected one truncated HC frame.");
    require(result.detectedIds.value(0x0201) == 1, "Truncated frame ID should still be reported.");
}

void respectsPreexistingCancellation()
{
    const std::atomic_bool cancelled{true};
    const hc::ScanResult result = scanBytes(makeFrame(0x0101, QByteArray(8, '\0')), cancelled);
    require(result.cancelled, "Expected the scan to report cancellation.");
    require(result.completeFrames == 0, "Cancelled scan should not process input.");
}

}

int main()
{
    detectsMultipleMessagesAndSkipsNoise();
    reportsTruncatedKnownMessage();
    respectsPreexistingCancellation();
    return 0;
}
