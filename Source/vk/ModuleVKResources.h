#pragma once
#include "Globals.h"
#include "Module.h"

class ModuleVKResources : public Module {

    public:
    bool init() override;
    bool cleanUp() override;
    private:

};
