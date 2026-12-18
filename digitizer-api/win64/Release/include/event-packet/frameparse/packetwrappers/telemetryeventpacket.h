#pragma once

#include "eventpacketbase.h"

#include <memory>
#include <vector>

namespace network
{

struct TelemetryNetworkPacket;

class TelemetryEventPacket : public EventPacket
{
    Q_OBJECT

  public:
    TelemetryEventPacket();
    explicit TelemetryEventPacket(const TelemetryNetworkPacket &packet);
    explicit TelemetryEventPacket(const std::shared_ptr<TelemetryNetworkPacket> &packet);

    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;

  protected:
    [[nodiscard]] bool compare(EventPacket *other) const override;

  public:
    std::vector<qint16> m_telemetry{};

  private:
    void assignFrom(const TelemetryNetworkPacket &packet);
};

}
