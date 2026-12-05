#pragma once
#include "domain/entities/protocol/Protocol.h"
#include <vector>

class ProtocolTempStore
{
private:
    static std::vector<Protocol> protocols;

    public:
    static Protocol getProtocolByID(int id)
    {
      return Protocol(id," ");
    }
    

};