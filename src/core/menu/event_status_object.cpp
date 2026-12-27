#include "event_button_mark.h"
#include "core/garage/course_catalog.h"
#include "core/garage/course_ranks.h"
#include "core/garage/record_data.h"
#include "core/menu/label_color.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/race_database.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdistd_print_format.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/event_status_object.h"

const char *raceCategoryName(RaceDatabaseView *db, unsigned long key);

extern "C" {
unsigned int strlen(const char *s);
int sscanf(const char *str, const char *fmt, ...);
}

namespace gt2k_menu {

EventStatusObject::EventStatusObject(int data, const char *courseName, const void *arg)
    : Item(data, 0),
      m_courseName(courseName),
      m_startIndex(0),
      m_endIndex(0),
      m_count(0),
      m_isReverse(0) {
    char name[64];
    for (int i = 0; i < 6; ++i) {
        pdistd::sprintf(name, "mark_%d", i + 1);
        m_marks[i] = new Item(name, arg);
        m_marks[i]->m_posY.setPosition(m_posY.getPosition());
    }
    m_frame = new Item("frame", arg);
    m_frame->m_posY.setPosition(m_posY.getPosition());
    m_frameArrow = new Item("frame_arrow", arg);
    m_frameArrow->m_posY.setPosition(m_posY.getPosition());

    if (m_courseName != 0) {
        int len = strlen(m_courseName);
        strcpy(name, m_courseName);
        int prefixLen = len - 2;
        char *tail = &name[prefixLen];
        sscanf(tail, "%02d", &m_startIndex);
        *tail = 0;
        int idx = m_startIndex;
        char candidate[64];
        while (idx < 256) {
            pdistd::sprintf(candidate, "%s%02d", name, idx);
            if (!reinterpret_cast<CourseCatalog *>(getCourseDatabase())->contains(candidate)) {
                break;
            }
            ++idx;
        }
        m_endIndex = idx;
        m_count = idx - m_startIndex;
        if (m_courseName[len - 4] == '0' && m_courseName[len - 3] == '0') {
            m_isReverse = 0;
        } else {
            m_isReverse = 1;
        }
    }
}

EventStatusObject::~EventStatusObject() {
    Item *item;
    for (int i = 0; i < 6; ++i) {
        if (m_marks[i]) {
            item = m_marks[i];
            m_marks[i] = 0;
            delete item;
        }
    }
    item = m_frame;
    m_frame = 0;
    delete item;
    item = m_frameArrow;
    m_frameArrow = 0;
    delete item;
}

void EventStatusObject::onUpdate() {
    for (int i = 0; i < 6; ++i) {
        if (m_marks[i])
            m_marks[i]->onUpdate();
    }
    if (m_frame)
        m_frame->onUpdate();
    if (m_frameArrow)
        m_frameArrow->onUpdate();
}

void EventStatusObject::onDraw() {
    if (!m_courseName || !m_count || !m_frame || !m_frameArrow) {
        return;
    }
    CourseRanks *ranks = reinterpret_cast<CourseRanks *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x23510);
    char prefix[64];
    strcpy(prefix, m_courseName);
    prefix[strlen(prefix) - 2] = 0;
    if (m_isReverse) {
        float totalW = (m_frame->m_scaleX + m_frame->m_scaleX) + m_frameArrow->m_scaleX * (m_count - 1);
        float x = getGlobalX() - totalW * 0.5f;
        x += m_frame->m_scaleX * 0.5f;
        Item *mark = 0;
        int r = ranks->rankFor(reinterpret_cast<int>(m_courseName));
        if (r != 8) {
            mark = m_marks[r];
        }
        m_frame->m_posX.setPosition(x);
        m_frame->onDraw();
        if (mark != 0) {
            mark->m_posX.setPosition(x);
            mark->onDraw();
        }
        x += m_frame->m_scaleX * 1.5f;
        float arrowOffset = (m_frameArrow->m_scaleX - m_frame->m_scaleX) * 0.5f;
        char buf[64];
        for (int i = m_startIndex + 1; i < m_endIndex; ++i) {
            Item *slot = (i == m_endIndex - 1) ? m_frame : m_frameArrow;
            x += slot->m_scaleX * 0.5f;
            pdistd::sprintf(buf, "%s%02d", prefix, i);
            Item *m = 0;
            int rank = ranks->rankFor(reinterpret_cast<int>(buf));
            if (rank != 8) {
                m = m_marks[rank];
            }
            slot->m_posX.setPosition(x);
            slot->onDraw();
            if (m != 0) {
                m->m_posX.setPosition((i == m_endIndex - 1) ? x : x - arrowOffset);
                m->onDraw();
            }
            x += slot->m_scaleX * 0.5f;
        }
    } else {
        float gap = 8.0f;
        float totalW = m_frame->m_scaleX * m_count + (m_count * gap) * 0.5f;
        float x = getGlobalX() - totalW * 0.5f;
        char buf[64];
        for (int i = m_startIndex; i < m_endIndex; ++i) {
            x += m_frame->m_scaleX * 0.5f;
            pdistd::sprintf(buf, "%s%02d", prefix, i);
            Item *mark = 0;
            int r = ranks->rankFor(reinterpret_cast<int>(buf));
            if (r != 8) {
                mark = m_marks[r];
            }
            m_frame->m_posX.setPosition(x);
            m_frame->onDraw();
            if (mark != 0) {
                mark->m_posX.setPosition(x);
                mark->onDraw();
            }
            x += m_frame->m_scaleX * 0.5f;
            x += gap;
        }
    }
}

struct MarkLayout {
    char layout[76];
    float depth;
};

EventStatusButtonObject::EventStatusButtonObject(void *rect, EventEntry *button, void *resources)
    : entry(button), mark(0), category(0) {
    const char *course = button->course;
    CourseRanks *ranks = reinterpret_cast<CourseRanks *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x23510);
    int rank = ranks->rankFor(reinterpret_cast<int>(course));
    if (rank != 8) {
        char name[64];
        pdistd::sprintf(name, "mark_%d", rank + 1);
        mark = new Item(name, resources);
    }
    {
        ScopedRaceDb db;
        if (db.select(carDatabaseKey(course))) {
            RaceDatabaseView *view = reinterpret_cast<RaceDatabaseView *>(&db);
            const char *name = raceCategoryName(view, view->categoryId);
            category = new Item(name, resources);
        }
    }
    m_priority = static_cast<MarkLayout *>(rect)->depth;
}

EventStatusButtonObject::~EventStatusButtonObject() {
    Item *item = mark;
    mark = 0;
    delete item;
    item = category;
    category = 0;
    delete item;
}

void EventStatusButtonObject::onUpdate() {
    if (mark)
        mark->onUpdate();
    if (category)
        category->onUpdate();
}

static inline void setMarkColor(Item *label, unsigned color) {
    *reinterpret_cast<LabelColor *>(label->m_colors[0]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[1]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[2]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[3]) = LabelColor(color);
}

void EventStatusButtonObject::onDraw() {
    if (mark) {
        float x = mark->m_posX.getPosition();
        float y = mark->m_posY.getPosition();
        mark->m_posX.setPosition(entry->x - entry->m_scaleX * 0.5f + x);
        mark->m_posY.setPosition(entry->y - entry->m_scaleY * 0.5f + y);
        if (entry->selected)
            setMarkColor(mark, 0x80808080);
        else
            setMarkColor(mark, 0x80404040);
        mark->onDraw();
        mark->m_posX.setPosition(x);
        mark->m_posY.setPosition(y);
    }
    if (category) {
        float x = category->m_posX.getPosition();
        float y = category->m_posY.getPosition();
        category->m_posX.setPosition(entry->x - entry->m_scaleX * 0.5f + x);
        category->m_posY.setPosition(entry->y - entry->m_scaleY * 0.5f + y);
        if (entry->selected)
            setMarkColor(category, 0x80808080);
        else
            setMarkColor(category, 0x80404040);
        category->onDraw();
        category->m_posX.setPosition(x);
        category->m_posY.setPosition(y);
    }
}

} // namespace gt2k_menu
