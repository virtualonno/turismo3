#ifndef CORE_MENU_RACE_DB_H
#define CORE_MENU_RACE_DB_H

#include "core/race/race_database.h"
#include "gt3/edition.h"

typedef RaceDataBase MenuRaceDb;

#if GT3_PRESET_GRID_TRACKS_HIDDEN
#define GT3_LOAD_LICENSE_PRESET(catalog, car) \
    (loadCatalogPreset((catalog), 0, (car)) && (!(car)->needsAlternatePreset() || loadCatalogPreset((catalog), 1, (car))))
#else
#define GT3_LOAD_LICENSE_PRESET(catalog, car) loadCatalogPreset((catalog), 0, (car))
#endif

#endif
