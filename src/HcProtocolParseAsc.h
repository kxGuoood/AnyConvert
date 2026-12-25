#pragma once

#include <QByteArray>
#include <QString>

#include <cstdint>

namespace hc {

struct HcAsciiConversion {
    bool checksumValid = false;
    QString asciiLine;
};

std::uint32_t calculateCrc32(const QByteArray& data);
bool supportsAsciiConversion(quint16 messageId);
HcAsciiConversion convertFrame(quint16 messageId, const QByteArray& frame);

}
