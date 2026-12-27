#ifndef GT3_LOADER_FRAMES_H
#define GT3_LOADER_FRAMES_H

/* collect2's inputs: startup hooks and exception frames exported by
   the loader's C++ objects. Only their addresses enter the tables. */
typedef void entry_pt(void);

extern entry_pt _GLOBAL_$I$_$_13FileName_Base;
extern entry_pt _GLOBAL_$I$_6pdistd$heapBase;
extern entry_pt _GLOBAL_$D$_$_13FileName_Base;
extern entry_pt _GLOBAL_$D$_6pdistd$heapBase;

extern int _GLOBAL_$F$_$_Q24Boot11ImageChoice;
extern int _GLOBAL_$F$_4Boot$padBuffer;
extern int _GLOBAL_$F$_4Boot$displaySemaphore;
extern int _GLOBAL_$F$_$_Q211ImageLoader6Buffer;
extern int _GLOBAL_$F$compareDigest__6SHA512PCUlT1;
extern int _GLOBAL_$F$_$_13FileName_Base;
extern int _GLOBAL_$F$loaderCoreNoopFirst;
extern int _GLOBAL_$F$__Q211ImageLoader10HostSource;
extern int _GLOBAL_$F$__Q211ImageLoader10DiskSource;
extern int _GLOBAL_$F$formatted__Q211ImageLoader11MCardSourceUiUi;
extern int _GLOBAL_$F$discProduct;
extern int _GLOBAL_$F$readHostFile__11ImageLoaderPCcPUcUiUi;
extern int _GLOBAL_$F$_$_10BigIntBody;
extern int _GLOBAL_$F$_$_10Montgomery;
extern int _GLOBAL_$F$gcd__FRC6BigIntT0;
extern int _GLOBAL_$F$addMagnitude__10BigIntBodyRC10BigIntBody;
extern int _GLOBAL_$F$subtractMagnitude__10BigIntBodyRC10BigIntBody;
extern int _GLOBAL_$F$multiply__10BigIntBodyRC10BigIntBodyT1Ui;
extern int _GLOBAL_$F$divide__10BigIntBodyRC10BigIntBodyT1R10BigIntBody;
extern int _GLOBAL_$F$halve__10BigIntBody;
extern int _GLOBAL_$F$doubleValue__10BigIntBody;
extern int _GLOBAL_$F$_6pdistd$heapBase;
extern int _GLOBAL_$F$crc32__4GZIPPCUcUi;
extern int _GLOBAL_$F$__Q26pdistd9AllocatorUi;
extern int _GLOBAL_$F$__Q26pdistd11PrintTargetPcUi;
extern int _GLOBAL_$F$__Q26pdistd21PrintFormatTargetBase;
extern int _GLOBAL_$F$_6pdistd$decimalPowers;
extern int _GLOBAL_$F$__default_terminate;
extern int _GLOBAL_$F$terminate__Fv;
extern int _GLOBAL_$F$_$_9type_info;
extern int _GLOBAL_$F$before__C9type_infoRC9type_info;
extern int _GLOBAL_$F$set_new_handler__FPFv_v;

extern entry_pt __main;

#endif
