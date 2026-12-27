#include "core/system/race_iop_load_modules.h"
#include "core/system/wheel_driver.h"
#include "gt3/edition_manifest.h"

// The memory card files name their save directory with these.
const char g_mcBaseDir[] = GT3_MC_BASE_DIR;
const char g_mcRegionCode[] = GT3_MC_REGION_CODE;

// The module start-up runs as tables of steps. A step may run another table,
// and an empty step ends one.
const IOPLoadModuleBase::Entry raceModuleTable[] = {
    { (IOPLoadModuleBase::Action)&RaceIOPLoadModules::initMedia, 0 },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(imagePathSteps) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(rebootSteps) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(modulePathSteps) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(clearModules) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(imagePathSteps) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(driverModules) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(modulePathSteps) },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::runTable, reinterpret_cast<const char *>(gameModules) },
    { },
};

const IOPLoadModuleBase::Entry rebootSteps[] = {
    { &IOPLoadModuleBase::initCd, 0 },
    { &IOPLoadModuleBase::rebootIop, GT3_IOP_IMAGE_LOWER },
    { &IOPLoadModuleBase::initCd, 0 },
    { &IOPLoadModuleBase::initFs, 0 },
    { &IOPLoadModuleBase::initIopHeap, 0 },
    { },
};

const IOPLoadModuleBase::Entry driverModules[] = {
    { &IOPLoadModuleBase::loadModule, "sio2man.irx" },
    { &IOPLoadModuleBase::loadModule, "mtapman.irx" },
    { &IOPLoadModuleBase::loadModule, "mcman.irx" },
    { &IOPLoadModuleBase::loadModule, "mcserv.irx" },
    { &IOPLoadModuleBase::loadModule, "padman.irx" },
    { &IOPLoadModuleBase::loadModule, "libsd.irx" },
    { &IOPLoadModuleBase::loadModule, "usbd.irx" },
    { &IOPLoadModuleBase::loadModule, "ilink.irx" },
    { },
};

const IOPLoadModuleBase::Entry clearModules[] = {
    { &IOPLoadModuleBase::loadModule, "memclear.irx" },
    { },
};

const IOPLoadModuleBase::Entry gameModules[] = {
    { (IOPLoadModuleBase::Action)&RaceIOPLoadModules::initSystemDrivers, 0 },
    { &IOPLoadModuleBase::loadModule, "libpdi.irx" },
    { &IOPLoadModuleBase::loadModule, "pdicdvd.irx" },
    { &IOPLoadModuleBase::loadModule, "pdispu2.irx" },
    { &IOPLoadModuleBase::loadModule, "pdistr.irx" },
    { &IOPLoadModuleBase::loadModule, "pdi1394.irx" },
    { &IOPLoadModuleBase::loadModule, "pdiusb.irx" },
    { (IOPLoadModuleBase::Action)&RaceIOPLoadModules::initDriverClients, 0 },
    { },
};

const IOPLoadModuleBase::Entry imagePathSteps[] = {
    { &IOPLoadModuleBase::setPrefix, "cdrom0:\\" },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::setToUpper, reinterpret_cast<const char *>(1) },
    { &IOPLoadModuleBase::setSuffix, ";1" },
    { &IOPLoadModuleBase::clearArgs, 0 },
    { },
};

const IOPLoadModuleBase::Entry modulePathSteps[] = {
    { &IOPLoadModuleBase::setPrefix, "cdrom0:\\" },
    { (IOPLoadModuleBase::Action)&IOPLoadModuleBase::setToUpper, reinterpret_cast<const char *>(1) },
    { &IOPLoadModuleBase::setSuffix, ";1" },
    { &IOPLoadModuleBase::clearArgs, 0 },
    { },
};


RaceIOPLoadModules::RaceIOPLoadModules() {}

RaceIOPLoadModules::~RaceIOPLoadModules() {}

void RaceIOPLoadModules::load() {
    runTable(raceModuleTable);
}

void RaceIOPLoadModules::initMedia() {
    setCdMedia(discMediaType());
}

void initSystemDrivers() {
    initWheelDriver(1);
    initPeripheralDriver__Fi(1);
}

void initDriverClients() {
    wheel::initPool();
    ilink::bindClients();
    pdicdvd::init();
    pdispu2::init();
    pdibgm::init();
    pdimpeg::init();
    pdipipe::init();
}
