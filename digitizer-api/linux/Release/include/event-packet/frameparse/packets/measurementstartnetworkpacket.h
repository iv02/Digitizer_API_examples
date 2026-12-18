#pragma once

#include "packets/eventpackettype.h"

#include <QByteArrayView>

#include <cstring>

namespace network
{

struct MeasurementStartNetworkPacket
{
    static constexpr size_t size()
    {
        return 18;
    }

    void deserialize(const QByteArrayView &in)
    {
        std::memcpy(this, in.constData(), size());
    }

    quint32 deviceId{};
    EventPacketType packetType{};
    quint8 flags{};
    quint16 channelId{};
    quint64 rtc{};
    quint16 checksum{};
};

}
