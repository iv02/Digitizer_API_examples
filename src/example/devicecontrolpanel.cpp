#include "devicecontrolpanel.h"
#include "digitizerinteractor.h"

#include <QAction>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QHostAddress>
#include <QInputDialog>
#include <QJsonDocument>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStandardItemModel>
#include <QTableView>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

using namespace digi;

static QString diagnosticsText(int64_t id, const DeviceDiagnostics &diagnostics)
{
    QString state;
    switch (diagnostics.connection)
    {
    case DeviceConnectionState::Unknown:
        state = DeviceControlPanel::tr("Unknown");
        break;
    case DeviceConnectionState::Disconnected:
        state = DeviceControlPanel::tr("Disconnected");
        break;
    case DeviceConnectionState::Connected:
        state = DeviceControlPanel::tr("Connected");
        break;
    case DeviceConnectionState::Unstable:
        state = DeviceControlPanel::tr("Unstable");
        break;
    case DeviceConnectionState::Lost:
        state = DeviceControlPanel::tr("Lost");
        break;
    }
    return DeviceControlPanel::tr("Id %1: %2, error %3 %4").arg(id).arg(state).arg(diagnostics.errorCode).arg(diagnostics.errorText).trimmed();
}

DeviceControlPanel::DeviceControlPanel(DigitizerInteractor *interactor, QWidget *parent) : QWidget(parent), m_interactor(interactor)
{
    setupUi();
    setupConnections();
    setupTableStyle();
}

int64_t DeviceControlPanel::currentDeviceId() const
{
    int64_t id = -1;
    if (auto index = m_devicesTable->currentIndex(); index.isValid())
    {
        index = m_devicesTable->model()->index(index.row(), 1);
        if (auto idv = m_devicesTable->model()->data(index); idv.isValid())
        {
            bool ok;
            if (id = idv.toLongLong(&ok); !ok)
                id = -1;
        }
    }
    return id;
}

void DeviceControlPanel::refreshDevices()
{
    const auto selected = currentDeviceId();
    m_devices = m_interactor->devices();
    {
        const QSignalBlocker blocker(m_devicesTable->selectionModel());
        m_devicesModel->setRowCount(static_cast<int>(m_devices.size()));
        int row = 0;
        int selectedRow = -1;
        for (auto it = m_devices.cbegin(); it != m_devices.cend(); ++it, ++row)
        {
            const auto &items = it.value();
            for (int col = 0; col < items.size(); ++col)
                m_devicesModel->setData(m_devicesModel->index(row, col), items[col]);
            if (it.key() == selected)
                selectedRow = row;
        }
        if (selected < 0 && !m_devices.isEmpty())
            selectedRow = 0;
        if (selectedRow >= 0)
            m_devicesTable->selectRow(selectedRow);
        else
            m_devicesTable->selectionModel()->clear();
    }
    onDeviceSelectionChanged();
}

void DeviceControlPanel::appendLog(const QString &text)
{
    logMessage(text);
}

void DeviceControlPanel::logMessage(const QString &message)
{
    QTextCursor cursor(m_logEdit->document());
    cursor.movePosition(QTextCursor::End);
    if (!m_logEdit->document()->isEmpty())
        cursor.insertBlock();
    cursor.insertText(message);
    m_logEdit->setTextCursor(cursor);
}

void DeviceControlPanel::clearLog()
{
    m_logEdit->clear();
}

void DeviceControlPanel::setupUi()
{
    m_devicesModel = new QStandardItemModel(this);
    // Get device table column headers from DigitizerInteractor
    auto headerLabels = m_interactor->deviceHeaderLabels();
    m_devicesModel->setColumnCount(static_cast<int>(headerLabels.size()));
    m_devicesModel->setHorizontalHeaderLabels(headerLabels);

    m_devicesTable = new QTableView(this);
    m_devicesTable->setModel(m_devicesModel);

    m_logEdit = new QTextEdit(this);
    m_logEdit->setReadOnly(true);
    m_logEdit->document()->setMaximumBlockCount(1000);
    m_logEdit->setLineWrapMode(QTextEdit::NoWrap);

    auto splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(m_logEdit);
    splitter->addWidget(m_devicesTable);
    splitter->setStretchFactor(0, 7);
    splitter->setStretchFactor(1, 2);

    m_menuBar = new QMenuBar(this);

    m_deviceMenu = m_menuBar->addMenu("Device");
    m_actionConnectDevice = m_deviceMenu->addAction("Connect device");
    m_actionDisconnectDevice = m_deviceMenu->addAction("Disconnect device");
    m_deviceMenu->addSeparator();
    m_actionStartMeasure = m_deviceMenu->addAction("Start measure");
    m_actionStopMeasure = m_deviceMenu->addAction("Stop measure");

    m_deviceMenu->addSeparator();
    m_deviceMenu->addAction(tr("Show diagnostics"), this, &DeviceControlPanel::onShowDiagnostics);
    m_deviceMenu->addAction(tr("Change IPv4 settings…"), this, &DeviceControlPanel::onSetDeviceIp);
    m_deviceMenu->addAction(tr("Reset network settings by ID…"), this, &DeviceControlPanel::onResetDeviceNetworkSettings);

    m_configMenu = m_menuBar->addMenu(tr("Configuration"));
    m_configMenu->addAction(tr("Check configuration file…"), this, &DeviceControlPanel::onReadConfigurationFile);
    m_actionConfigDownload = m_configMenu->addAction(tr("Download configuration (.dconf)…"));
    m_actionConfigDownload->setToolTip(tr("Export current cached firmware settings to a .dconf file (writeConfigurationFile). "
                                          "Device must be connected; settings should be downloaded first."));
    m_actionConfigUpload = m_configMenu->addAction(tr("Upload configuration (.dconf)…"));
    m_actionConfigUpload->setToolTip(tr("Apply a .dconf file to the selected device (applyConfigurationFile). "
                                        "Device must be connected."));

    m_settingsMenu = m_menuBar->addMenu("Settings");
    m_actionShowFirmwareSettings = m_settingsMenu->addAction("Show FW Settings");
    m_actionUploadSettings = m_settingsMenu->addAction("Upload settings");
    m_actionDownloadSettings = m_settingsMenu->addAction("Download settings");

    m_logMenu = m_menuBar->addMenu("Log");
    auto *telemetry = m_logMenu->addAction(tr("Show user telemetry"));
    telemetry->setCheckable(true);
    connect(telemetry, &QAction::toggled, this, [this, telemetry](bool enabled) {
        if (!enabled)
        {
            m_interactor->setTelemetryCallback(nullptr);
            return;
        }
        m_interactor->setTelemetryCallback([this, telemetry](int64_t id, const QJsonDocument &user) {
            QTimer::singleShot(0, this, [this, telemetry, id, user]() {
                if (telemetry->isChecked())
                    logMessage(tr("Id %1: telemetry %2").arg(id).arg(QString::fromUtf8(user.toJson(QJsonDocument::Compact))));
            });
        });
    });
    m_actionClearLog = m_logMenu->addAction("Clear log");

    auto mainLayout = new QVBoxLayout();
    mainLayout->setMenuBar(m_menuBar);
    mainLayout->addWidget(splitter);
    setLayout(mainLayout);
}

void DeviceControlPanel::setupConnections()
{
    m_interactor->setDeviceDiagnosticsCallback([this](int64_t id, const DeviceDiagnostics &diagnostics) {
        QTimer::singleShot(0, this, [this, id, diagnostics]() {
            logMessage(diagnosticsText(id, diagnostics));
            refreshDevices();
        });
    });
    m_interactor->setDeviceDiscoveryCallback([this](int64_t deviceId) { QTimer::singleShot(0, this, [this, deviceId]() { onDeviceDiscovered(deviceId); }); });

    connect(m_actionConnectDevice, &QAction::triggered, this, &DeviceControlPanel::onConnectDevice);
    connect(m_actionDisconnectDevice, &QAction::triggered, this, &DeviceControlPanel::onDisconnectDevice);
    connect(m_actionStartMeasure, &QAction::triggered, this, &DeviceControlPanel::onStartMeasure);
    connect(m_actionStopMeasure, &QAction::triggered, this, &DeviceControlPanel::onStopMeasure);
    connect(m_actionClearLog, &QAction::triggered, this, &DeviceControlPanel::onClearLog);
    connect(m_actionShowFirmwareSettings, &QAction::triggered, this, &DeviceControlPanel::onLogFirmwareSettings);
    connect(m_actionUploadSettings, &QAction::triggered, this, &DeviceControlPanel::onUploadSettings);
    connect(m_actionDownloadSettings, &QAction::triggered, this, &DeviceControlPanel::onDownloadSettings);
    connect(m_actionConfigDownload, &QAction::triggered, this, &DeviceControlPanel::onConfigDownloadToFile);
    connect(m_actionConfigUpload, &QAction::triggered, this, &DeviceControlPanel::onConfigUploadFromFile);
    connect(m_devicesTable->selectionModel(), &QItemSelectionModel::currentChanged, this, &DeviceControlPanel::onDeviceSelectionChanged);
}

void DeviceControlPanel::setupTableStyle()
{
    m_devicesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_devicesTable->horizontalHeader()->setStretchLastSection(true);
    m_devicesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_devicesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_devicesTable->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_devicesTable->verticalHeader()->setVisible(false);
    m_devicesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
}

void DeviceControlPanel::onDeviceDiscovered(int64_t deviceId)
{
    refreshDevices();
    logMessage(tr("Device discovered: id = %1, total count = %2").arg(deviceId).arg(m_devices.size()));
}

void DeviceControlPanel::onConnectDevice()
{
    auto id = currentDeviceId();
    if (id < 0)
    {
        return;
    }

    // Connect to the selected device using DigitizerInteractor
    auto r = m_interactor->connectDevice(id);
    // Get the number of channels for the connected device
    auto channels = QString("; Channels = ") + QString::number(m_interactor->getDeviceChannels(id));
    logMessage(QString("Id %1: Device %2 connected").arg(id).arg(r ? "" : "not") + channels);
    if (r)
    {
        emit settingsUpdated(id);
    }
}

void DeviceControlPanel::onDisconnectDevice()
{
    auto id = currentDeviceId();
    if (id < 0)
        return;

    // Disconnect from the selected device using DigitizerInteractor
    auto r = m_interactor->disconnectDevice(id);
    logMessage(QString("Id %1: Device %2 disconnected").arg(id).arg(r ? "" : "not"));
}

void DeviceControlPanel::onStartMeasure()
{
    auto id = currentDeviceId();
    if (id < 0)
        return;

    // Start measurement on the selected device using DigitizerInteractor
    auto r = m_interactor->startMeasure(id);
    logMessage(QString("Id %1: Measurement %2 started").arg(id).arg(r ? "" : "not"));
}

void DeviceControlPanel::onStopMeasure()
{
    auto id = currentDeviceId();
    if (id < 0)
        return;

    // Stop measurement on the selected device using DigitizerInteractor
    auto r = m_interactor->stopMeasure(id);
    logMessage(QString("Id %1: Measurement %2 stopped").arg(id).arg(r ? "" : "not"));
}

void DeviceControlPanel::onClearLog()
{
    m_logEdit->clear();
}

void DeviceControlPanel::onDeviceSelectionChanged()
{
    emit deviceSelectionChanged(currentDeviceId());
}

void DeviceControlPanel::onShowDiagnostics()
{
    const auto id = currentDeviceId();
    if (id >= 0)
        logMessage(diagnosticsText(id, m_interactor->deviceDiagnostics(id)));
    else
        logMessage(tr("Select a device to read diagnostics."));
}

void DeviceControlPanel::onSetDeviceIp()
{
    const auto id = currentDeviceId();
    if (id < 0 || !m_interactor->isDeviceConnected(id))
    {
        logMessage(tr("Select a connected device to change its IPv4 settings."));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(tr("IPv4 settings for device %1").arg(id));
    QFormLayout layout(&dialog);
    QLineEdit ip, gateway, mask;
    layout.addRow(tr("IPv4 address"), &ip);
    layout.addRow(tr("Gateway"), &gateway);
    layout.addRow(tr("Subnet mask"), &mask);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        for (auto *field : {&ip, &gateway, &mask})
        {
            const auto text = field->text().trimmed();
            const QHostAddress address(text);
            if (address.protocol() != QAbstractSocket::IPv4Protocol || address.toString() != text)
            {
                QMessageBox::warning(&dialog, tr("IPv4 settings"), tr("Enter each address as four decimal octets."));
                field->setFocus();
                return;
            }
        }
        const quint32 hostBits = ~QHostAddress(mask.text().trimmed()).toIPv4Address();
        if ((hostBits & (hostBits + 1u)) != 0)
        {
            QMessageBox::warning(&dialog, tr("IPv4 settings"), tr("The subnet mask must have contiguous bits."));
            mask.setFocus();
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted)
    {
        const bool accepted = m_interactor->setDeviceIp(id, ip.text().trimmed(), gateway.text().trimmed(), mask.text().trimmed());
        logMessage(accepted ? tr("Id %1: IPv4 settings accepted.").arg(id) : tr("Id %1: IPv4 change failed.").arg(id));
    }
}

void DeviceControlPanel::onResetDeviceNetworkSettings()
{
    const auto selected = currentDeviceId();
    bool ok = false;
    const QString input = QInputDialog::getText(this, tr("Reset network settings"), tr("Target device ID (decimal)"), QLineEdit::Normal,
                                                selected >= 0 ? QString::number(selected) : QString(), &ok);
    if (!ok)
        return;
    const auto id = input.trimmed().toUInt(&ok);
    if (!ok)
    {
        logMessage(tr("Enter a device ID in the range 0 to 4294967295."));
        return;
    }
    if (QMessageBox::question(this, tr("Reset network settings"), tr("Restore the factory network settings of device %1?").arg(id),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    m_interactor->resetDeviceNetworkSettings(id);
    logMessage(tr("Id %1: network reset requested. The device sends no acknowledgement.").arg(id));
}

void DeviceControlPanel::onReadConfigurationFile()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Check configuration file"), {}, tr("DigiScope configuration (*.dconf);;All files (*.*)"));
    if (path.isEmpty())
        return;
    const auto result = m_interactor->readConfigurationFile(path);
    const QString outcome = result.status == ConfigurationFileStatus::Applied ? tr("File is valid") : tr("File check failed");
    logMessage(tr("%1: %2. %3").arg(path, outcome, result.message));
}

void DeviceControlPanel::onLogFirmwareSettings()
{
    auto id = currentDeviceId();
    if (id < 0)
    {
        logMessage("No device selected");
        return;
    }

    if (!m_interactor->isDeviceConnected(id))
    {
        logMessage(QString("Id %1: Device not connected").arg(id));
        return;
    }

    auto schema = m_interactor->firmwareSettings(id).first;

    logMessage(QString("Id %1: Firmware Settings Schema:").arg(id));

    QJsonParseError error;
    auto doc = QJsonDocument::fromJson(schema.toUtf8(), &error);
    if (error.error == QJsonParseError::NoError)
    {
        logMessage(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)));
    }
    else
    {
        logMessage(schema);
    }
}

void DeviceControlPanel::onUploadSettings()
{
    auto id = currentDeviceId();
    if (id < 0)
    {
        logMessage("No device selected");
        return;
    }

    if (!m_interactor->isDeviceConnected(id))
    {
        logMessage(QString("Id %1: Device not connected").arg(id));
        return;
    }

    auto result = m_interactor->uploadSettings(id);
    logMessage(QString("Id %1: Settings upload %2").arg(id).arg(result ? "successful" : "failed"));
    if (result && !m_interactor->downloadSettings(id))
        logMessage(tr("Id %1: could not read settings back. Download settings before the next edit.").arg(id));
}

void DeviceControlPanel::onDownloadSettings()
{
    auto id = currentDeviceId();
    if (id < 0)
    {
        logMessage("No device selected");
        return;
    }

    if (!m_interactor->isDeviceConnected(id))
    {
        logMessage(QString("Id %1: Device not connected").arg(id));
        return;
    }

    auto result = m_interactor->downloadSettings(id);
    logMessage(QString("Id %1: Settings download %2").arg(id).arg(result ? "successful" : "failed"));
    if (result)
        emit settingsUpdated(id);
}

void DeviceControlPanel::onConfigDownloadToFile()
{
    QWidget *dlgParent = window();

    const int64_t id = currentDeviceId();
    if (id < 0)
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Select a device in the device list."));
        return;
    }
    if (!m_interactor->isDeviceConnected(id))
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Device is not connected. Connect the device first."));
        return;
    }
    if (!m_interactor->downloadSettings(id))
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Could not download settings from the device. Export to .dconf is not possible."));
        return;
    }

    QString path = QFileDialog::getSaveFileName(dlgParent, tr("Save configuration"), QString(), tr("DigiScope configuration (*.dconf);;All files (*.*)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".dconf"), Qt::CaseInsensitive))
        path += QStringLiteral(".dconf");

    if (!m_interactor->writeConfigurationFile(id, path))
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Failed to write the .dconf file. Check logs and device state."));
        return;
    }

    QMessageBox::information(dlgParent, tr("Configuration"), tr("Configuration exported to:\n%1").arg(path));
}

void DeviceControlPanel::onConfigUploadFromFile()
{
    QWidget *dlgParent = window();

    const int64_t id = currentDeviceId();
    if (id < 0)
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Select a device in the device list."));
        return;
    }
    if (!m_interactor->isDeviceConnected(id))
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Device is not connected. Connect the device first."));
        return;
    }

    const QString path = QFileDialog::getOpenFileName(dlgParent, tr("Open configuration"), QString(), tr("DigiScope configuration (*.dconf);;All files (*.*)"));
    if (path.isEmpty())
        return;

    if (!m_interactor->downloadSettings(id))
    {
        QMessageBox::warning(dlgParent, tr("Configuration"), tr("Could not download current settings from the device. Apply may be unreliable."));
    }

    const digi::ConfigurationFileResult result = m_interactor->applyConfigurationFile(id, path);
    if (result.status == digi::ConfigurationFileStatus::Applied)
    {
        QMessageBox::information(dlgParent, tr("Configuration"), tr("Configuration applied successfully."));
        emit settingsUpdated(id);
        return;
    }

    QMessageBox::warning(dlgParent, tr("Configuration"), tr("Could not apply configuration.\n%1").arg(result.message));
}
