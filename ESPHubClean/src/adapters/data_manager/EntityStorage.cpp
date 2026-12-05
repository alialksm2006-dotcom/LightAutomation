#include "EntityStorage.h"

#include "adapters/data_manager/ControllerSourceTempStore.h"
#include "adapters/data_manager/LightTempStore.h"

std::vector<Room> RoomStorage::rooms;
int RoomStorage::nextId = 0;
std::vector<WirelessDevice> WirelessStorage::devices;
std::vector<DiscoveredWirelessPeer> WirelessStorage::discovered;
int WirelessStorage::nextId = 0;
std::vector<Controller> ControllerStorage::controllers;
int ControllerStorage::nextId = 0;
std::vector<Protocol> ProtocolStorage::protocols;
int ProtocolStorage::nextId = 0;

const std::vector<Room>& RoomStorage::getAll() { return rooms; }

int RoomStorage::add(const String& name)
{
    Room room;
    room.id = ++nextId;
    room.name = std::string(name.c_str());
    rooms.push_back(room);
    return room.id;
}

bool RoomStorage::update(int id, const String& name)
{
    for (Room& room : rooms)
    {
        if (room.id == id)
        {
            room.name = std::string(name.c_str());
            LightStorage::updateRoomName(id, room.name);
            return true;
        }
    }
    return false;
}

bool RoomStorage::remove(int id)
{
    for (auto it = rooms.begin(); it != rooms.end(); ++it)
    {
        if (it->id == id)
        {
            rooms.erase(it);
            return true;
        }
    }
    return false;
}

bool RoomStorage::contains(int id)
{
    for (const Room& room : rooms)
        if (room.id == id)
            return true;
    return false;
}

bool RoomStorage::isUsed(int id)
{
    for (const Controller& controller : ControllerStorage::getAll())
        if (controller.getRoomId() == id)
            return true;
    for (const Light& light : LightStorage::getLights())
        if (light.roomId == id)
            return true;
    return false;
}

void RoomStorage::restoreAll(const std::vector<Room>& records)
{
    rooms = records;
    nextId = 0;
    for (const Room& room : rooms)
        if (room.id > nextId)
            nextId = room.id;
}

const std::vector<DiscoveredWirelessPeer>& WirelessStorage::getDiscovered() { return discovered; }
const std::vector<WirelessDevice>& WirelessStorage::getAll() { return devices; }

void WirelessStorage::recordDiscovery(const uint8_t mac[6], uint8_t channel)
{
    for (const DiscoveredWirelessPeer& peer : discovered)
        if (memcmp(peer.mac, mac, 6) == 0)
            return;
    DiscoveredWirelessPeer peer;
    memcpy(peer.mac, mac, 6);
    peer.channel = channel;
    discovered.push_back(peer);
}

bool WirelessStorage::removeDiscovery(const uint8_t mac[6])
{
    for (auto it = discovered.begin(); it != discovered.end(); ++it)
    {
        if (memcmp(it->mac, mac, 6) == 0)
        {
            discovered.erase(it);
            return true;
        }
    }
    return false;
}

int WirelessStorage::add(const uint8_t mac[6], uint8_t channel, int protocolId)
{
    for (const WirelessDevice& device : devices)
        if (device.hasMac && memcmp(device.mac, mac, 6) == 0)
            return 0;

    WirelessDevice device;
    device.id = ++nextId;
    memcpy(device.mac, mac, 6);
    device.channel = channel;
    device.hasMac = true;
    device.protocolId = protocolId;
    devices.push_back(device);
    return device.id;
}

int WirelessStorage::addUnassigned(int protocolId)
{
    WirelessDevice device;
    device.id = ++nextId;
    memset(device.mac, 0, 6);
    device.channel = 0;
    device.hasMac = false;
    device.protocolId = protocolId;
    devices.push_back(device);
    return device.id;
}

bool WirelessStorage::update(int id, int protocolId)
{
    for (WirelessDevice& device : devices)
    {
        if (device.id == id)
        {
            device.protocolId = protocolId;
            return true;
        }
    }
    return false;
}

bool WirelessStorage::assignMac(int id, const uint8_t mac[6], uint8_t channel)
{
    for (const WirelessDevice& device : devices)
        if (device.id != id && device.hasMac && memcmp(device.mac, mac, 6) == 0)
            return false;

    for (WirelessDevice& device : devices)
    {
        if (device.id == id)
        {
            memcpy(device.mac, mac, 6);
            device.channel = channel;
            device.hasMac = true;
            return true;
        }
    }
    return false;
}

bool WirelessStorage::remove(int id)
{
    for (auto it = devices.begin(); it != devices.end(); ++it)
    {
        if (it->id == id)
        {
            devices.erase(it);
            return true;
        }
    }
    return false;
}

const WirelessDevice* WirelessStorage::find(int id)
{
    for (const WirelessDevice& device : devices)
        if (device.id == id)
            return &device;
    return nullptr;
}

void WirelessStorage::restoreAll(const std::vector<WirelessDevice>& records)
{
    devices = records;
    nextId = 0;
    for (const WirelessDevice& device : devices)
        if (device.id > nextId)
            nextId = device.id;
}

const std::vector<Controller>& ControllerStorage::getAll() { return controllers; }

int ControllerStorage::add(int roomId)
{
    controllers.emplace_back(++nextId, roomId);
    return nextId;
}

bool ControllerStorage::update(int id, int roomId)
{
    for (Controller& controller : controllers)
    {
        if (controller.getId() == id)
        {
            controller.setRoomId(roomId);
            return true;
        }
    }
    return false;
}

bool ControllerStorage::remove(int id)
{
    for (auto it = controllers.begin(); it != controllers.end(); ++it)
    {
        if (it->getId() == id)
        {
            controllers.erase(it);
            return true;
        }
    }
    return false;
}

bool ControllerStorage::contains(int id)
{
    for (const Controller& controller : controllers)
        if (controller.getId() == id)
            return true;
    return false;
}

bool ControllerStorage::isUsed(int id)
{
    for (const Light& light : LightStorage::getLights())
        if (light.controllerId == id)
            return true;
    for (const ControllerSource& source : ControllerSourceStorage::getAll())
        if (source.getControllerId() == id)
            return true;
    return false;
}

void ControllerStorage::restoreAll(const std::vector<Controller>& records)
{
    controllers = records;
    nextId = 0;
    for (const Controller& controller : controllers)
        if (controller.getId() > nextId)
            nextId = controller.getId();
}

const std::vector<Protocol>& ProtocolStorage::getAll() { return protocols; }

int ProtocolStorage::add(const String& name)
{
    return add(name, Protocol::Kind::WIRED);
}

int ProtocolStorage::add(const String& name, Protocol::Kind kind)
{
    Protocol protocol(++nextId, std::string(name.c_str()), kind);
    protocols.push_back(protocol);
    return protocol.getId();
}

bool ProtocolStorage::update(int id, const String& name)
{
    return update(id, name, Protocol::Kind::WIRED);
}

bool ProtocolStorage::update(int id, const String& name, Protocol::Kind kind)
{
    for (Protocol& protocol : protocols)
    {
        if (protocol.getId() == id)
        {
            protocol.setName(std::string(name.c_str()));
            protocol.setKind(kind);
            return true;
        }
    }
    return false;
}

bool ProtocolStorage::remove(int id)
{
    for (auto it = protocols.begin(); it != protocols.end(); ++it)
    {
        if (it->getId() == id)
        {
            protocols.erase(it);
            return true;
        }
    }
    return false;
}

bool ProtocolStorage::contains(int id)
{
    return find(id) != nullptr;
}

bool ProtocolStorage::isUsed(int id)
{
    for (const Light& light : LightStorage::getLights())
        if (light.protocolId == id)
            return true;
    for (const WirelessDevice& device : WirelessStorage::getAll())
        if (device.protocolId == id)
            return true;
    return false;
}

bool ProtocolStorage::isWirelessUsed(int id)
{
    for (const WirelessDevice& device : WirelessStorage::getAll())
        if (device.protocolId == id)
            return true;
    for (const Light& light : LightStorage::getLights())
        if (light.protocolId == id)
            return true;
    return false;
}

const Protocol* ProtocolStorage::find(int id)
{
    for (const Protocol& protocol : protocols)
        if (protocol.getId() == id)
            return &protocol;
    return nullptr;
}

void ProtocolStorage::restoreAll(const std::vector<Protocol>& records)
{
    protocols = records;
    nextId = 0;
    for (const Protocol& protocol : protocols)
        if (protocol.getId() > nextId)
            nextId = protocol.getId();
}
