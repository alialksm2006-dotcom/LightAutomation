#pragma once 
#include "domain/entities/Light.h"
class IDashboardPort {
    public :
    virtual void updateLightState(int id)=0;
    virtual std::string getName()=0;
};