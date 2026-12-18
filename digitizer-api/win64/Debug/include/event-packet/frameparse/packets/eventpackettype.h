#pragma once

#include <QObject>

namespace network
{
Q_NAMESPACE

enum class EventPacketType : quint8
{
    InterleavedWaveform = 0,
    PsdEventInfo = 1,
    PsdWaveform = 2,
    PhaEventInfo = 3,
    PhaWaveform = 4,
    Detectron2DData = 5,
    DetectronStatisticData = 6,
    SplitUpWaveform = 7,
    DeviceSpectrum16 = 8,
    DeviceSpectrum32 = 9,
    PsdEventInfoV2 = 10,
    ReducedEventInfoPSD = 11,
    ReducedEventInfoPHA = 12,
    Telemetry = 13,
    MeasurementStart = 14,
    InvalidEventInfo = 255
};

Q_ENUM_NS(EventPacketType)

} // namespace network
