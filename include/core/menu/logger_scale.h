#ifndef GT3_CORE_MENU_LOGGER_SCALE_H
#define GT3_CORE_MENU_LOGGER_SCALE_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/menu/logger_graph.h"

namespace gt2k_menu {

float getLoggerScale();
inline float LoggerRaceGraph::sectorStart(int index) const { return m_sectorDistances[index]; }
inline float LoggerRaceGraph::sectorEnd(int index) const {
    if (index != m_sectorCount - 1)
        return m_sectorDistances[index + 1];
    return getLoggerScale();
}
inline float LoggerRaceGraph::paddedStart() const { return m_viewStart - m_scale * 5.0f; }
inline float LoggerRaceGraph::paddedEnd() const { return m_viewEnd + m_scale * 5.0f; }
inline float LoggerRaceGraph::cursorWidth() const { return 3.0f / m_scale; }

} // namespace gt2k_menu

#endif
