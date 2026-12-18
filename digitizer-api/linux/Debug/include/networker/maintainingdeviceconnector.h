#pragma once

#include "api.grpc.pb.h"
#include "networkenums.h"

#include <QDateTime>
#include <QObject>
#include <QUuid>

#include <optional>
#include <stop_token>

class QTimer;

namespace network
{

class MaintainingDeviceConnector : public QObject
{
    Q_OBJECT

  signals:
    void connectionEstablished(int64_t id);
    void connectionLost(int64_t id);
    void deviceNetworkEvent(int64_t deviceId, NETWORK_DEVICE_EVENT event, QVariantList parameters) const;

  public:
    MaintainingDeviceConnector(QObject *parent = nullptr);
    ~MaintainingDeviceConnector() override = default;

  public slots:
    bool isConnected() const;
    void initialize(int64_t deviceId, QUuid softwareId, std::shared_ptr<grpc::Channel> channel, std::stop_token stopToken = {});
    void onDeviceConnected();
    void onDeviceDisconnected();

  private:
    void ping();
    void emitDeviceErrorIfChanged(const PingResponse &response);

  private:
    std::stop_token m_stopToken;
    int64_t m_deviceId{};
    QUuid m_softwareId{};

    std::unique_ptr<MaintainingApi::Stub> m_stub;

    bool m_connectionState{false};
    QTimer *m_pingTimer{nullptr};
    QDateTime m_lastPingTime{};
    int m_failedPings{0};
    std::optional<std::pair<uint32_t, QString>> m_lastDeviceError{};
};

} // namespace network
