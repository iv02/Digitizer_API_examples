#pragma once

#include "commanddeviceconnector.h"
#include "frameparse/packets/eventpackettype.h"
#include "frameparse/packetwrappers/eventdata.h"
#include "maintainingdeviceconnector.h"
#include "model/event_group.h"
#include "networkenums.h"
#include "threaded.h"

#include <QJsonDocument>
#include <QObject>
#include <QSharedPointer>
#include <QTcpServer>
#include <QUuid>

#include <chrono>
#include <deque>
#include <map>
#include <memory>
#include <vector>

class DiscoverBroadcastMessage;
class QUdpSocket;
class QTimer;

namespace client
{
enum class DataSource;
class SettingsRepository;
} // namespace client

namespace network
{
class MeasurementDataPipeline;
class EventPacket;
struct TelemetryNetworkPacket;

class NetworkWorker final : public QObject
{
    Q_OBJECT

  signals:
    void telemetryReceived(quint32 deviceId, const QJsonDocument &user) const;
    void developerTelemetryReceived(quint32 deviceId, const QString &developer) const;
    void deviceNetworkEvent(int64_t id, NETWORK_DEVICE_EVENT event, QVariantList parameters) const;
    void dataReceivedEvent(client::DataSource source, QSharedPointer<EventPacket> info, QSharedPointer<EventPacket> waveform) const;
    void dataReceivedBatch(client::DataSource source, const QSharedPointer<QVector<EventData>> &batch) const;
    void buildDevice(const uint32_t &deviceId, const DiscoverBroadcastMessage &message, const quint16 &port);

  public:
    NetworkWorker(std::optional<unsigned int> flushInterval = std::nullopt, QObject *parent = nullptr);
    ~NetworkWorker() override;

    void sendCommand(int64_t id, NETWORK_DEVICE_COMMAND command, const QVariantList &parameters);
    void resetDeviceNetworkSettings(uint32_t deviceId);

  private slots:
    void onTelemetryReceived(const network::TelemetryNetworkPacket &packet) const;
    void onConnectionLost(int64_t id) noexcept;
    void onDiscoverLostTimeout() noexcept;
    void onEventGroupsReady(const std::vector<EventGroup> &groups) const;
    void onCommandDeviceNetworkEvent(int64_t id, NETWORK_DEVICE_EVENT event, const QVariantList &parameters);

  private:
    void addToBuffer(const QSharedPointer<EventPacket> &info, const QSharedPointer<EventPacket> &waveform) const;
    std::optional<quint16> deviceDataPort(int64_t deviceId) const;
    void setupSockets();
    void setupConnections();
    void processPendingDiscoverData();
    void flushBuffer() const;

  private:
    QUdpSocket *m_discover{nullptr};
    QUdpSocket *m_emergency{nullptr};
    std::map<int64_t, std::unique_ptr<QTcpServer>> m_dataServers{};

    QUuid m_softwareId{};
    std::map<int64_t, client::Threaded<MaintainingDeviceConnector>> m_maintainConnectors{};
    std::map<int64_t, client::Threaded<CommandDeviceConnector>> m_commandConnectors{};
    std::map<int64_t, QSharedPointer<MeasurementDataPipeline>> m_pipelines{};
    std::map<quint16, int64_t> m_ports{};

    std::map<int64_t, std::chrono::time_point<std::chrono::steady_clock>> m_discoverTimes{};
    QTimer *m_discoverLostTimer;

    mutable std::map<int64_t, std::deque<EventData>> m_dataBuffers{};

    QTimer *m_flushTimer{nullptr};
    bool m_useBatchMode{false};
};

} // namespace network
