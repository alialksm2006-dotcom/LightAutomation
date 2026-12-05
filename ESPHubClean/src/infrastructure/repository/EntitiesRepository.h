#pragma once

#include <Preferences.h>
#include <ArduinoJson.h>

#include "adapters/data_manager/EntityStorage.h"
#include "adapters/data_manager/LightTempStore.h"
#include "adapters/data_manager/ControllerSourceTempStore.h"

class EntitiesRepository
{
private:
    static bool putJson(const char* namespaceName, const char* key, const JsonDocument& document)
    {
        Preferences preferences;
        if (!preferences.begin(namespaceName, false))
            return false;
        String json;
        serializeJson(document, json);
        const bool saved = preferences.putString(key, json) == json.length();
        preferences.end();
        return saved;
    }

    static bool getJson(const char* namespaceName, const char* key, JsonDocument& document)
    {
        Preferences preferences;
        if (!preferences.begin(namespaceName, true))
            return false;
        String json = preferences.getString(key, "");
        preferences.end();
        if (json.isEmpty())
            return false;
        return deserializeJson(document, json) == DeserializationError::Ok;
    }

public:
    static bool saveAll(String& error)
    {
        const char* categories[] = {"Rooms", "Controllers", "Protocols", "Wireless",
                                    "Devices", "Control Sources", "Buttons"};
        for (const char* category : categories)
        {
            if (!saveCategory(category, error))
                return false;
        }
        return true;
    }

    static bool saveCategory(const String& category, String& error)
    {
        JsonDocument document;

        if (category == "Rooms")
        {
            JsonArray array = document.to<JsonArray>();
            for (const Room& room : RoomStorage::getAll())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = room.id;
                item["name"] = room.name.c_str();
            }
            if (!putJson("light_hub", "rooms", document))
            {
                error = "Could not save rooms";
                return false;
            }
        }
        else if (category == "Controllers")
        {
            JsonArray array = document.to<JsonArray>();
            for (const Controller& controller : ControllerStorage::getAll())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = controller.getId();
                item["roomId"] = controller.getRoomId();
            }
            if (!putJson("light_hub", "controllers", document))
            {
                error = "Could not save controllers";
                return false;
            }
        }
        else if (category == "Protocols")
        {
            JsonArray array = document.to<JsonArray>();
            for (const Protocol& protocol : ProtocolStorage::getAll())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = protocol.getId();
                item["name"] = protocol.getName().c_str();
                item["kind"] = protocol.getKind() == Protocol::Kind::WIRELESS ? 1 : 0;
            }
            if (!putJson("light_hub", "protocols", document))
            {
                error = "Could not save protocols";
                return false;
            }
        }
        else if (category == "Wireless")
        {
            JsonArray array = document.to<JsonArray>();
            for (const WirelessDevice& device : WirelessStorage::getAll())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = device.id;
                item["channel"] = device.channel;
                item["hasMac"] = device.hasMac;
                item["protocolId"] = device.protocolId;
                if (device.hasMac)
                {
                    char mac[18];
                    snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                             device.mac[0], device.mac[1], device.mac[2],
                             device.mac[3], device.mac[4], device.mac[5]);
                    item["mac"] = mac;
                }
            }
            if (!putJson("light_hub", "wireless", document))
            {
                error = "Could not save wireless devices";
                return false;
            }
        }
        else if (category == "Devices")
        {
            JsonArray array = document.to<JsonArray>();
            for (const Light& light : LightStorage::getLights())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = light.id;
                item["controllerId"] = light.controllerId;
                item["state"] = light.state;
                item["room"] = light.room.c_str();
                item["name"] = light.name.c_str();
                item["outputNumber"] = light.outputNumber;
                item["protocolId"] = light.protocolId;
                item["roomId"] = light.roomId;
                item["numberOnLight"] = light.numberOnLight;
            }
            if (!putJson("light_hub", "devices", document))
            {
                error = "Could not save devices";
                return false;
            }
        }
        else if (category == "Control Sources")
        {
            JsonArray array = document.to<JsonArray>();
            for (const ControllerSource& source : ControllerSourceStorage::getAll())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = source.getId();
                item["pin"] = source.getPinNumber();
                item["controllerId"] = source.getControllerId();
                item["buttonType"] = source.getButtonType();
            }
            if (!putJson("light_hub", "sources", document))
            {
                error = "Could not save control sources";
                return false;
            }
        }
        else if (category == "Buttons")
        {
            JsonArray array = document.to<JsonArray>();
            for (const ButtonSource& button : ControllerSourceStorage::getButtons())
            {
                JsonObject item = array.add<JsonObject>();
                item["id"] = button.getId();
                item["type"] = button.getType() == ButtonSource::Type::SWITCH ? 1 : 0;
                item["sourceId"] = button.getControllerSourceId();
            }
            if (!putJson("light_hub", "buttons", document))
            {
                error = "Could not save buttons";
                return false;
            }
        }
        else
        {
            error = "Unknown data category";
            return false;
        }

        return true;
    }

    static bool restoreAll(String& error)
    {
        const char* categories[] = {"Rooms", "Controllers", "Protocols", "Wireless",
                                    "Devices", "Control Sources", "Buttons"};
        for (const char* category : categories)
            if (!restoreCategory(category, error))
                return false;
        return true;
    }

    static bool restoreCategory(const String& category, String& error)
    {
        JsonDocument document;
        const char* key = nullptr;

        if (category == "Rooms") key = "rooms";
        else if (category == "Controllers") key = "controllers";
        else if (category == "Protocols") key = "protocols";
        else if (category == "Wireless") key = "wireless";
        else if (category == "Devices") key = "devices";
        else if (category == "Control Sources") key = "sources";
        else if (category == "Buttons") key = "buttons";
        else
        {
            error = "Unknown data category";
            return false;
        }

        if (!getJson("light_hub", key, document))
            return true;

        if (category == "Rooms")
        {
            std::vector<Room> records;
            for (JsonObject item : document.as<JsonArray>())
            {
                Room room;
                room.id = item["id"] | 0;
                room.name = item["name"] | "";
                records.push_back(room);
            }
            RoomStorage::restoreAll(records);
        }
        else if (category == "Controllers")
        {
            std::vector<Controller> records;
            for (JsonObject item : document.as<JsonArray>())
                records.emplace_back(item["id"] | 0, item["roomId"] | 0);
            ControllerStorage::restoreAll(records);
        }
        else if (category == "Protocols")
        {
            std::vector<Protocol> records;
            for (JsonObject item : document.as<JsonArray>())
            {
                Protocol::Kind kind = (item["kind"] | 0) == 1
                    ? Protocol::Kind::WIRELESS : Protocol::Kind::WIRED;
                records.emplace_back(item["id"] | 0,
                                     std::string(item["name"] | ""),
                                     kind);
            }
            ProtocolStorage::restoreAll(records);
        }
        else if (category == "Wireless")
        {
            std::vector<WirelessDevice> records;
            for (JsonObject item : document.as<JsonArray>())
            {
                WirelessDevice device = {};
                device.id = item["id"] | 0;
                device.channel = item["channel"] | 0;
                device.hasMac = item["hasMac"] | false;
                device.protocolId = item["protocolId"] | 0;
                String mac = item["mac"] | "-";
                if (device.hasMac && mac != "-")
                {
                    int values[6] = {};
                    if (sscanf(mac.c_str(), "%02X:%02X:%02X:%02X:%02X:%02X",
                               &values[0], &values[1], &values[2],
                               &values[3], &values[4], &values[5]) == 6)
                        for (int i = 0; i < 6; ++i)
                            device.mac[i] = static_cast<uint8_t>(values[i]);
                }
                records.push_back(device);
            }
            WirelessStorage::restoreAll(records);
        }
        else if (category == "Devices")
        {
            std::vector<Light> records;
            for (JsonObject item : document.as<JsonArray>())
            {
                records.emplace_back(
                    item["id"] | 0,
                    item["controllerId"] | 0,
                    std::string(item["name"] | ""),
                    std::string(item["room"] | ""),
                    item["outputNumber"] | 0,
                    item["protocolId"] | 0,
                    item["roomId"] | 0,
                    item["numberOnLight"] | 0,
                    item["state"] | false);
            }
            LightStorage::restoreAll(records);
        }
        else if (category == "Control Sources")
        {
            std::vector<ControllerSource> records;
            for (JsonObject item : document.as<JsonArray>())
            {
                ControllerSource source;
                source.setId(item["id"] | 0);
                source.setPinNumber(item["pin"] | 0);
                source.setControllerId(item["controllerId"] | -1);
                source.setButtonType(item["buttonType"] | -1);
                records.push_back(source);
            }
            ControllerSourceStorage::restoreSources(records);
        }
        else if (category == "Buttons")
        {
            std::vector<ButtonSource> records;
            for (JsonObject item : document.as<JsonArray>())
            {
                ButtonSource button;
                button.setId(item["id"] | 0);
                button.setType((item["type"] | 0) == 1
                               ? ButtonSource::Type::SWITCH
                               : ButtonSource::Type::PUSH);
                button.setControllerSourceId(item["sourceId"] | 0);
                records.push_back(button);
            }
            ControllerSourceStorage::restoreButtons(records);
        }

        return true;
    }
};
