#pragma once

#include "packets/eventpackettype.h"

#include <QByteArrayView>
#include <QMetaType>

#include <cstddef>
#include <cstring>
#include <vector>

namespace network
{

struct TelemetryNetworkPacket
{
    void deserialize(const QByteArrayView &in)
    {
        const char *data = in.constData();
        std::memcpy(&deviceId, data, fixedPartSize());

        int offset = static_cast<int>(fixedPartSize());
        if (arrayLength > 0)
        {
            array.resize(arrayLength);
            const auto bytesToCopy = static_cast<size_t>(arrayLength) * sizeof(qint16);
            std::memcpy(array.data(), data + offset, bytesToCopy);
            offset += static_cast<int>(bytesToCopy);
        }
        else
        {
            array.clear();
        }

        std::memcpy(&checksum, data + offset, sizeof(checksum));
    }

    static constexpr quint32 arrayLengthOffset()
    {
        return offsetof(TelemetryNetworkPacket, arrayLength);
    }

    static constexpr quint32 fixedPartSize()
    {
        return 20;
    }

    static constexpr quint32 arrayItemSize()
    {
        return sizeof(qint16);
    }

    quint32 deviceId{};
    EventPacketType packetType{};
    quint8 flags{};
    quint16 channelId{};
    quint64 rtc{};
    quint32 arrayLength{};
    std::vector<qint16> array{};
    quint16 checksum{};
};

}

Q_DECLARE_METATYPE(network::TelemetryNetworkPacket)
