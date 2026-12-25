#include "HcFrameScanner.h"
#include "HcProtocolParseAsc.h"

#include <QBuffer>
#include <QDebug>
#include <QtEndian>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <stdexcept>
#include <utility>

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

void writeU16(QByteArray& bytes, int offset, quint16 value)
{
    qToLittleEndian(value, reinterpret_cast<uchar*>(bytes.data() + offset));
}

void writeU32(QByteArray& bytes, int offset, quint32 value)
{
    qToLittleEndian(value, reinterpret_cast<uchar*>(bytes.data() + offset));
}

void writeFloat(QByteArray& bytes, int offset, float value)
{
    quint32 bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    writeU32(bytes, offset, bits);
}

void writeDouble(QByteArray& bytes, int offset, double value)
{
    quint64 bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    qToLittleEndian(bits, reinterpret_cast<uchar*>(bytes.data() + offset));
}

void refreshFrameCrc(QByteArray& frame)
{
    writeU32(frame, frame.size() - 4,
             hc::calculateCrc32(frame.left(frame.size() - 4)));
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

QByteArray makeValidFrame(quint16 messageId, QByteArray payload)
{
    QByteArray frame = makeFrame(messageId, std::move(payload));
    refreshFrameCrc(frame);
    return frame;
}

QByteArray makeInspvatzcbFrame()
{
    QByteArray frame = makeFrame(0x1201, QByteArray(270, '\0'));
    writeU16(frame, 8, 2400);
    writeU32(frame, 10, 12345678);
    writeU32(frame, 14, 123456789);
    frame[18] = 3;
    frame[19] = 4;
    writeU16(frame, 20, 0xAABB);

    writeU16(frame, 22, 2445);
    writeDouble(frame, 24, 284713.123456);
    writeDouble(frame, 32, 31.159604551);
    writeDouble(frame, 40, 121.178479901);
    writeFloat(frame, 48, 664.2723F);
    writeFloat(frame, 52, -60.3881F);
    writeFloat(frame, 56, 0.12345F);
    writeFloat(frame, 68, 12.3456F);
    writeFloat(frame, 72, -1.236F);
    writeFloat(frame, 76, 45.6789F);
    writeFloat(frame, 80, 0.01123F);
    writeFloat(frame, 116, 0.12345F);
    writeFloat(frame, 128, 0.23456F);
    writeFloat(frame, 140, 4.5678F);
    writeFloat(frame, 144, 12.3456F);
    writeFloat(frame, 148, 23.4567F);
    writeU16(frame, 152, 0x000A);
    writeFloat(frame, 154, 1.26F);
    writeFloat(frame, 164, 2.34567F);
    writeFloat(frame, 172, 3.4567F);
    writeFloat(frame, 220, 4.56789F);
    writeFloat(frame, 236, 5.6789F);
    writeFloat(frame, 248, 6.7891F);
    for (int i = 0; i < 16; ++i) {
        frame[276 + i] = static_cast<char>(i);
    }

    refreshFrameCrc(frame);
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

void convertsValidInspvatzcbFrame()
{
    const QByteArray frame = makeInspvatzcbFrame();
    const hc::HcAsciiConversion conversion = hc::convertFrame(0x1201, frame);
    require(conversion.checksumValid, "Expected the HCINSPVATZCB CRC to validate.");

    const QStringList sections = conversion.asciiLine.split(QLatin1Char(';'));
    require(sections.size() == 2, "Expected separate ASC header and body sections.");
    require(sections[0]
                == QStringLiteral("#HCINSPVATZCA,270,1201,2400,12345678,123456789,3,4,43707"),
            "ASC header fields were not formatted as expected.");

    const QStringList body = sections[1].section(QLatin1Char('*'), 0, 0)
                                 .split(QLatin1Char(','));
    require(body.size() == 65, "Expected all HCINSPVATZCB body fields.");
    require(body[0] == QStringLiteral("2445")
                && body[1] == QStringLiteral("284713.123")
                && body[2] == QStringLiteral("31.15960455")
                && body[3] == QStringLiteral("121.17847990")
                && body[4] == QStringLiteral("664.272")
                && body[5] == QStringLiteral("-60.388")
                && body[6] == QStringLiteral("0.123")
                && body[9] == QStringLiteral("12.35")
                && body[10] == QStringLiteral("-1.24")
                && body[11] == QStringLiteral("45.68")
                && body[12] == QStringLiteral("0.011")
                && body[21] == QStringLiteral("0.123")
                && body[24] == QStringLiteral("0.235")
                && body[27] == QStringLiteral("4.568")
                && body[28] == QStringLiteral("12.346")
                && body[29] == QStringLiteral("23.457")
                && body[30] == QStringLiteral("A")
                && body[31] == QStringLiteral("1.3")
                && body[35] == QStringLiteral("2.3457")
                && body[38] == QStringLiteral("3.457")
                && body[50] == QStringLiteral("4.5679")
                && body[54] == QStringLiteral("5.679")
                && body[57] == QStringLiteral("6.789"),
            "ASC body fields were not decoded in protocol order.");
    require(body.last() == QStringLiteral("0"),
            "HCINSPVATZCB Reserved[16] must be forced to one zero field.");

    const QString expectedCrc = QStringLiteral("%1")
                                    .arg(hc::calculateCrc32(frame.left(frame.size() - 4)),
                                         8, 16, QLatin1Char('0'))
                                    .toUpper();
    require(sections[1].endsWith(QLatin1Char('*') + expectedCrc),
            "ASC output does not end with the calculated CRC32.");
}

void rejectsInspvatzcbFrameWithInvalidCrc()
{
    QByteArray frame = makeInspvatzcbFrame();
    frame[frame.size() - 1] ^= 1;
    const hc::HcAsciiConversion conversion = hc::convertFrame(0x1201, frame);
    require(!conversion.checksumValid, "Expected a mismatched frame CRC to be rejected.");
    require(conversion.asciiLine.isEmpty(), "CRC-invalid frame must not produce an ASC line.");
}

void scanCallbackCountsConvertedAndInvalidFrames()
{
    QByteArray validFrame = makeInspvatzcbFrame();
    QByteArray invalidFrame = validFrame;
    invalidFrame[invalidFrame.size() - 1] ^= 1;

    QByteArray input = validFrame + invalidFrame
                       + makeFrame(0x0101, QByteArray::fromHex("AABBCC"));
    QBuffer buffer(&input);
    require(buffer.open(QIODevice::ReadOnly), "Could not open in-memory mixed input.");

    const std::atomic_bool cancelled{false};
    QStringList outputLines;
    const hc::ScanResult result = hc::scan(
        buffer,
        input.size(),
        cancelled,
        {},
        [&outputLines](quint16 messageId, const QByteArray& frame) {
            if (messageId != 0x1201) {
                return hc::FrameDisposition::Ignored;
            }

            const hc::HcAsciiConversion conversion = hc::convertFrame(messageId, frame);
            if (!conversion.checksumValid) {
                return hc::FrameDisposition::ChecksumMismatch;
            }
            outputLines.append(conversion.asciiLine);
            return hc::FrameDisposition::Converted;
        });

    require(result.completeFrames == 3, "Expected all three complete input frames.");
    require(result.convertedFrames == 1, "Expected one successfully converted frame.");
    require(result.checksumFailures == 1, "Expected one HC CRC failure.");
    require(outputLines.size() == 1, "Only CRC-valid HCINSPVATZCB frames should be emitted.");
}

void convertsAllNewlySupportedProtocols()
{
    QByteArray gnss = makeFrame(0x0101, QByteArray(140, '\0'));
    writeDouble(gnss, 22, 31.159604551);
    writeDouble(gnss, 30, 121.178479901);
    writeFloat(gnss, 38, 664.2723F);
    writeU16(gnss, 83, 12);
    writeFloat(gnss, 89, 1.26F);
    writeFloat(gnss, 93, 2.34567F);
    gnss[150] = static_cast<char>(0xA5);
    refreshFrameCrc(gnss);
    const hc::HcAsciiConversion gnssResult = hc::convertFrame(0x0101, gnss);
    require(gnssResult.checksumValid, "HCRAWGNSSPVATB CRC should validate.");
    require(gnssResult.asciiLine.startsWith(
                QStringLiteral("#HCRAWGNSSPVATA,140,0101,0,0,0,0,0,0;")),
            "HCRAWGNSSPVATB should use its ASCII tag and unprefixed ID.");
    const QStringList gnssBody = gnssResult.asciiLine.section(QLatin1Char(';'), 1)
                                     .section(QLatin1Char('*'), 0, 0)
                                     .split(QLatin1Char(','));
    require(gnssBody.size() == 46
                && gnssBody[0] == QStringLiteral("31.15960455")
                && gnssBody[1] == QStringLiteral("121.17847990")
                && gnssBody[2] == QStringLiteral("664.272")
                && gnssBody[17] == QStringLiteral("1.3")
                && gnssBody[18] == QStringLiteral("2.3457")
                && gnssBody[34] == QStringLiteral("165"),
            "HCRAWGNSSPVATB fields or precision are incorrect.");

    QByteArray inspvat = makeFrame(0x0201, QByteArray(166, '\0'));
    writeU16(inspvat, 22, 2445);
    writeDouble(inspvat, 24, 284713.123456);
    writeDouble(inspvat, 32, 31.159604551);
    writeDouble(inspvat, 40, 121.178479901);
    writeU16(inspvat, 152, 0x000A);
    writeFloat(inspvat, 154, 1.26F);
    inspvat[184] = 1;
    inspvat[185] = 0x11;
    inspvat[186] = 0x22;
    inspvat[187] = 0x33;
    refreshFrameCrc(inspvat);
    const hc::HcAsciiConversion inspvatResult = hc::convertFrame(0x0201, inspvat);
    require(inspvatResult.checksumValid, "HCINSPVATB CRC should validate.");
    require(inspvatResult.asciiLine.startsWith(
                QStringLiteral("#HCINSPVATA,166,0201,0,0,0,0,0,0;")),
            "HCINSPVATB should use its ASCII tag and unprefixed ID.");
    const QStringList inspvatBody = inspvatResult.asciiLine.section(QLatin1Char(';'), 1)
                                        .section(QLatin1Char('*'), 0, 0)
                                        .split(QLatin1Char(','));
    require(inspvatBody.size() == 45
                && inspvatBody[1] == QStringLiteral("284713.123")
                && inspvatBody[2] == QStringLiteral("31.15960455")
                && inspvatBody[30] == QStringLiteral("A")
                && inspvatBody[31] == QStringLiteral("1.3")
                && inspvatBody.mid(42)
                       == QStringList{QStringLiteral("17"), QStringLiteral("34"),
                                      QStringLiteral("51")},
            "HCINSPVATB fields or precision are incorrect.");

    QByteArray odo = makeFrame(0x0103, QByteArray(20, '\0'));
    writeU16(odo, 22, static_cast<quint16>(1234));
    writeU16(odo, 24, static_cast<quint16>(-2345));
    writeU16(odo, 26, 50);
    writeU16(odo, 28, 100);
    writeU16(odo, 30, static_cast<quint16>(-1234));
    odo[32] = 4;
    odo[33] = 1;
    writeU32(odo, 34, 12345678);
    odo[38] = 1;
    odo[39] = 0x10;
    odo[40] = 0x20;
    odo[41] = 0x30;
    refreshFrameCrc(odo);
    const hc::HcAsciiConversion odoResult = hc::convertFrame(0x0103, odo);
    require(odoResult.checksumValid, "HCRAWODOB CRC should validate.");
    require(odoResult.asciiLine.startsWith(
                QStringLiteral("#HCRAWODOA,20,0103,0,0,0,0,0,0;")),
            "HCRAWODOB should use its ASCII tag and unprefixed ID.");
    const QStringList odoBody = odoResult.asciiLine.section(QLatin1Char(';'), 1)
                                    .section(QLatin1Char('*'), 0, 0)
                                    .split(QLatin1Char(','));
    require(odoBody == QStringList{
                QStringLiteral("12.340"), QStringLiteral("-23.450"), QStringLiteral("0.500"),
                QStringLiteral("1.000"), QStringLiteral("-24.680"), QStringLiteral("4"),
                QStringLiteral("1"), QStringLiteral("12345678"), QStringLiteral("1"),
                QStringLiteral("16"), QStringLiteral("32"), QStringLiteral("48")},
            "HCRAWODOB scaled fields or byte arrays are incorrect.");

    for (const auto entry : {std::pair<quint16, QString>{0x0107, QStringLiteral("HCRAWIMUA")},
                             std::pair<quint16, QString>{0x0108, QStringLiteral("HCRAWIMUVA")}}) {
        QByteArray imu = makeFrame(entry.first, QByteArray(42, '\0'));
        writeU16(imu, 22, 2400);
        writeDouble(imu, 24, 12345.6789);
        writeFloat(imu, 32, 1.23456F);
        writeFloat(imu, 44, -2.34567F);
        imu[60] = 0xA5;
        writeU16(imu, 61, static_cast<quint16>(-1234));
        imu[63] = 0x5A;
        refreshFrameCrc(imu);
        const hc::HcAsciiConversion imuResult = hc::convertFrame(entry.first, imu);
        require(imuResult.checksumValid, "HC raw IMU CRC should validate.");
        require(imuResult.asciiLine.startsWith(
                    QStringLiteral("#%1,42,%2,0,0,0,0,0,0;").arg(entry.second,
                                                       QStringLiteral("%1")
                                                           .arg(entry.first, 4, 16,
                                                                QLatin1Char('0'))
                                                           .toUpper())),
                "HC raw IMU tag or header ID is incorrect.");
        const QStringList imuBody = imuResult.asciiLine.section(QLatin1Char(';'), 1)
                                        .section(QLatin1Char('*'), 0, 0)
                                        .split(QLatin1Char(','));
        require(imuBody.size() == 12
                    && imuBody[1] == QStringLiteral("12345.679")
                    && imuBody[2] == QStringLiteral("1.235")
                    && imuBody[5] == QStringLiteral("-2.346")
                    && imuBody[9] == QStringLiteral("165")
                    && imuBody[10] == QStringLiteral("-12.34")
                    && imuBody[11] == QStringLiteral("90"),
                "HC raw IMU body or precision is incorrect.");
    }
}

}

int main()
{
    require(hc::calculateCrc32(QByteArray("123456789")) == 0x2DFD2D88U,
            "CRC32 implementation does not match the supplied algorithm.");
    detectsMultipleMessagesAndSkipsNoise();
    reportsTruncatedKnownMessage();
    respectsPreexistingCancellation();
    convertsValidInspvatzcbFrame();
    rejectsInspvatzcbFrameWithInvalidCrc();
    scanCallbackCountsConvertedAndInvalidFrames();
    convertsAllNewlySupportedProtocols();
    return 0;
}
