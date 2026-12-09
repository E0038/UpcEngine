#pragma once
#include "Globals.h"
#include "Module.h"

class ModuleUI:public Module
{
public:
    bool init() override;
    void startUIComponents();
};
