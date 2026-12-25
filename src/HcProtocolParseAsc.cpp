#include "HcProtocolParseAsc.h"

#include <QtEndian>

#include <QStringList>

#include <cstring>
#include <stdexcept>

namespace hc {
namespace {

constexpr int HeaderSize = 22;
constexpr int ChecksumSize = 4;

quint16 readU16(const QByteArray& bytes, int offset)
{
    return qFromLittleEndian<quint16>(
        reinterpret_cast<const uchar*>(bytes.constData() + offset));
}

qint16 readI16(const QByteArray& bytes, int offset)
{
    return qFromLittleEndian<qint16>(
        reinterpret_cast<const uchar*>(bytes.constData() + offset));
}

quint32 readU32(const QByteArray& bytes, int offset)
{
    return qFromLittleEndian<quint32>(
        reinterpret_cast<const uchar*>(bytes.constData() + offset));
}

float readFloat(const QByteArray& bytes, int offset)
{
    const quint32 bits = readU32(bytes, offset);
    float value = 0;
    static_assert(sizeof(value) == sizeof(bits));
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

double readDouble(const QByteArray& bytes, int offset)
{
    const quint64 bits = qFromLittleEndian<quint64>(
        reinterpret_cast<const uchar*>(bytes.constData() + offset));
    double value = 0;
    static_assert(sizeof(value) == sizeof(bits));
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

QString formatFloat(float value, int precision)
{
    return QString::number(value, 'f', precision);
}

QString formatDouble(double value, int precision)
{
    return QString::number(value, 'f', precision);
}

void appendFloatRange(QStringList& fields,
                      const QByteArray& frame,
                      int firstOffset,
                      int lastOffset,
                      int precision)
{
    for (int offset = firstOffset; offset <= lastOffset; offset += 4) {
        fields.append(formatFloat(readFloat(frame, offset), precision));
    }
}

void appendUCharRange(QStringList& fields,
                      const QByteArray& frame,
                      int firstOffset,
                      int count)
{
    for (int i = 0; i < count; ++i) {
        fields.append(QString::number(static_cast<quint8>(frame.at(firstOffset + i))));
    }
}

QString formatStat(const QByteArray& frame, int offset)
{
    return QString::number(readU16(frame, offset), 16).toUpper();
}

QStringList formatHcInspvatzcbBody(const QByteArray& frame)
{
    QStringList fields;
    fields.reserve(65);
    fields.append(QString::number(readU16(frame, 22)));
    fields.append(formatDouble(readDouble(frame, 24), 3));
    fields.append(formatDouble(readDouble(frame, 32), 8));
    fields.append(formatDouble(readDouble(frame, 40), 8));
    appendFloatRange(fields, frame, 48, 64, 3);
    appendFloatRange(fields, frame, 68, 76, 2);
    appendFloatRange(fields, frame, 80, 124, 3);
    appendFloatRange(fields, frame, 128, 148, 3);

    fields.append(formatStat(frame, 152));
    fields.append(formatFloat(readFloat(frame, 154), 1));
    fields.append(QString::number(readU16(frame, 158)));
    fields.append(QString::number(readU16(frame, 160)));
    fields.append(QString::number(readU16(frame, 162)));
    fields.append(formatFloat(readFloat(frame, 164), 4));
    fields.append(QString::number(readU16(frame, 168)));
    fields.append(QString::number(readU16(frame, 170)));

    appendFloatRange(fields, frame, 172, 216, 3);
    appendFloatRange(fields, frame, 220, 232, 4);
    appendFloatRange(fields, frame, 236, 272, 3);
    fields.append(QStringLiteral("0"));
    return fields;
}

QStringList formatHcRawGnssPvatBody(const QByteArray& frame)
{
    QStringList fields;
    fields.reserve(46);
    fields.append(formatDouble(readDouble(frame, 22), 8));
    fields.append(formatDouble(readDouble(frame, 30), 8));
    appendFloatRange(fields, frame, 38, 54, 3);
    appendFloatRange(fields, frame, 58, 78, 3);
    fields.append(QString::number(static_cast<quint8>(frame.at(82))));
    fields.append(QString::number(readU16(frame, 83)));
    fields.append(QString::number(readU16(frame, 85)));
    fields.append(QString::number(readU16(frame, 87)));
    fields.append(formatFloat(readFloat(frame, 89), 1));
    appendFloatRange(fields, frame, 93, 109, 4);
    fields.append(formatFloat(readFloat(frame, 113), 3));
    fields.append(formatFloat(readFloat(frame, 117), 3));
    fields.append(QString::number(static_cast<quint8>(frame.at(121))));
    fields.append(QString::number(readU16(frame, 122)));
    fields.append(QString::number(readU16(frame, 124)));
    fields.append(formatFloat(readFloat(frame, 126), 3));
    fields.append(formatFloat(readFloat(frame, 130), 3));
    fields.append(formatFloat(readFloat(frame, 134), 2));
    appendFloatRange(fields, frame, 138, 146, 3);
    appendUCharRange(fields, frame, 150, 12);
    return fields;
}

QStringList formatHcInspvatBody(const QByteArray& frame)
{
    QStringList fields;
    fields.reserve(45);
    fields.append(QString::number(readU16(frame, 22)));
    fields.append(formatDouble(readDouble(frame, 24), 3));
    fields.append(formatDouble(readDouble(frame, 32), 8));
    fields.append(formatDouble(readDouble(frame, 40), 8));
    appendFloatRange(fields, frame, 48, 64, 3);
    appendFloatRange(fields, frame, 68, 76, 2);
    appendFloatRange(fields, frame, 80, 124, 3);
    appendFloatRange(fields, frame, 128, 148, 3);
    fields.append(formatStat(frame, 152));
    fields.append(formatFloat(readFloat(frame, 154), 1));
    fields.append(QString::number(readU16(frame, 158)));
    fields.append(QString::number(readU16(frame, 160)));
    fields.append(QString::number(readU16(frame, 162)));
    fields.append(formatFloat(readFloat(frame, 164), 4));
    fields.append(QString::number(readU16(frame, 168)));
    fields.append(QString::number(readU16(frame, 170)));
    appendFloatRange(fields, frame, 172, 180, 3);
    fields.append(QString::number(static_cast<quint8>(frame.at(184))));
    appendUCharRange(fields, frame, 185, 3);
    return fields;
}

QStringList formatHcRawOdoBody(const QByteArray& frame)
{
    QStringList fields;
    fields.reserve(12);
    for (int offset = 22; offset <= 28; offset += 2) {
        fields.append(formatFloat(static_cast<float>(readI16(frame, offset)) * 0.01F, 3));
    }
    fields.append(formatFloat(static_cast<float>(readI16(frame, 30)) * 0.02F, 3));
    fields.append(QString::number(static_cast<quint8>(frame.at(32))));
    fields.append(QString::number(static_cast<quint8>(frame.at(33))));
    fields.append(QString::number(readU32(frame, 34)));
    fields.append(QString::number(static_cast<quint8>(frame.at(38))));
    appendUCharRange(fields, frame, 39, 3);
    return fields;
}

QStringList formatHcRawImuBody(const QByteArray& frame)
{
    QStringList fields;
    fields.reserve(12);
    fields.append(QString::number(readU16(frame, 22)));
    fields.append(formatDouble(readDouble(frame, 24), 3));
    appendFloatRange(fields, frame, 32, 56, 3);
    fields.append(QString::number(static_cast<quint8>(frame.at(60))));
    fields.append(formatFloat(static_cast<float>(readI16(frame, 61)) * 0.01F, 2));
    fields.append(QString::number(static_cast<quint8>(frame.at(63))));
    return fields;
}

QString asciiTag(quint16 messageId)
{
    switch (messageId) {
    case 0x0101:
        return QStringLiteral("HCRAWGNSSPVATA");
    case 0x0201:
        return QStringLiteral("HCINSPVATA");
    case 0x0103:
        return QStringLiteral("HCRAWODOA");
    case 0x0107:
        return QStringLiteral("HCRAWIMUA");
    case 0x0108:
        return QStringLiteral("HCRAWIMUVA");
    case 0x1201:
        return QStringLiteral("HCINSPVATZCA");
    default:
        return {};
    }
}

int expectedBodySize(quint16 messageId)
{
    switch (messageId) {
    case 0x0101:
        return 140;
    case 0x0201:
        return 166;
    case 0x0103:
        return 20;
    case 0x0107:
    case 0x0108:
        return 42;
    case 0x1201:
        return 270;
    default:
        return -1;
    }
}

QStringList formatBody(quint16 messageId, const QByteArray& frame)
{
    switch (messageId) {
    case 0x0101:
        return formatHcRawGnssPvatBody(frame);
    case 0x0201:
        return formatHcInspvatBody(frame);
    case 0x0103:
        return formatHcRawOdoBody(frame);
    case 0x0107:
    case 0x0108:
        return formatHcRawImuBody(frame);
    case 0x1201:
        return formatHcInspvatzcbBody(frame);
    default:
        return {};
    }
}

}

std::uint32_t calculateCrc32(const QByteArray& data)
{
    std::uint32_t crc = 0;
    for (const char byte : data) {
        crc ^= static_cast<quint8>(byte);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320U) : (crc >> 1);
        }
    }
    return crc;
}

bool supportsAsciiConversion(quint16 messageId)
{
    return expectedBodySize(messageId) >= 0;
}

HcAsciiConversion convertFrame(quint16 messageId, const QByteArray& frame)
{
    const int bodySize = expectedBodySize(messageId);
    if (bodySize < 0
        || frame.size() != HeaderSize + bodySize + ChecksumSize
        || frame.left(4) != QByteArray::fromHex("aacc4843")
        || readU16(frame, 4) != bodySize
        || readU16(frame, 6) != messageId) {
        throw std::invalid_argument("Invalid HC frame for ASCII conversion.");
    }

    const std::uint32_t calculatedCrc = calculateCrc32(frame.left(frame.size() - ChecksumSize));
    const std::uint32_t storedCrc = readU32(frame, frame.size() - ChecksumSize);
    if (calculatedCrc != storedCrc) {
        return {};
    }

    QStringList headerFields;
    headerFields.reserve(8);
    headerFields.append(QString::number(readU16(frame, 4)));
    headerFields.append(QStringLiteral("%1")
                            .arg(messageId, 4, 16, QLatin1Char('0'))
                            .toUpper());
    headerFields.append(QString::number(readU16(frame, 8)));
    headerFields.append(QString::number(readU32(frame, 10)));
    headerFields.append(QString::number(readU32(frame, 14)));
    headerFields.append(QString::number(static_cast<quint8>(frame.at(18))));
    headerFields.append(QString::number(static_cast<quint8>(frame.at(19))));
    headerFields.append(QString::number(readU16(frame, 20)));

    const QString crcText = QStringLiteral("%1")
                                .arg(calculatedCrc, 8, 16, QLatin1Char('0'))
                                .toUpper();
    HcAsciiConversion result;
    result.checksumValid = true;
    result.asciiLine = QStringLiteral("#%1,%2;%3*%4")
                           .arg(asciiTag(messageId),
                                headerFields.join(QLatin1Char(',')),
                                formatBody(messageId, frame).join(QLatin1Char(',')),
                                crcText);
    return result;
}

}
