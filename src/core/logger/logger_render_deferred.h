#ifndef GT3_CORE_LOGGER_LOGGER_RENDER_DEFERRED_H
#define GT3_CORE_LOGGER_LOGGER_RENDER_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct LoggerRenderFields {
    unsigned char pad0[0x58];
    int field58;

    void setField58(int value);
};

inline void LoggerRenderFields::setField58(int value) {
    field58 = value;
}

} // namespace gt2k_menu

#endif
