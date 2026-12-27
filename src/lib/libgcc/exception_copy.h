#pragma interface "exception_copy.h"

inline std::exception::exception (const std::exception &) { }
inline std::bad_exception::bad_exception (const std::bad_exception &e) : exception (e) { }
inline std::bad_cast::bad_cast (const std::bad_cast &e) : exception (e) { }
inline std::bad_typeid::bad_typeid (const std::bad_typeid &e) : exception (e) { }
