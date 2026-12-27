#ifndef GT3_CORE_MENU_RECORDS_MENU_ARG_TYPE_H
#define GT3_CORE_MENU_RECORDS_MENU_ARG_TYPE_H

#ifndef GT3_CORE_MENU_RECORDS_MENU_ARG_H
namespace gt2k_menu {

class RecordsMenuArg {
public:
    virtual bool hasCarColumn() const = 0;
    virtual int getRecordCount() const = 0;
    virtual bool isValid(int rank) const = 0;
    virtual char *formatRecord(int rank, char *buf) const = 0;
    virtual const char *getDate(int rank) const = 0;
    virtual unsigned int getDriver(int rank) const = 0;
    virtual char *formatCarName(int rank, char *buf) const = 0;
    virtual const char *getCarColor(int rank) const = 0;
    virtual int canEditName(int) const { return 1; }
    virtual void getFlag(int rank) const = 0;
};

} // namespace gt2k_menu
#endif

#endif
