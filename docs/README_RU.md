# Документация API DigitizerInteractor

Класс DigitizerInteractor — высокоуровневый слой абстракции для управления настройками прошивки (FW) 
подключенных устройств в **иерархическом** (устройство -> тип FW -> параметр -> значение) и **потокобезопасном** 
режиме. Служит промежуточным звеном между пользовательским интерфейсом приложения и низкоуровневой системой 
управления устройствами (DeviceManagerBase, NetworkWorker).

[English version](README_ENG.md) · [Публичный заголовок C++](../digitizer-api/win64/Release/include/digitizer-wrapper/digitizerinteractor.h)

## Зависимости и настройка проекта

### Сборка и запуск примера

Для команд ниже нужны компилятор с поддержкой C++23, CMake 3.25 или новее и Ninja. Графический пример использует модули Qt 6.4.x Core, Gui, Widgets, Network, Concurrent, StateMachine и Charts. Для тестов также нужен Qt Test. Подберите Qt и комплект gRPC/Protobuf для своей платформы и конфигурации сборки. Версия gRPC в поставляемом комплекте для Windows — 1.68.0. [Настройка проекта](../CMakeLists.txt) · [Сборка приложения](../src/example/CMakeLists.txt)

Выполняйте команды из корня репозитория. Укажите в `QTDIR` каталог установки Qt. На Windows используйте Developer PowerShell с окружением MSVC x64. Команды предполагают, что зависимости Windows находятся в `libs/grpc/release`.

```powershell
$deps = (Resolve-Path .\libs).Path
$env:PATH = "$env:QTDIR\bin;$env:PATH"
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$env:QTDIR;$deps/grpc/release"
cmake --build build-release
ctest --test-dir build-release --output-on-failure
.\build-release\src\example\digitizer-example.exe
```

На Linux укажите в `DEPS` каталог с нативными зависимостями `grpc/release` и `grpc/debug`, а в `QTDIR` — каталог соответствующей сборки Qt для Linux. Приложение запускается в графическом сеансе.

```bash
export LD_LIBRARY_PATH="${QTDIR}/lib:${DEPS}/grpc/release/lib${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  "-DCMAKE_PREFIX_PATH=${QTDIR};${DEPS}/grpc/release" \
  "-DDIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT=${DEPS}"
cmake --build build-release
ctest --test-dir build-release --output-on-failure
./build-release/src/example/digitizer-example
```

Для Debug используйте отдельный каталог `build-debug`, параметр `-DCMAKE_BUILD_TYPE=Debug` и соответствующие зависимости, включая `grpc/debug`. Для многоконфигурационного генератора также передайте ту же конфигурацию в `cmake --build ... --config Debug` и `ctest ... -C Debug`. Проект выбирает SDK по `CMAKE_BUILD_TYPE` на этапе конфигурации. По умолчанию запускаются `config_file_test`, `zero_column_test` и `dependency_test`. Тесты с физическим прибором включаются отдельно через `DIGITIZER_API_EXAMPLES_ENABLE_HARDWARE_TESTS=ON`. [Цели тестирования](../tests/CMakeLists.txt)

### Подключение SDK к другой цели CMake

| Параметр | Windows x64 | Linux x86-64 |
| --- | --- | --- |
| `DIGITIZER_API_EXAMPLES_API_ROOT` по умолчанию | `digitizer-api/win64` | `digitizer-api/linux` |
| `digiscope-api_DIR` относительно этого корня | `<config>/lib/cmake` | `<config>/share` |
| Заголовки и архивы библиотек относительно корня | `<config>/include`, `<config>/lib` | `<config>/include`, `<config>/lib` |

В `DIGITIZER_API_EXAMPLES_API_ROOT` укажите каталог платформы, содержащий *оба* подкаталога конфигураций. `DIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT` указывает на отдельный корень сторонних зависимостей. Для своего приложения подключите Qt, absl, utf8_range, Protobuf, gRPC и цель `valijson` по образцу корневого CMakeLists.txt. После `find_package(digiscope-api CONFIG REQUIRED)` подключите библиотеки и путь поиска заголовков пакетов для обеих платформ.

Для использования DigitizerInteractor в вашем проекте необходимо:

1. **Подключить библиотеки через CMake:**
   ```cmake
   target_link_libraries(${PROJECT_NAME}
       PRIVATE
       digiscope-api::digitizer-wrapper
       digiscope-api::event-packet
   )
   ```

2. **Добавить путь поиска заголовков event-packet для Windows и Linux:**
   ```cmake
   target_include_directories(${PROJECT_NAME} PRIVATE
       "${DIGITIZER_API_EXAMPLES_API_ROOT}/${CMAKE_BUILD_TYPE}/include/event-packet/frameparse"
   )
   ```

3. **Включить необходимые заголовочные файлы:**
   ```cpp
   #include "digitizerinteractor.h"
   #include "frameparse/packetwrappers/eventdata.h"  // Для работы с данными событий
   ```

## Обзор архитектуры

```mermaid
graph LR
    UserTask<-->|QVariant|DigitizerInteractor1["Экземпляр<br>DigitizerInteractor<br>(поток UserTask)"]
    UI<-->|QVariant|DigitizerInteractor2["Экземпляр<br>DigitizerInteractor<br>(поток UI)"]
    DigitizerInteractor1<-->|DeviceManagerBase API|DeviceManagerBase["DeviceManagerBase<br>(поток диспетчера устройств)"]
    DigitizerInteractor2<-->|DeviceManagerBase API|DeviceManagerBase["DeviceManagerBase<br>(поток диспетчера устройств)"]
    DeviceManagerBase<-->|NetworkWorker API|NetworkWorker["NetworkWorker<br>(сетевой поток)"]
    NetworkWorker<-->|Сетевой протокол|PhysicalDevice
    subgraph "Фоновая инфраструктура" 
        DeviceManagerBase
        NetworkWorker
    end
```

## Основной рабочий процесс

Эта блок-схема иллюстрирует полный процесс конфигурации настроек прошивки целевого устройства 
с использованием API DigitizerInteractor. Последовательность включает обнаружение устройств, выбор параметров, 
изменение значений и синхронизацию с физическим устройством.

```mermaid
graph TB
    creat["<b>1</b>. Инициализация экземпляра DigitizerInteractor для взаимодействия с настройками прошивки устройства"]-->discovery["<b>2</b>. Настройка callback для автоматического обнаружения устройств"]
    discovery-->select["<b>3</b>. Выбор конкретного устройства по его уникальному идентификатору ID"]
    select-->connect["<b>4</b>. Установка канала связи с выбранным устройством ID (подключение к устройству)"]
    connect-->download["downloadSettings(id)"]
    download-->getFWTypes["<b>5</b>. Получение списка поддерживаемых типов прошивки (FWtype) для устройства ID"]
    getFWTypes-->selectFWTypes["<b>6</b>. Выбор конкретного типа прошивки (FWtype) для конфигурации устройства ID"] 
    selectFWTypes-->getSettings["<b>7</b>. Получение всех имен настраиваемых параметров для выбранного FWtype и устройства ID"]
    getSettings-->selectSettings["<b>8</b>. Выбор конкретного параметра (SettingName) для изменения для выбранного FWtype и устройства ID"]
    selectSettings-->getChannel["<b>9</b>. Получение количества доступных каналов для выбранного FWtype и устройства ID"]
    getChannel-->setChannel["<b>10</b>. Выбор целевого канала для конфигурации для выбранного FWtype и устройства ID"]
    setChannel-->getValue["<b>11</b>. Чтение текущего значения выбранного SettingName для выбранного FWtype, канала и устройства ID"]  
    getValue-->setValue["<b>12</b>. Изменение (при необходимости) значения параметра выбранного SettingName для выбранного FWtype, канала и устройства ID"]
    setValue-->push["<b>13</b>. Применение всех ожидающих изменений к физическому устройству ID"]
    push-->fetch["<b>14</b>. Проверка обновленных настроек путем чтения текущей конфигурации устройства ID"]
```

## 1. Обнаружение устройств

Класс DigitizerInteractor обеспечивает автоматическое обнаружение устройств через фоновую инфраструктуру, 
включающую DeviceManagerBase и NetworkWorker.

### 1.1 Процесс обнаружения устройств

Процесс обнаружения устройств выполняется в отдельных потоках, не блокируя основной поток приложения.

**Инициализация DigitizerInteractor:** При создании первого экземпляра запускается поток DeviceManagerBase, а
DeviceManagerBase инициализирует NetworkWorker в отдельном потоке, который обрабатывает низкоуровневую сетевую связь.

**Роль NetworkWorker:**
- Прослушивает UDP broadcast сообщения от устройств на порту UDP 27480.
- Парсит входящие сообщения для извлечения параметров устройства (IP, тип устройства, версия прошивки и т.д.).

**Регистрация устройств:** NetworkWorker передает декодированные данные в DeviceManagerBase.
DeviceManagerBase динамически создает объект Device и добавляет его в список управляемых устройств.
При обнаружении нового устройства генерируется сигнал `deviceDiscovered`, который вызывает зарегистрированный callback.

### 1.2 Автоматическое обнаружение устройств с использованием callback

Вместо ручного опроса устройств, приложения должны использовать метод **setDeviceDiscoveryCallback** для 
получения уведомлений при автоматическом обнаружении устройств.

**void setDeviceDiscoveryCallback(std::function<void(int64_t deviceId)> callback)**
- Устанавливает функцию callback, которая вызывается при обнаружении нового устройства.
- Callback вызывается из потока менеджера устройств.
- Callback получает ID устройства вновь обнаруженного устройства.
- Установка `nullptr` отключает callback.

### Поток выполнения и время жизни обработчиков

Обработчики обнаружения, диагностики, телеметрии и измерений вызываются в потоке диспетчера устройств. Ряд методов интерактора, в том числе `devices()`, помещает работу в очередь этого же потока и ждёт результата. Прямой вызов такого метода из обработчика может привести к взаимной блокировке. Скопируйте нужные аргументы и поставьте задачу в очередь `QObject`, принадлежащего потоку приложения. Объект-получатель должен существовать, пока обработчики могут ему отправлять задачи. Таймер без объекта-контекста сам по себе не переносит вызов в поток GUI.

Подписка на диагностику принадлежит конкретному экземпляру интерактора. Она охватывает все ID и начинает действовать со следующего изменения. Для начального состояния отдельно запросите снимок. Для обнаружения, пользовательской телеметрии, одиночных событий и пакетов событий диспетчер хранит по одному общему обработчику на вид уведомления. Повторная регистрация заменяет предыдущий обработчик того же вида. Для отписки передайте `nullptr` в соответствующий метод. При закрытии приложения сохраняйте объект-получатель до снятия подписок и завершения работы интерактора. В примере один интерактор принадлежит главному окну. [Панель устройств](../src/example/devicecontrolpanel.cpp) · [Главное окно](../src/example/mainwindow.cpp)

Фрагменты с обработчиками ниже выполняются в методах `QObject`, принадлежащего потоку приложения. В этих фрагментах `interactor` — поле этого объекта, которое существует до снятия обработчиков. Создайте interactor после `QCoreApplication` или `QApplication` и запустите цикл событий Qt.

Пример использования:
```cpp
interactor.setDeviceDiscoveryCallback([this](int64_t deviceId) {
    QTimer::singleShot(0, this, [this, deviceId]() {
        qDebug() << "Обнаружено устройство: " << deviceId;
        
        auto devices = interactor.devices();
        qDebug() << "Всего устройств: " << devices.size();
        
        for (auto it = devices.begin(); it != devices.end(); ++it) {
            qDebug() << "ID устройства: " << it.key();
            qDebug() << "Информация об устройстве: " << it.value();
        }
    });
});
```

### 1.3 Доступ к информации об устройствах

**QMap<int64_t, QList<QString>> devices() const**
- Возвращает полный снимок текущих зарегистрированных устройств.
- Возвращаемая карта содержит:
  - **Ключи**: Уникальный 64-битный целочисленный идентификатор
  - **Значения**: Соответствующие параметры устройства в виде списков строк
- Порядок элементов списка строк соответствует столбцам **deviceHeaderLabels()**.

**QList<QString> deviceHeaderLabels() const**
- Предоставляет заголовки столбцов для таблицы информации об устройствах.
- Возвращает список читаемых заголовков столбцов в порядке отображения.
- Порядок столбцов: "Name", "Id", "State", "Serial number", "Description"

Пример использования:
```cpp
digi::DigitizerInteractor interactor;

auto headerLabels = interactor.deviceHeaderLabels();
qDebug() << "Столбцы таблицы устройств: " << headerLabels;

auto detectedDevices = interactor.devices();
for (auto it = detectedDevices.begin(); it != detectedDevices.end(); ++it) {
    int64_t deviceId = it.key();
    const auto &deviceInfo = it.value();
    
    qDebug() << "ID устройства: " << deviceId;
    for (int i = 0; i < deviceInfo.size() && i < headerLabels.size(); ++i) {
        qDebug() << "  " << headerLabels[i] << ": " << deviceInfo[i];
    }
}
```

## 2. Управление подключением устройств

Управление подключением устройств выполняется с использованием следующих методов:

**bool connectDevice(int64_t id)**
- Устанавливает подключение к устройству, указанному по его уникальному id.
- После подключения вызовите `downloadSettings(id)` и проверьте результат перед обращением к настройкам прошивки.
- Возвращает `true` при успехе, `false` при неудаче.

**bool disconnectDevice(int64_t id)**
- Завершает подключение к устройству.
- Полезно для освобождения ресурсов или при переключении устройств.
- Возвращает `true` при успехе, `false` при неудаче.

**bool isDeviceConnected(int64_t id) const**
- Проверяет статус подключения конкретного устройства.
- Возвращает `true` если подключено, `false` если отключено.

Пример использования:
```cpp
interactor.setDeviceDiscoveryCallback([this](int64_t deviceId) {
    QTimer::singleShot(0, this, [this, deviceId]() {
        if (interactor.connectDevice(deviceId)) {
            qDebug() << "Устройство успешно подключено!";
            qDebug() << "Каналы: " << interactor.getDeviceChannels(deviceId);
        }
    });
});
```

### 2.1 Диагностика устройства и пользовательская телеметрия

Вызовите `deviceDiagnostics(id)`, чтобы получить текущий снимок `DeviceDiagnostics`. Поля структуры — `connection`, `errorCode` (ноль при отсутствии ошибки) и `errorText`. В колонке `State` таблицы отображаются только `Connected` и `Disconnected`.

| `DeviceConnectionState` | Значение |
| --- | --- |
| `Unknown` | Устройство неизвестно или удалено из списка |
| `Disconnected` | Устройство известно, соединение отсутствует |
| `Connected` | Соединение установлено и работает штатно |
| `Unstable` | Временные сбои связи, соединение может восстановиться |
| `Lost` | Установленное соединение неожиданно потеряно |

```cpp
#include "digitizerinteractor.h"
#include "frameparse/packetwrappers/eventdata.h"

#include <QDebug>
#include <QMetaObject>

void observeDevice(digi::DigitizerInteractor &api, QObject &receiver)
{
    api.setDeviceDiscoveryCallback([&receiver](int64_t id) {
        QMetaObject::invokeMethod(&receiver, [id] { qInfo() << "Discovered" << id; }, Qt::QueuedConnection);
    });
    api.setDeviceDiagnosticsCallback([&receiver](int64_t id, const digi::DeviceDiagnostics &status) {
        QMetaObject::invokeMethod(&receiver, [id, status] {
            qInfo() << id << static_cast<int>(status.connection) << status.errorCode << status.errorText;
        }, Qt::QueuedConnection);
    });
    api.setTelemetryCallback([&receiver](int64_t id, const QJsonDocument &user) {
        QMetaObject::invokeMethod(&receiver, [id, user] {
            qInfo().noquote() << id << user.toJson(QJsonDocument::Compact);
        }, Qt::QueuedConnection);
    });
}
```

Обработчик `setTelemetryCallback` получает ID устройства и `QJsonDocument` с массивом `user` из телеметрии. В приложении **Device → Show diagnostics** показывает текущий снимок, изменения диагностики попадают в журнал автоматически, а **Log → Show user telemetry** включает и выключает подписку на телеметрию.

### Настройка и восстановление IPv4

| Команда приложения | Вызов C++ и результат |
| --- | --- |
| **Device → Change IPv4 settings…** | `setDeviceIp(id, ip4, gateway, subnetMask)` требует подключения. Передайте адрес, шлюз и маску тремя строками IPv4 в точечно-десятичной записи. Проверьте возвращённое значение `bool`. Шлюз и маска поддерживаются начиная с протокола 1.8.1. |
| **Device → Reset network settings by ID…** | `resetDeviceNetworkSettings(uint32_t deviceId)` ставит в очередь широковещательный запрос UDP на порт 27552 для сброса сетевых настроек конкретного прибора к заводским. Введите десятичный беззнаковый 32-битный ID и подтвердите сброс. Прибор может отсутствовать в списке обнаруженных. Метод возвращает `void`, подтверждение от прибора протоколом не предусмотрено. |

## 3. Callback для данных событий

DigitizerInteractor предоставляет механизмы callback для получения данных измерений от устройств в реальном времени.

Поставляемая обёртка включает пакетную доставку. Метод `setDataBatchCallback` принимает обработчик для `QVector<network::EventData>`. Метод `setDataEventCallback` обслуживает режим одиночных событий. Регистрация одиночного обработчика сама по себе не переключает режим доставки. GUI регистрирует оба обработчика, пишет в журнал каждый маркер `MeasurementStart` с ID прибора и RTC, а график и таблицу обновляет по последним полученным данным по таймеру 300 мс. Для сбора всех данных обрабатывайте каждый элемент пакета. [Обработка измерений](../src/example/mainwindow.cpp) · [Данные для графика](../src/example/dataworker.cpp)

Данные событий (`network::EventData`) содержат два типа пакетов:
- **infoPacket** — информационные пакеты событий (PSD, PHA, Spectrum)
- **waveformPacket** — пакеты с данными формы сигнала (Waveform)

### Доступные типы пакетов событий (EventPacketType)

**Info пакеты:**
- `EventPacketType::PsdEventInfo` (1) — информация о PSD событии
- `EventPacketType::PhaEventInfo` (3) — информация о PHA событии
- `EventPacketType::DeviceSpectrum16` (8) — спектр канала 16-bit
- `EventPacketType::DeviceSpectrum32` (9) — спектр канала 32-bit
- `EventPacketType::PsdEventInfoV2` (10) — расширенные данные события PSD
- `EventPacketType::ReducedEventInfoPSD` (11), `EventPacketType::ReducedEventInfoPHA` (12) — сокращённые события PSD и PHA
- `EventPacketType::MeasurementStart` (14) — метка старта с идентификатором устройства и RTC

**Waveform пакеты:**
- `EventPacketType::InterleavedWaveform` (0) — перемешанная форма сигнала
- `EventPacketType::PsdWaveform` (2) — форма сигнала PSD
- `EventPacketType::PhaWaveform` (4) — форма сигнала PHA
- `EventPacketType::SplitUpWaveform` (7) — разделенная форма сигнала

В перечислении также есть `Detectron2DData` (5), `DetectronStatisticData` (6), `Telemetry` (13) и признак недействительного типа `InvalidEventInfo` (255). Для получения декодированной пользовательской телеметрии используйте `setTelemetryCallback`. [Типы пакетов](../digitizer-api/win64/Release/include/event-packet/frameparse/packets/eventpackettype.h)

### 3.1 Callback для одиночных событий

**void setDataEventCallback(std::function<void(const network::EventData &)> callback)**
- Устанавливает функцию callback для получения одиночных пакетов данных событий.
- Callback вызывается из потока менеджера устройств.
- Проверяйте `infoPacket` и `waveformPacket` по отдельности. Каждый из указателей может быть пустым.
- Установка `nullptr` отключает callback.

Пример использования с обработкой различных типов пакетов:
```cpp
interactor.setDataEventCallback([this](const network::EventData &eventData) {
    QTimer::singleShot(0, this, [this, eventData]() {
        // Обработка info пакетов
        if (eventData.infoPacket) {
            auto packetType = eventData.infoPacket->type();
            
            switch (packetType) {
                case network::EventPacketType::PsdEventInfo: {
                    auto psdPacket = qobject_cast<network::PsdEventPacket *>(
                        eventData.infoPacket.get());
                    if (psdPacket) {
                        qDebug() << "PSD событие - QShort: " << psdPacket->m_qShort;
                        qDebug() << "PSD событие - QLong: " << psdPacket->m_qLong;
                        qDebug() << "PSD событие - PSD значение: " << psdPacket->m_psdValue;
                        qDebug() << "PSD событие - Baseline: " << psdPacket->m_baseline;
                        qDebug() << "PSD событие - Height: " << psdPacket->m_height;
                        qDebug() << "PSD событие - Event Counter: " << psdPacket->m_eventCounter;
                    }
                    break;
                }
                
                case network::EventPacketType::PhaEventInfo: {
                    auto phaPacket = qobject_cast<network::PhaEventPacket *>(
                        eventData.infoPacket.get());
                    if (phaPacket) {
                        qDebug() << "PHA событие - Trap Baseline: " << phaPacket->m_trapBaseline;
                        qDebug() << "PHA событие - Trap Height Mean: " << phaPacket->m_trapHeightMean;
                        qDebug() << "PHA событие - Trap Height Max: " << phaPacket->m_trapHeightMax;
                        qDebug() << "PHA событие - Event Counter: " << phaPacket->m_eventCounter;
                        qDebug() << "PHA событие - RC Cr2 Y1: " << phaPacket->m_rcCr2Y1;
                        qDebug() << "PHA событие - RC Cr2 Y2: " << phaPacket->m_rcCr2Y2;
                    }
                    break;
                }
                
                case network::EventPacketType::DeviceSpectrum16:
                case network::EventPacketType::DeviceSpectrum32: {
                    auto spectrumPacket = qobject_cast<network::SpectrumEventPacket *>(
                        eventData.infoPacket.get());
                    if (spectrumPacket) {
                        qDebug() << "Spectrum событие - Тип: " 
                                 << (packetType == network::EventPacketType::DeviceSpectrum16
                                     ? "16-bit" : "32-bit");
                        qDebug() << "Spectrum событие - Размер массива: " << spectrumPacket->m_spectrum.size();
                        qDebug() << "Spectrum событие - Spectrum Type: " 
                                 << static_cast<int>(spectrumPacket->m_spectrumType);
                        if (!spectrumPacket->m_spectrum.empty()) {
                            qDebug() << "Spectrum событие - Первое значение: " << spectrumPacket->m_spectrum[0];
                            qDebug() << "Spectrum событие - Последнее значение: " 
                                     << spectrumPacket->m_spectrum.back();
                        }
                    }
                    break;
                }
                
                case network::EventPacketType::MeasurementStart:
                    qDebug() << "MeasurementStart" << eventData.infoPacket->header().deviceId
                             << eventData.infoPacket->header().rtc;
                    break;

                default:
                    qDebug() << "Неизвестный тип info пакета: " << static_cast<int>(packetType);
                    break;
            }
        }
        
        // Обработка waveform пакетов
        if (eventData.waveformPacket) {
            auto waveformPacket = qobject_cast<network::WaveformEventPacket *>(
                eventData.waveformPacket.get());
            if (waveformPacket) {
                auto packetType = waveformPacket->type();
                
                switch (packetType) {
                    case network::EventPacketType::PhaWaveform:
                        qDebug() << "PHA Waveform - Точек данных: " << waveformPacket->m_waveform.size();
                        qDebug() << "PHA Waveform - Decimation Factor: " << waveformPacket->m_decimationFactor;
                        if (!waveformPacket->m_waveform.empty()) {
                            qDebug() << "PHA Waveform - Первое значение: " << waveformPacket->m_waveform[0];
                            qDebug() << "PHA Waveform - Последнее значение: " << waveformPacket->m_waveform.back();
                        }
                        break;
                        
                    case network::EventPacketType::PsdWaveform:
                        qDebug() << "PSD Waveform - Точек данных: " << waveformPacket->m_waveform.size();
                        qDebug() << "PSD Waveform - Decimation Factor: " << waveformPacket->m_decimationFactor;
                        if (!waveformPacket->m_waveform.empty()) {
                            qDebug() << "PSD Waveform - Первое значение: " << waveformPacket->m_waveform[0];
                            qDebug() << "PSD Waveform - Последнее значение: " << waveformPacket->m_waveform.back();
                        }
                        break;
                        
                    case network::EventPacketType::InterleavedWaveform:
                        qDebug() << "Interleaved Waveform - Точек данных: " << waveformPacket->m_waveform.size();
                        qDebug() << "Interleaved Waveform - Decimation Factor: " << waveformPacket->m_decimationFactor;
                        break;
                        
                    case network::EventPacketType::SplitUpWaveform:
                        qDebug() << "Split Up Waveform - Точек данных: " << waveformPacket->m_waveform.size();
                        qDebug() << "Split Up Waveform - Decimation Factor: " << waveformPacket->m_decimationFactor;
                        break;
                        
                    default:
                        qDebug() << "Неизвестный тип waveform пакета: " << static_cast<int>(packetType);
                        break;
                }
            }
        }
    });
});
```

### 3.2 Callback для батчей событий

**void setDataBatchCallback(std::function<void(const QVector<network::EventData> &batch)> callback)**
- Устанавливает функцию callback для получения батчей данных событий.
- Callback вызывается из потока менеджера устройств.
- Батч содержит несколько пакетов данных событий, обработанных вместе.
- Установка `nullptr` отключает callback.

Пример использования:
```cpp
interactor.setDataBatchCallback([this](const QVector<network::EventData> &batch) {
    QTimer::singleShot(0, this, [this, batch]() {
        qDebug() << "Получен батч из " << batch.size() << " событий";
        
        for (const auto &eventData : batch) {
            if (eventData.infoPacket) {
                qDebug() << "Обработка типа пакета события: " 
                         << static_cast<int>(eventData.infoPacket->type());
            }
        }
    });
});
```

## 4. Передача настроек

Настройки передаются с использованием двух структур в формате JSON. Первая структура содержит 
метаданные прошивки, а вторая структура содержит значения параметров прошивки.

### 4.1 Загрузка настроек

**bool downloadSettings(int64_t id)**
- Получает текущую конфигурацию с указанного устройства с id (уникальный 64-битный идентификатор устройства).
- Сохраняет настройки локально для доступа/изменения.
- Возвращает `true` при успешном получении, `false` при неудаче (таймаут/ошибка связи).
- **Примечание:** Устройство должно быть подключено перед загрузкой настроек.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.connectDevice(deviceId)) {
    if (interactor.downloadSettings(deviceId)) {
        auto settings = interactor.fwSettingList(deviceId, digi::FWType::PHA);
        qDebug() << "Настройки загружены. Доступные настройки: " << settings;
    } else {
        qWarning() << "Загрузка настроек не удалась!";
    }
}
```

### 4.2 Выгрузка настроек

**bool uploadSettings(int64_t id)**
- Отправляет измененные настройки из приложения обратно на физическое устройство.
- Операция выполняется в следующем порядке:
  1. Проверяет статус подключения целевого устройства;
  2. Упаковывает измененные настройки из локального кэша в формат протокола устройства в JSON;
  3. Проверяет и отправляет каждую изменённую секцию отдельно;
  4. Ожидание подтверждения с таймаутом;
  5. Возвращает `true`, если все изменённые секции подтверждены или изменений не было. При ошибке часть секций уже может быть применена.
- **Примечание:** Устройство должно быть подключено перед выгрузкой настроек.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.connectDevice(deviceId)) {
    if (interactor.downloadSettings(deviceId)) {
        const bool changed = interactor.setSetting(deviceId, digi::FWType::PHA, "Threshold", 1, 250);
        
        if (!changed || !interactor.uploadSettings(deviceId)) {
            qWarning() << "Выгрузка настроек не удалась!";
        } else {
            qDebug() << "Настройки успешно выгружены!";
        }
    }
}
```

### 4.3 Получение настроек прошивки

**std::pair<QString, QString> firmwareSettings(const int64_t &id) const**
- Получает конфигурацию прошивки в формате протокола устройства в JSON для указанного устройства из локального кэша.
- Возвращает `std::pair<QString, QString>`, где:
  - **first**: JSON строка, содержащая метаданные прошивки (версия, параметры и т.д.);
  - **second**: JSON со значениями, полученными от устройства при последнем чтении. Локальные правки через `setSetting()` хранятся в модели.
- Если устройство с id не найдено, оба значения пустые.
- **Примечание:** Настройки должны быть сначала загружены с помощью `downloadSettings()`.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.downloadSettings(deviceId)) {
    const auto& [jsonMetadata, jsonValues] = interactor.firmwareSettings(deviceId);
    
    qDebug() << "Сырые метаданные:\n" << jsonMetadata;
    qDebug() << "Сырые значения:\n" << jsonValues;
    
    QJsonParseError error;
    auto metadataDoc = QJsonDocument::fromJson(jsonMetadata.toUtf8(), &error);
    if (error.error == QJsonParseError::NoError) {
        qDebug() << "Распарсенные метаданные:\n" << metadataDoc.toJson(QJsonDocument::Indented);
    }
}
```

### 4.4 Конфигурационные файлы (`.dconf`)

Digitizer API поддерживает экспорт/чтение/применение конфигураций в формате `.dconf`.

В приложении `digitizer-example` на панели устройств в строке меню сразу после **Device** доступны **Configuration → Download configuration (.dconf)…** (экспорт, `writeConfigurationFile`) и **Configuration → Upload configuration (.dconf)…** (применение, `applyConfigurationFile`) для выбранного устройства.

Команда **Configuration → Check configuration file…** позволяет проверить читаемость файла до выбора устройства. При экспорте приложение сначала запрашивает актуальные настройки у прибора.

#### Методы API

- `bool writeConfigurationFile(int64_t id, const QString &path) const`
  - Экспортирует текущую закэшированную схему и настройки устройства в `.dconf`.
  - Возвращает `false`, если устройство/настройки недоступны или не удалось записать файл.

- `ConfigurationFileResult readConfigurationFile(const QString &path) const`
  - Проверяет доступность и бинарный формат `.dconf` без применения к устройству.
  - Возвращает только статус операции + сообщение.
  - Правило безопасности: payload schema/settings пользователю API не выдаётся.

- `ConfigurationFileResult applyConfigurationFile(int64_t id, const QString &path)`
  - Проверяет совместимость и отправляет настройки выбранному подключённому устройству.
  - Проверка выполняется относительно:
    - активной схемы целевого устройства,
    - схемы, записанной внутри `.dconf`,
    - инициализированных секций моделей в wrapper.

#### Статусы (`ConfigurationFileStatus`)

Структура `ConfigurationFileResult` содержит `status` и `message`. При **чтении** статус `Applied` означает, что файл успешно прочитан. При **применении** он означает, что проверка прошла и команда передана на отправку. Чтобы проверить результат на приборе, повторно запросите настройки.

| `ConfigurationFileStatus` | Значение |
| --- | --- |
| `FileOpenError` | Не удалось открыть файл |
| `FileFormatInvalid` | Ошибка формата файла |
| `SchemaNotInitialized` | Модели устройства или активная схема недоступны |
| `SettingsSchemaMismatch` | Значения из файла несовместимы со схемами или инициализированными моделями |
| `DeviceNotReady` | Нужное устройство или диспетчер недоступны |
| `Applied` | Операция завершилась успешно в указанном выше смысле |

#### Пример: экспорт текущей конфигурации в `.dconf`

```cpp
digi::DigitizerInteractor interactor;
const int64_t deviceId = 123456789;
const QString filePath = "C:/configs/device_123456789.dconf";

if (interactor.connectDevice(deviceId) && interactor.downloadSettings(deviceId)) {
    if (!interactor.writeConfigurationFile(deviceId, filePath)) {
        qWarning() << "Не удалось экспортировать .dconf";
    } else {
        qDebug() << "Конфигурация экспортирована в:" << filePath;
    }
}
```

#### Пример: проверка `.dconf` (без применения)

```cpp
digi::DigitizerInteractor interactor;
const QString filePath = "C:/configs/device_123456789.dconf";

const auto result = interactor.readConfigurationFile(filePath);
if (result.status != digi::ConfigurationFileStatus::Applied) {
    qWarning() << "Проверка не пройдена:" << result.message;
} else {
    qDebug() << ".dconf файл корректен и доступен для чтения";
}
```

#### Пример: применение `.dconf` к устройству

```cpp
digi::DigitizerInteractor interactor;
const int64_t deviceId = 123456789;
const QString filePath = "C:/configs/foreign_device_config.dconf";

if (interactor.connectDevice(deviceId) && interactor.downloadSettings(deviceId)) {
    const auto applyResult = interactor.applyConfigurationFile(deviceId, filePath);
    switch (applyResult.status) {
    case digi::ConfigurationFileStatus::Applied:
        qDebug() << "Конфигурация отправлена устройству";
        break;
    case digi::ConfigurationFileStatus::SettingsSchemaMismatch:
        qWarning() << "Конфигурация несовместима с текущей схемой/моделями устройства";
        break;
    default:
        qWarning() << "Применение не выполнено:" << applyResult.message;
        break;
    }
}
```

## 5. Управление настройками

API управления настройками включает методы обнаружения параметров и доступа к параметрам.

### 5.1 Методы обнаружения

**std::vector<FWType> fwTypeList(const int64_t &id) const**
- Возвращает список типов прошивки (FWType), доступных для устройства с указанным ID.
- Возвращает пустой вектор, если устройство не найдено или не подключено.
- Возможные значения: `FWType::Device`, `FWType::PHA`, `FWType::PSD`, `FWType::WAVEFORM`, `FWType::Spectrum`.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId) && interactor.downloadSettings(deviceId)) {
    auto fwTypes = interactor.fwTypeList(deviceId);
    
    for (const auto& fwType : fwTypes) {
        qDebug() << "Тип прошивки: " << interactor.fwType2Name(fwType);
    }
}
```

**QStringList fwTypeNameList(const int64_t &id) const**
- Возвращает читаемые имена поддерживаемых типов прошивки, доступных для устройства с указанным ID.
- Возвращает пустой список, если устройство не найдено или не подключено.
- Имена секций задаёт схема устройства. Помимо `Device`, `PHA`, `PSD`, `WAVEFORM` и `Spectrum`, прошивка может объявить собственные секции. Передавайте их имена в строковые перегрузки `fwSettingList`, `getSetting` и `setSetting`.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId) && interactor.downloadSettings(deviceId)) {
    auto typeNames = interactor.fwTypeNameList(deviceId);
    qDebug() << "Доступные типы прошивки: " << typeNames.join(", ");
}
```

**QStringList fwSettingList(const int64_t &id, const FWType &fwType) const**
**QStringList fwSettingList(const int64_t &id, const QString &fwTypeName) const**
- Получает имена параметров настроек для конкретного типа прошивки.
- Возвращает пустой список, если устройство не найдено, не подключено или настройки не загружены.
- **Примечание:** Настройки должны быть сначала загружены с помощью `downloadSettings()`.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId)) {
    if (interactor.downloadSettings(deviceId)) {
        auto deviceSettings = interactor.fwSettingList(deviceId, digi::FWType::Device);
        auto phaSettings = interactor.fwSettingList(deviceId, "PHA");
        
        qDebug() << "Количество настроек устройства: " << deviceSettings.size();
        for (int i = 0; i < deviceSettings.size(); ++i) {
            qDebug() << (i + 1) << ". " << deviceSettings[i];
        }
        
        qDebug() << "Количество настроек PHA: " << phaSettings.size();
        for (int i = 0; i < phaSettings.size(); ++i) {
            qDebug() << (i + 1) << ". " << phaSettings[i];
        }
    }
}
```

### 5.2 Методы доступа к параметрам

---

## ⚠️ ВАЖНО: Локальные изменения настроек

**Методы `getSetting()` и `setSetting()` работают только с локальной моделью данных API и НЕ применяют изменения на физическом устройстве напрямую.**

- **`getSetting()`** — читает значения из локального кэша настроек
- **`setSetting()`** — изменяет значения только в локальной модели данных
- **Для реального применения изменений на устройстве необходимо вызвать `uploadSettings()`**

Изменения, внесенные через `setSetting()`, остаются в памяти приложения до вызова `uploadSettings()`, который отправляет все накопленные изменения на физическое устройство.

---

**QVariant getSetting(const int64_t &id, const FWType &fwType, const QString &name, const int &column) const**
**QVariant getSetting(const int64_t &id, const QString &fwTypeName, const QString &name, const int &column) const**
- Получает значения настроек прошивки с интерпретацией столбцов, зависящей от типа.
- **Параметры:**
  - `id (int64_t)`: Уникальный идентификатор целевого устройства.
  - `fwType (FWType)`: Тип/перечисление прошивки (Device, PHA, PSD, WAVEFORM, Spectrum).
  - `fwTypeName (QString)`: Читаемое имя типа прошивки ("Device", "PHA", "PSD", "WAVEFORM", "Spectrum").
  - `name (QString)`: Имя настройки для получения (чувствительно к регистру).
  - `column (int)`: Номер канала/индекс данных для получения. fwType определяет семантику столбца:
    - **FWType::Device: column 1**: Текущее значение настройки устройства
    - **FWType::PHA/PSD/WAVEFORM/Spectrum:**
      - `column 0`: Общее значение по умолчанию. При записи обновляются каналы, для которых модель принимает это значение.
      - `column 1-N`: Значения для конкретного канала (где N = количество каналов устройства)
    - **Примечание:** В контексте API параметр `column` интерпретируется как номер канала. Для типов прошивки, отличных от Device, column 0 соответствует значению по умолчанию, а column 1-N соответствуют конкретным каналам устройства.
- Возвращает `QVariant`, содержащий запрошенное значение, или недействительный `QVariant()`, если настройка/столбец не найдены.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId) && interactor.downloadSettings(deviceId)) {
    QString fwTypeName = "Device";
    QString param1 = "fpgaFirmwares";
    QString param2 = "fanControl";
    int column = 1;
    
    auto value1 = interactor.getSetting(deviceId, fwTypeName, param1, column);
    auto value2 = interactor.getSetting(deviceId, fwTypeName, param2, column);
    
    qDebug() << "Текущие значения устройства:";
    qDebug() << "- " << param1 << " = " << value1;
    qDebug() << "- " << param2 << " = " << value2;
}
```

**bool setSetting(const int64_t &id, const FWType &fwType, const QString &name, const int &column, const QVariant &value) const**
**bool setSetting(const int64_t &id, const QString &fwTypeName, const QString &name, const int &column, const QVariant &value) const**
- Изменяет конкретную настройку в конфигурации прошивки устройства.
- **Параметры:**
  - `id (int64_t)`: Уникальный идентификатор целевого устройства.
  - `fwType (FWType)`: Тип/перечисление прошивки (Device, PHA, PSD, WAVEFORM, Spectrum).
  - `fwTypeName (QString)`: Читаемое имя типа прошивки ("Device", "PHA", "PSD", "WAVEFORM", "Spectrum").
  - `name (QString)`: Имя настройки для изменения (чувствительно к регистру).
  - `column (int)`: Номер канала/индекс данных для изменения. fwType определяет семантику столбца:
    - **FWType::Device: column 1**: Текущее значение настройки устройства
    - **FWType::PHA/PSD/WAVEFORM/Spectrum:**
      - `column 0`: Общее значение по умолчанию. При записи обновляются каналы, для которых модель принимает это значение.
      - `column 1-N`: Значения для конкретного канала (где N = количество каналов устройства)
    - **Примечание:** В контексте API параметр `column` интерпретируется как номер канала. Для типов прошивки, отличных от Device, column 0 соответствует значению по умолчанию, а column 1-N соответствуют конкретным каналам устройства.
  - `value (QVariant)`: Новое значение для установки (тип должен соответствовать требованиям настройки).
- Возвращает `true`, если значение было успешно обновлено, `false` если обновление не удалось.
- **Примечание:** Изменения сохраняются локально и должны быть выгружены с помощью `uploadSettings()`.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId) && interactor.downloadSettings(deviceId)) {
    QString fwTypeName = "Device";
    QString param1 = "fpgaFirmwares";
    QString param2 = "fanControl";
    int column = 1;
    
    auto oldValue1 = interactor.getSetting(deviceId, fwTypeName, param1, column);
    auto oldValue2 = interactor.getSetting(deviceId, fwTypeName, param2, column);
    
    qDebug() << "Текущие значения:";
    qDebug() << "- " << param1 << " = " << oldValue1;
    qDebug() << "- " << param2 << " = " << oldValue2;
    
    bool success1 = interactor.setSetting(deviceId, fwTypeName, param1, column, 2);
    bool success2 = interactor.setSetting(deviceId, fwTypeName, param2, column, true);
    
    if (!success1) {
        qWarning() << "Не удалось установить " << param1;
    }
    if (!success2) {
        qWarning() << "Не удалось установить " << param2;
    }
    
    if (success1 && success2) {
        if (interactor.uploadSettings(deviceId) && interactor.downloadSettings(deviceId)) {
            qDebug() << "Настройки успешно выгружены!";
            
            auto newValue1 = interactor.getSetting(deviceId, fwTypeName, param1, column);
            auto newValue2 = interactor.getSetting(deviceId, fwTypeName, param2, column);
            
            qDebug() << "Новые значения:";
            qDebug() << "- " << param1 << " = " << newValue1;
            qDebug() << "- " << param2 << " = " << newValue2;
        } else {
            qCritical() << "Не удалось отправить или повторно прочитать настройки!";
        }
    }
}
```

**Set** меняет кэш. **Settings → Upload settings** вызывает `uploadSettings(id)`: метод проверяет и отправляет изменённые разделы и ожидает ответы. Если изменений нет, он тоже возвращает успех. При ошибке в одном разделе другие уже могли быть применены. После успешной отправки GUI повторно запрашивает настройки. Такое чтение позволяет проверить значение на устройстве и получить исходное состояние для следующей правки. [Редактор настроек](../src/example/settingspanel.cpp)

### Шестнадцатеричные регистры без потери точности

Для параметра схемы с `ui-type: hex-lineedit` кнопка **Get** показывает беззнаковое целое в шестнадцатеричном виде. **Set** принимает, например, `0xFFFFFFFFFFFFFFFF`. Если передать в `setSetting` строку `10`, будет записано `0x10` (16 в десятичной системе). Чтобы записать десять, передайте в `QVariant` беззнаковое целое 10. Храните 64-битное значение как целое число или точную текстовую запись. Промежуточное преобразование в `double` может отбросить младшие биты. Функция ниже принимает имя регистра из схемы и проверяет записанное значение повторным чтением.

```cpp
#include "digitizerinteractor.h"
#include <QVariant>

bool writeDeviceRegister(digi::DigitizerInteractor &api, int64_t id, const QString &name, quint64 expected)
{
    const auto section = digi::FWType::Device;
    if (!api.isDeviceConnected(id) || !api.downloadSettings(id) || !api.fwSettingList(id, section).contains(name))
        return false;
    if (!api.setSetting(id, section, name, 1, QVariant::fromValue(expected)) || !api.uploadSettings(id))
        return false;
    if (!api.downloadSettings(id))
        return false;

    bool ok = false;
    const auto actual = api.getSetting(id, section, name, 1).toULongLong(&ok);
    return ok && actual == expected;
}
```

### 5.3 Вспомогательные методы

**QString fwType2Name(FWType fwType) const**
- Преобразует перечисление типа прошивки в его читаемое имя.
- Возвращает имя для отображения типа прошивки.

**std::optional<FWType> fwName2Type(QString fwTypeName) const**
- Преобразует читаемое имя типа прошивки в его значение перечисления.
- Возвращает `std::optional<FWType>`, содержащий значение при совпадении, пустой если совпадений не найдено.

**uint16_t getDeviceChannels(const int64_t id) const**
- Получает количество доступных каналов для устройства.
- Возвращает аппаратное число каналов известного устройства и `0` для неизвестного ID. Для чтения сохранённого числа каналов подключение не требуется.

Пример использования:
```cpp
digi::DigitizerInteractor interactor;
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId)) {
    uint16_t channels = interactor.getDeviceChannels(deviceId);
    qDebug() << "Устройство имеет " << channels << " каналов";
    
    auto fwType = digi::FWType::PHA;
    QString fwTypeName = interactor.fwType2Name(fwType);
    qDebug() << "Имя типа прошивки: " << fwTypeName;
    
    auto parsedType = interactor.fwName2Type("PSD");
    if (parsedType.has_value()) {
        qDebug() << "Распарсенный тип прошивки: " << static_cast<int>(parsedType.value());
    }
}
```

## 6. Управление измерениями

**bool startMeasure(int64_t id)**
- Пытается запустить измерение на устройстве.
- При успехе устройство начнет измерение и отправку данных.
- Возвращает `true` при успехе, `false` при неудаче.
- **Примечание:** Устройство должно быть подключено перед запуском измерения.

**bool stopMeasure(int64_t id)**
- Останавливает измерение на указанном устройстве.
- Возвращает `true` при успехе, `false` при неудаче.
- Для известного устройства без активного измерения метод возвращает `true`. Для неизвестного ID возвращается `false`.

**bool isDeviceMeasuring(int64_t id) const**
- Проверяет статус измерения конкретного устройства.
- Возвращает `true`, если устройство производит измерение, `false` в противном случае.
- **Примечание:** Устройство должно быть подключено.

Пример использования:
```cpp
int64_t deviceId = 123456789;

if (interactor.isDeviceConnected(deviceId)) {
    interactor.setDataBatchCallback([this](const QVector<network::EventData> &batch) {
        QTimer::singleShot(0, this, [this, batch]() {
            for (const auto &eventData : batch)
                processEventData(eventData);
        });
    });
    
    if (interactor.startMeasure(deviceId)) {
        qDebug() << "Измерение запущено";
        
        QTimer::singleShot(5000, this, [this, deviceId]() {
            if (interactor.isDeviceMeasuring(deviceId)) {
                qDebug() << "Устройство все еще производит измерение";
                if (interactor.stopMeasure(deviceId))
                    qDebug() << "Измерение остановлено";
            }
        });
    }
}
```

## Полный пример

Этот класс подключается к обнаруженным приборам и запускает измерения. Создайте его после `QCoreApplication` в приложении с работающим циклом событий Qt.

```cpp
#include "digitizerinteractor.h"
#include "frameparse/packetwrappers/eventdata.h"
#include <QTimer>
#include <QDebug>

using namespace digi;

class MyApplication : public QObject
{
    
public:
    MyApplication() {
        m_interactor.setDeviceDiscoveryCallback([this](int64_t deviceId) {
            QTimer::singleShot(0, this, [this, deviceId]() {
                onDeviceDiscovered(deviceId);
            });
        });
        
        m_interactor.setDataBatchCallback([this](const QVector<network::EventData> &batch) {
            QTimer::singleShot(0, this, [this, batch]() {
                for (const auto &eventData : batch)
                    onEventDataReceived(eventData);
            });
        });
    }

    ~MyApplication() override {
        m_interactor.setDeviceDiscoveryCallback(nullptr);
        m_interactor.setDataBatchCallback(nullptr);
    }
    
private:
    void onDeviceDiscovered(int64_t deviceId) {
        qDebug() << "Обнаружено устройство: " << deviceId;
        
        if (m_interactor.connectDevice(deviceId)) {
            qDebug() << "Устройство подключено";
            
            if (m_interactor.downloadSettings(deviceId)) {
                qDebug() << "Настройки загружены";
                
                auto fwTypes = m_interactor.fwTypeList(deviceId);
                qDebug() << "Типы прошивки: " << fwTypes.size();
                
                if (m_interactor.startMeasure(deviceId)) {
                    qDebug() << "Измерение запущено";
                }
            }
        }
    }
    
    void onEventDataReceived(const network::EventData &eventData) {
        if (eventData.infoPacket) {
            auto packetType = eventData.infoPacket->type();
            qDebug() << "Получен тип пакета события: " << static_cast<int>(packetType);
        }
    }
    
private:
    DigitizerInteractor m_interactor;
};
```

## Полный пример: чтение параметров одного прибора

Консольная программа принимает десятичный ID устройства, ждёт его обнаружения до 30 секунд, подключается, выводит число каналов и имена параметров, затем отключается. Настройки прибора остаются прежними. Редактирование, измерение и настройку сети показывает графический пример репозитория. [Точка входа GUI](../src/example/main.cpp)

```cpp
#include "digitizerinteractor.h"
#include <QCoreApplication>
#include <QDebug>
#include <QTimer>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    bool ok = false;
    const auto id = app.arguments().value(1).toLongLong(&ok);
    if (!ok || id < 0) {
        qWarning() << "Usage:" << app.applicationName() << "<decimal-device-id>";
        return 1;
    }

    digi::DigitizerInteractor api;
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, &app, [&] {
        if (!api.devices().contains(id))
            return;
        poll.stop();
        if (!api.connectDevice(id)) {
            app.exit(2);
            return;
        }
        const bool loaded = api.downloadSettings(id);
        if (loaded) {
            qInfo() << "Channels" << api.getDeviceChannels(id);
            for (const auto &section : api.fwTypeNameList(id))
                qInfo() << section << api.fwSettingList(id, section);
        }
        const bool disconnected = api.disconnectDevice(id);
        app.exit(loaded && disconnected ? 0 : 3);
    });
    poll.start(250);
    QTimer::singleShot(30000, &app, [&] {
        if (poll.isActive()) {
            qWarning() << "Discovery timed out for" << id;
            app.exit(4);
        }
    });
    return app.exec();
}
```

## LabVIEW

В Windows SDK поставляются DLL и библиотека VI для LabVIEW, в Linux SDK — нативная разделяемая библиотека. Графический пример VI предназначен для Windows x64. [Руководство по примеру LabVIEW](README_LABVIEW_RU.md) · [Справочник LabVIEW SDK на английском](../digitizer-api/win64/Release/labview/README.md)
