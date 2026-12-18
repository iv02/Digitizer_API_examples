#pragma once

#include "eventpacketbase.h"

#include <memory>

namespace network
{

struct MeasurementStartNetworkPacket;

class MeasurementStartEventPacket : public EventPacket
{
    Q_OBJECT

  public:
    MeasurementStartEventPacket();
    explicit MeasurementStartEventPacket(const std::shared_ptr<MeasurementStartNetworkPacket> &packet);

    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;

  protected:
    [[nodiscard]] bool compare(EventPacket *other) const override;
};

}
