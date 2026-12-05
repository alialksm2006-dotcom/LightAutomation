#pragma once
#include "../ports/IRepoPort.h"
#include "../ports/IDashboardPort.h"
#include "adapters\data_manager\LightTempStore.h"
#include "domain/entities/protocol/Protocol.h"
#include "adapters/data_manager/ProtocolTempStore.h"
#include "adapters/data_manager/EntityStorage.h"
#include "infrastructure/GpioConnection.h"
#include "infrastructure/GpioConnectionData.h"
#include "adapters/data_manager/LightTempStore.h"
#include <string>
#include <vector>
class ToggleLightUseCase
{
private:
    std::vector<IDashboardPort *> &dashboards;

public:
    ToggleLightUseCase(std::vector<IDashboardPort *> &dashboards) : dashboards(dashboards) {}

    void execute(int id, std::string sourceUI)
    {
        Light *light = LightTempStore::getLightById(id);
        if (!light)
            return;

        if (light->getState())
        {
            light->turnOff();
        }
        else
        {
            light->turnOn();
        }

        const Protocol *protocol = ProtocolStorage::find(light->getProtocolId());
        if (protocol && protocol->getKind() == Protocol::Kind::WIRED)
        {
            GpioConnectionData data;
            data.init(light->getOutputNumber());
            GpioConnection connection;
            connection.init(&data);
            connection.execute(*light, &data);
        }

        for (auto *dashboard : dashboards)
        {
            if (sourceUI == dashboard->getName())
                continue;
            dashboard->updateLightState(id);
        }
    }
};