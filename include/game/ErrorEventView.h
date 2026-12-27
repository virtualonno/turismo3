#ifndef INCLUDE_GAME_ERROREVENTVIEW_H
#define INCLUDE_GAME_ERROREVENTVIEW_H

#ifdef __GNUG__
#pragma interface
#endif

struct RaceErrorSource;
struct RaceError {
    short next;
    short frames;
    int code;
};

struct ErrorEventView {
    struct RaceError errors[1];
    int active, available;
    int x, y;
#ifdef __cplusplus
    ErrorEventView();
    virtual ~ErrorEventView();
    void clear();
    void setPosition(int, int);
    void flush(RaceErrorSource *);
    void tick();
    void collect(RaceErrorSource *);
    void discard(RaceErrorSource *);
    RaceError *find(int);
    RaceError *acquire();
#else
    struct ErrorEventView_vtbl *vt;
#endif
};

#endif
