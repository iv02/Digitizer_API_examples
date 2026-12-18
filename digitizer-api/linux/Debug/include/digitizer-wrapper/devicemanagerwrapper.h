#pragma once

#include "device.h"
#include "devicemanagerbase.h"
#include "digitizerinteractor.h"
#include "packetwrappers/eventdata.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QSharedPointer>
#include <QVariantList>
#include <QVector>
#include <functional>

#include <api.pb.h>

class QThread;

namespace client
{
enum class DataSource;
}

namespace network
{
class NetworkMediator;
class EventPacket;
} // namespace network

namespace device
{

class FirmwareSettingsModelRepositoryBase;

class DeviceManagerWrapper final : public device::DeviceManagerBase
{
    Q_OBJECT

  public:
    explicit DeviceManagerWrapper(QObject *parent = nullptr);
    ~DeviceManagerWrapper() override;

    void initialize() override;
    [[nodiscard]] digi::DeviceDiagnostics deviceDiagnostics(int64_t id) const;

  signals:
    void deviceDiagnosticsChanged(int64_t id, const digi::DeviceDiagnostics &diagnostics);

  public:
    void setDataEventCallback(const std::function<void(const network::EventData &)> &callback);
    void setDataBatchCallback(const std::function<void(const QVector<network::EventData> &batch)> &callback);
    void setDeviceDiscoveryCallback(const std::function<void(int64_t deviceId)> &callback);
    void setTelemetryCallback(const std::function<void(int64_t deviceId, const QJsonDocument &user)> &callback);

  public slots:
    QList<QString> deviceHeaderLabels() const;
    QMap<int64_t, QList<QString>> devices() const;

    bool tryConnectDevice(int64_t);
    bool tryDisconnectDevice(int64_t);
    bool trySetDeviceIp(int64_t, const QString &ip4, const QString &gateway, const QString &subnetMask);
    bool isDeviceConnected(int64_t) const;

    bool tryStartMeasure(int64_t);
    bool tryStopMeasure(int64_t);
    bool isDeviceMeasuring(int64_t) const;

    bool downloadSettings(int64_t id);
    bool uploadSettings(int64_t id);

    QStringList tabNameList(int64_t id) const;
    QStringList fwSettingList(int64_t id, QString fwTypeName) const;

    QVariant getSetting(int64_t id, QString fwTypeName, QString name, int column) const;
    bool setSetting(int64_t id, QString fwTypeName, const QString &name, int column, const QVariant &value);

    QAbstractItemModel *fwSettingTableModel(int64_t id, QString tabName) const;

  private slots:
    void onDataReceivedEvent(client::DataSource source, const QSharedPointer<network::EventPacket> &info,
                             const QSharedPointer<network::EventPacket> &waveform) const;
    void onDataReceivedBatch(client::DataSource source, const QSharedPointer<QVector<network::EventData>> &batch) const;

  private slots:
    void onTelemetryReceived(int64_t deviceId, const QJsonDocument &user) const;
    void onDeviceDiscovered(int64_t deviceId);

  private:
    void updateDeviceDiagnostics(int64_t id);
    std::map<int64_t, digi::DeviceDiagnostics> m_lastDiagnostics;
    std::function<void(const network::EventData &)> m_dataEventCallback;
    std::function<void(const QVector<network::EventData> &batch)> m_dataBatchCallback;
    std::function<void(int64_t deviceId)> m_deviceDiscoveryCallback;
    std::function<void(int64_t deviceId, const QJsonDocument &user)> m_telemetryCallback;
};

} // namespace device
