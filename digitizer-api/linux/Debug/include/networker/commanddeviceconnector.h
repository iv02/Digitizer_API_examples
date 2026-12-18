#pragma once

#include "api.grpc.pb.h"
#include "api.pb.h"

#include <QDateTime>
#include <QObject>
#include <QUuid>

#include <stop_token>

namespace network
{
enum class NETWORK_DEVICE_EVENT;
enum class NETWORK_DEVICE_COMMAND;

class CommandDeviceConnector : public QObject
{
    Q_OBJECT
  signals:
    void deviceNetworkEvent(int64_t deviceId, NETWORK_DEVICE_EVENT event, QVariantList parameters) const;

  public:
    CommandDeviceConnector(QObject *parent = nullptr);
    ~CommandDeviceConnector() override = default;

  public slots:
    void initialize(int64_t deviceId, QUuid softwareId, std::shared_ptr<grpc::Channel> channel, quint16 port, std::stop_token stopToken = {});
    void sendCommand(NETWORK_DEVICE_COMMAND command, QVariantList parameters) const;

  private:
    void processConnectDevice(grpc::ClientContext &context) const;
    void processDisconnectDevice(grpc::ClientContext &context) const;
    void processSetDeviceIp(grpc::ClientContext &context, QVariantList parameters) const;
    void processSetFactoryParameters(grpc::ClientContext &context, QVariantList parameters) const;
    void processUpdateDeviceFirmware(grpc::ClientContext &context, QVariantList parameters) const;
    void processUpdateDeviceRootFS(grpc::ClientContext &context, QVariantList parameters) const;
    void processRebootDevice(grpc::ClientContext &context) const;
    void processGetFirmwareSettingsSchema(grpc::ClientContext &context, QVariantList parameters) const;
    void processGetFirmwareSettingsValues(grpc::ClientContext &context, QVariantList parameters) const;
    void processSetFirmwareSettingsValues(grpc::ClientContext &context, QVariantList parameters) const;
    void processGetProtocolVersion(grpc::ClientContext &context) const;
    void processStartDeviceMeasurement(grpc::ClientContext &context, QVariantList parameters) const;
    void processStartDeviceMeasurementWithTime(grpc::ClientContext &context, QVariantList parameters) const;
    void processStopDeviceMeasurement(grpc::ClientContext &context, QVariantList parameters) const;

  private:
    std::stop_token m_stopToken;
    int64_t m_deviceId{};
    QUuid m_softwareId{};

    std::unique_ptr<CommandApi::Stub> m_stub;

    quint16 m_port{};
};

} // namespace network
