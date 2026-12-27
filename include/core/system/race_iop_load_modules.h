#ifndef CORE_SYSTEM_RACE_IOP_LOAD_MODULES_H
#define CORE_SYSTEM_RACE_IOP_LOAD_MODULES_H

#include "core/system/iop_load_module.h"

extern int discMediaType();
extern const char g_mcBaseDir[];
extern const char g_mcRegionCode[];
extern const IOPLoadModuleBase::Entry raceModuleTable[];
extern const IOPLoadModuleBase::Entry rebootSteps[];
extern const IOPLoadModuleBase::Entry driverModules[];
extern const IOPLoadModuleBase::Entry clearModules[];
extern const IOPLoadModuleBase::Entry gameModules[];
extern const IOPLoadModuleBase::Entry imagePathSteps[];
extern const IOPLoadModuleBase::Entry modulePathSteps[];

extern "C" void initPeripheralDriver__Fi(int flag);
namespace wheel { void initPool(); }
namespace ilink { void bindClients(); }
namespace pdicdvd { void init(); }
namespace pdispu2 { void init(); }
namespace pdibgm { void init(); }
namespace pdimpeg { void init(); }
namespace pdipipe { void init(); }

class RaceIOPLoadModules : public IOPLoadModuleBase {
public:
    RaceIOPLoadModules();
    virtual ~RaceIOPLoadModules();
    virtual void load();
    void initMedia();
    // Steps of the start-up table; neither uses the object.
    void initSystemDrivers() __asm__("initSystemDrivers__Fv");
    void initDriverClients() __asm__("initDriverClients__Fv");
    void initialize(int hot);
};

#endif
