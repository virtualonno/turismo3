#ifndef GT3_CORE_LOGGER_LOGGER_INPUT_DEFERRED_H
#define GT3_CORE_LOGGER_LOGGER_INPUT_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

inline void LoggerControlFields::setFieldE44(int value) {
    fieldE44 = value;
}

inline int LoggerControlFields::getFieldE44() const {
    return fieldE44;
}

inline void LoggerControlFields::setField2E4(int value) {
    field2E4 = value;
}

} // namespace gt2k_menu

#endif
