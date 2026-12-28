#ifndef GT3_CORE_LOGGER_LOGGER_INPUT_DEFERRED_H
#define GT3_CORE_LOGGER_LOGGER_INPUT_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

inline void LoggerControlFields::setFieldE44(int value) {
    pageIndex = value;
}

inline int LoggerControlFields::getFieldE44() const {
    return pageIndex;
}

inline void LoggerControlFields::setField2E4(int value) {
    replayView = value;
}

} // namespace gt2k_menu

#endif
