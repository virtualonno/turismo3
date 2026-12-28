#ifndef IOP_VBLANK_H
#define IOP_VBLANK_H

#define VB_START 0
#define VB_END   1

extern int WaitVblank(void);
extern int RegisterVblankHandler(int startend, int priority,
                                 int (*handler)(void *), void *common);
extern int ReleaseVblankHandler(int startend, int (*handler)(void *));

#endif /* IOP_VBLANK_H */
