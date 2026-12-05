#pragma once
#include "ports/IRepoPort.h"
#include "ports/ILightExecuteConnection.h"
#include <TelnetStream.h>
#include "ports/IDashboardPort.h"
#include "adapters/data_manager/LightTempStore.h"
#include "adapters/data_manager/EntityStorage.h"
#include "infrastructure/GpioConnection.h"
#include "infrastructure/GpioConnectionData.h"

#include <vector>
class TurnOnLightUseCase {

    std::vector<IDashboardPort*> &dashboards;

public:
    TurnOnLightUseCase( std::vector<IDashboardPort*> &dashboards) : dashboards(dashboards)
         {}

    void execute( int id ,std::string sourceUI) {
Light* light = LightTempStore::getLightById(id);
        if(light==nullptr||light->getState())
            return;
            light->turnOn();
            const Protocol *protocol = ProtocolStorage::find(light->getProtocolId());
            if (protocol && protocol->getKind() == Protocol::Kind::WIRED)
            {
                GpioConnectionData data;
                data.init(light->getOutputNumber());
                GpioConnection connection;
                connection.init(&data);
                connection.execute(*light, &data);
            }

        for(auto *dashboard : dashboards)
        {
            if(sourceUI==dashboard->getName())
                        break;
            dashboard->updateLightState(id);
        }
    }
};