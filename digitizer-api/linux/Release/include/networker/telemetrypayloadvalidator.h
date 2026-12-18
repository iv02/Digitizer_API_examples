#pragma once

#include <QByteArray>
#include <QJsonDocument>
#include <QString>

#include <expected>

namespace network
{

class TelemetryPayloadValidator final
{
  public:
    TelemetryPayloadValidator() = delete;

    [[nodiscard]] static std::expected<QJsonDocument, QString> parseAndValidate(QByteArray payload);
};

}
