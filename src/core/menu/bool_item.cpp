#include "core/menu/object.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"

void *findPageItemResourceTexture(unsigned int a, unsigned int b);

namespace gt2k_menu {

class BoolItem : public Item {
    int (*m_predicate)(void *);
    void *m_context;
    int m_cached;
    int m_static;

public:
    BoolItem(int (*predicate)(void *), void *context, int data, int arg, int isStatic);
    virtual void onDraw();
};

BoolItem::BoolItem(int (*predicate)(void *), void *context, int data, int arg, int isStatic)
    : Item(data, arg), m_predicate(predicate), m_context(context), m_static(isStatic) {
    if (m_static) {
        m_cached = m_predicate(m_context);
    }
}

void BoolItem::onDraw() {
    if (m_static) {
        if (m_cached)
            Item::onDraw();
    } else {
        if (m_predicate(m_context))
            Item::onDraw();
    }
}

BoolItem *createBoolItem(void *context, unsigned int res, int,
                         unsigned int arg, int (*predicate)(void *), int isStatic) {
    int data = reinterpret_cast<int>(findPageItemResourceTexture(res, arg));
    int flag = 0;
    if (isStatic == 1) {
        flag = 1;
    }
    BoolItem *item = new BoolItem(predicate, context, static_cast<int>(arg), data, flag);
    return item;
}

} // namespace gt2k_menu
