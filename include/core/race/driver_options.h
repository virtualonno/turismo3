#ifndef GT3_CORE_RACE_DRIVER_OPTIONS_H
#define GT3_CORE_RACE_DRIVER_OPTIONS_H

// Each stores one option of the entry at `index`; `organization` is the
// RaceOrganization that owns the entries.
void setDriverAutomatic(unsigned int organization, unsigned int automatic, unsigned int index);
void setDriverTireGrade(unsigned int organization, unsigned int tireGrade, unsigned int index);
void setDriverGhost(unsigned int organization, unsigned int ghost, unsigned int index);
void setDriverHuman(unsigned int organization, unsigned long human, unsigned int index);

#endif
