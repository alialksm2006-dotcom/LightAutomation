#pragma once
#include "ports/IRepoPort.h"
#include "ports/ILightExecuteConnection.h"
#include <TelnetStream.h>
#include "ports/IDashboardPort.h"
#include "adapters/data_manager/LightTempStore.h"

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
            if(light->getState()) return ;
            light->turnOn();

            

        for(auto *dashboard : dashboards)
        {
            if(sourceUI==dashboard->getName())
                        break;
            dashboard->updateLightState(id);
        }
    }
};