/* Eight-byte type_info records live in small common in constructor order;
   the generated __tf functions initialize them on first use. */

#define ROOT_TYPE(name) int name[2] __attribute__((section(".sbss"), aligned(8))) = {0}

ROOT_TYPE(__ti13FileName_Base);
ROOT_TYPE(__tiQ211ImageLoader6Source);
ROOT_TYPE(__tiQ26pdistd9Allocator);
ROOT_TYPE(__tiQ26pdistd21PrintFormatTargetBase);
ROOT_TYPE(__tiQ24GZIP11InflateBase);
ROOT_TYPE(__ti9exception);
ROOT_TYPE(__ti9type_info);
