#ifndef GT3_CORE_MENU_RECORDS_MENU_ARG_H
#define GT3_CORE_MENU_RECORDS_MENU_ARG_H

#include "core/garage/game_status_view.h"

namespace gt2k_menu {

class RecordsMenuArg {
public:
    virtual bool hasCarColumn() const = 0;
    virtual int getRecordCount() const = 0;
    virtual bool isValid(int rank) const = 0;
    virtual char *formatRecord(int rank, char *buf) const = 0;
    // Retain the existing slot labels. The record backends identify these
    // as car code, date, formatted car, driver name, edit check and erase.
    virtual const char *getDate(int rank) const = 0;
    virtual unsigned int getDriver(int rank) const = 0;
    virtual char *formatCarName(int rank, char *buf) const = 0;
    virtual const char *getCarColor(int rank) const = 0;
#if defined(RECORDS_MENU_ARG_OWNER) || defined(GT3_EMIT_RECORDS_MENU_ARG_RTTI)
    virtual int canEditName(int) const { return 1; }
#else
    virtual int canEditName(int rank) const;
#endif
    virtual void getFlag(int rank) const = 0;
};

class RecordsMenuArgCompulsory : public RecordsMenuArg {
protected:
    int m_courseIndex;

public:
#ifdef RECORDS_MENU_ARG_OWNER
    explicit RecordsMenuArgCompulsory(int courseIndex) : m_courseIndex(courseIndex) {}

    virtual bool hasCarColumn() const { return false; }
#else
    explicit RecordsMenuArgCompulsory(int courseIndex);

    virtual bool hasCarColumn() const;
#endif
    virtual int getRecordCount() const;
    virtual bool isValid(int rank) const;
    virtual char *formatRecord(int rank, char *buf) const;
    virtual const char *getDate(int rank) const;
    virtual unsigned int getDriver(int rank) const;
    virtual char *formatCarName(int rank, char *buf) const;
    virtual const char *getCarColor(int rank) const;
    virtual int canEditName(int rank) const;
    virtual void getFlag(int rank) const;
};

class RecordsMenuArgFreeTT : public RecordsMenuArg {
protected:
    char m_courseName[64];

public:
    explicit RecordsMenuArgFreeTT(const char *courseName);

#ifdef RECORDS_MENU_ARG_OWNER
    virtual bool hasCarColumn() const { return true; }
#else
    virtual bool hasCarColumn() const;
#endif
    virtual int getRecordCount() const;
    virtual bool isValid(int rank) const;
    virtual char *formatRecord(int rank, char *buf) const;
    virtual const char *getDate(int rank) const;
    virtual unsigned int getDriver(int rank) const;
    virtual char *formatCarName(int rank, char *buf) const;
    virtual const char *getCarColor(int rank) const;
    virtual void getFlag(int rank) const;
};

class RecordsMenuArgLicense : public RecordsMenuArg {
protected:
    int m_category;
    int m_testIndex;

public:
#ifdef RECORDS_MENU_ARG_OWNER
    RecordsMenuArgLicense(int category, int testIndex)
        : m_category(category), m_testIndex(testIndex) {}

    virtual bool hasCarColumn() const { return false; }
#else
    RecordsMenuArgLicense(int category, int testIndex);

    virtual bool hasCarColumn() const;
#endif
    virtual int getRecordCount() const;
    virtual bool isValid(int rank) const;
    virtual char *formatRecord(int rank, char *buf) const;
    virtual const char *getDate(int rank) const;
    virtual unsigned int getDriver(int rank) const;
    virtual char *formatCarName(int rank, char *buf) const;
    virtual const char *getCarColor(int rank) const;
    virtual void getFlag(int rank) const;
};

class RecordsMenuArgMachinetest : public RecordsMenuArg {
public:
#ifdef RECORDS_MENU_ARG_OWNER
    virtual bool hasCarColumn() const { return true; }
    RecordsMenuArgMachinetest() {}
#else
    RecordsMenuArgMachinetest();

    virtual bool hasCarColumn() const;
#endif
    virtual int getRecordCount() const;
};

class RecordsMenuArg_0_400 : public RecordsMenuArgMachinetest {
public:
#ifdef RECORDS_MENU_ARG_OWNER
    RecordsMenuArg_0_400() {}
#else
    RecordsMenuArg_0_400();
#endif

    virtual bool isValid(int rank) const;
    virtual char *formatRecord(int rank, char *buf) const;
    virtual const char *getDate(int rank) const;
    virtual unsigned int getDriver(int rank) const;
    virtual char *formatCarName(int rank, char *buf) const;
    virtual const char *getCarColor(int rank) const;
    virtual void getFlag(int rank) const;
};

class RecordsMenuArg_0_1000 : public RecordsMenuArgMachinetest {
public:
#ifdef RECORDS_MENU_ARG_OWNER
    RecordsMenuArg_0_1000() {}
#else
    RecordsMenuArg_0_1000();
#endif

    virtual bool isValid(int rank) const;
    virtual char *formatRecord(int rank, char *buf) const;
    virtual const char *getDate(int rank) const;
    virtual unsigned int getDriver(int rank) const;
    virtual char *formatCarName(int rank, char *buf) const;
    virtual const char *getCarColor(int rank) const;
    virtual void getFlag(int rank) const;
};

class RecordsMenuArgMaxSpeed : public RecordsMenuArgMachinetest {
public:
#ifdef RECORDS_MENU_ARG_OWNER
    RecordsMenuArgMaxSpeed() {}
#else
    RecordsMenuArgMaxSpeed();
#endif

    virtual bool isValid(int rank) const;
    virtual char *formatRecord(int rank, char *buf) const;
    virtual const char *getDate(int rank) const;
    virtual unsigned int getDriver(int rank) const;
    virtual char *formatCarName(int rank, char *buf) const;
    virtual const char *getCarColor(int rank) const;
    virtual void getFlag(int rank) const;
};

} // namespace gt2k_menu

#endif
