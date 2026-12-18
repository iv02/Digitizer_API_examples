#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QVariant>

#include <algorithm>
#include <limits>
#include <optional>

namespace client
{

class FirmwareValueAdapter
{
  public:
    static std::optional<quint64> baseMaximum(QString base)
    {
        if (base.endsWith(QStringLiteral("_t")))
            base.chop(2);
        if (base == QStringLiteral("uint8"))
            return std::numeric_limits<quint8>::max();
        if (base == QStringLiteral("uint16"))
            return std::numeric_limits<quint16>::max();
        if (base == QStringLiteral("uint32"))
            return std::numeric_limits<quint32>::max();
        if (base == QStringLiteral("uint64"))
            return std::numeric_limits<quint64>::max();
        return std::nullopt;
    }

    static std::optional<quint64> unsignedInteger(const QVariant &value)
    {
        switch (value.typeId())
        {
        case QMetaType::UInt:
        case QMetaType::ULongLong:
        case QMetaType::UShort:
        case QMetaType::UChar:
        case QMetaType::ULong:
            return value.toULongLong();
        case QMetaType::Int:
        case QMetaType::LongLong:
        case QMetaType::Short:
        case QMetaType::SChar:
        case QMetaType::Long:
            if (value.toLongLong() >= 0)
                return static_cast<quint64>(value.toLongLong());
        }
        return std::nullopt;
    }

    static QVariant parse(const QByteArray &json, QJsonParseError *error = nullptr, QJsonDocument *parsedDocument = nullptr)
    {
        const auto document = QJsonDocument::fromJson(json, error);
        if (parsedDocument)
            *parsedDocument = document;
        if (document.isNull())
            return {};

        QByteArray tokens;
        qsizetype start = 0;
        qsizetype pos = 0;
        while (pos < json.size())
        {
            const auto ch = json[pos++];
            if (ch == '"')
            {
                while (pos < json.size())
                {
                    const auto next = json[pos++];
                    if (next == '\\')
                        ++pos;
                    else if (next == '"')
                        break;
                }
            }
            else if (ch == '-' || (ch >= '0' && ch <= '9'))
            {
                const auto first = pos - 1;
                while (pos < json.size() && QByteArrayView("0123456789eE+-.").contains(json[pos]))
                    ++pos;
                const auto token = QByteArrayView(json).sliced(first, pos - first);
                if (token.size() < 16 && std::ranges::all_of(token, [](char digit) { return digit >= '0' && digit <= '9'; }))
                    continue;
                tokens.append(json.constData() + start, first - start);
                tokens.append('"').append(json.constData() + first, pos - first).append('"');
                start = pos;
            }
        }
        if (start == 0)
            return document.toVariant();
        tokens.append(json.constData() + start, json.size() - start);
        const auto digits = QJsonDocument::fromJson(tokens);
        if (digits.isNull())
            return {};
        if (document.isArray())
            return restoreNumbers(document.array(), digits.array());
        return restoreNumbers(document.object(), digits.object());
    }

    static QByteArray serialize(const QVariant &value)
    {
        QByteArray result;
        appendValue(result, value);
        return result;
    }

    static QJsonValue modelValue(const QVariant &value, bool *representable = nullptr)
    {
        if (value.typeId() == QMetaType::ULongLong && value.toULongLong() > static_cast<quint64>(std::numeric_limits<qint64>::max()))
        {
            if (representable)
                *representable = false;
            return QString::number(value.toULongLong());
        }
        if (value.typeId() == QMetaType::QVariantMap)
        {
            QJsonObject result;
            const auto members = value.toMap();
            for (auto it = members.begin(); it != members.end(); ++it)
                result.insert(it.key(), modelValue(it.value(), representable));
            return result;
        }
        if (value.typeId() == QMetaType::QVariantList)
        {
            QJsonArray result;
            const auto items = value.toList();
            for (const auto &item : items)
                result.append(modelValue(item, representable));
            return result;
        }
        return QJsonValue::fromVariant(value);
    }

  private:
    static std::optional<quint64> decimalInteger(QByteArray digits)
    {
        if (digits.startsWith('-'))
            return std::nullopt;
        const auto exponentPos = digits.toLower().indexOf('e');
        int exponent = 0;
        if (exponentPos >= 0)
        {
            bool ok;
            exponent = digits.mid(exponentPos + 1).toInt(&ok);
            if (!ok)
                return std::nullopt;
            digits.truncate(exponentPos);
        }
        const auto point = digits.indexOf('.');
        qint64 scale = exponent;
        if (point >= 0)
        {
            scale -= digits.size() - point - 1;
            digits.remove(point, 1);
        }
        qsizetype leading = 0;
        while (leading < digits.size() && digits[leading] == '0')
            ++leading;
        digits.remove(0, leading);
        if (digits.isEmpty())
            return 0;
        while (scale < 0 && digits.endsWith('0'))
        {
            digits.chop(1);
            ++scale;
        }
        if (scale < 0 || scale > 20 || digits.size() + scale > 20)
            return std::nullopt;
        digits.append(QByteArray(scale, '0'));
        bool ok;
        const auto number = digits.toULongLong(&ok, 10);
        return ok ? std::optional<quint64>(number) : std::nullopt;
    }

    static QVariant restoreNumbers(const QJsonValue &value, const QJsonValue &tokens)
    {
        if (value.isDouble() && tokens.isString())
        {
            const auto digits = tokens.toString().toLatin1();
            if (const auto n = decimalInteger(digits))
            {
                if (*n <= static_cast<quint64>(std::numeric_limits<qint64>::max()))
                    return static_cast<qint64>(*n);
                return *n;
            }
            if (digits.startsWith('-') && value.toDouble() < 0)
                return value.toVariant();
            return value.toDouble();
        }
        if (value.isObject())
        {
            QVariantMap result;
            const auto object = value.toObject();
            const auto fields = tokens.toObject();
            for (auto it = object.begin(); it != object.end(); ++it)
                result.insert(it.key(), restoreNumbers(it.value(), fields.value(it.key())));
            return result;
        }
        if (value.isArray())
        {
            QVariantList result;
            const auto array = value.toArray();
            const auto list = tokens.toArray();
            result.reserve(array.size());
            for (qsizetype i = 0; i < array.size(); ++i)
                result.append(restoreNumbers(array[i], list[i]));
            return result;
        }
        return value.toVariant();
    }

    static void appendValue(QByteArray &output, const QVariant &value)
    {
        if (value.typeId() == QMetaType::ULongLong || value.typeId() == QMetaType::LongLong)
        {
            output += value.toString().toLatin1();
            return;
        }
        if (value.typeId() == QMetaType::QVariantMap)
        {
            output += '{';
            const auto members = value.toMap();
            for (auto it = members.begin(); it != members.end(); ++it)
            {
                if (it != members.begin())
                    output += ',';
                appendValue(output, it.key());
                output += ':';
                appendValue(output, it.value());
            }
            output += '}';
            return;
        }
        if (value.typeId() == QMetaType::QVariantList)
        {
            output += '[';
            const auto list = value.toList();
            for (qsizetype i = 0; i < list.size(); ++i)
            {
                if (i > 0)
                    output += ',';
                appendValue(output, list[i]);
            }
            output += ']';
            return;
        }
        const auto wrapped = QJsonDocument(QJsonArray{QJsonValue::fromVariant(value)}).toJson(QJsonDocument::Compact);
        output.append(wrapped.constData() + 1, wrapped.size() - 2);
    }
};

} // namespace client