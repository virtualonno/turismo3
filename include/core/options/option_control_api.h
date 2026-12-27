#ifndef GT3_CORE_OPTIONS_OPTION_CONTROL_API_H
#define GT3_CORE_OPTIONS_OPTION_CONTROL_API_H

extern "C" void updateControl(void *page);

void allocShortmenuHeap(void *heap, int size);
void freeShortmenuHeap();

namespace gt2k_menu {

extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

int loadControlPage(void *page, const void *path);
void unloadControlPage(void *page);
void initLoggerRender();

} // namespace gt2k_menu

#endif
