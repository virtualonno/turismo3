#ifndef CORE_RACE_GAME_OBJECT_H
#define CORE_RACE_GAME_OBJECT_H

class GameObjectController;
class RenderContext;

class GameObject {
public:
    GameObject();
#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual void destroySlot(int flags);
#else
    virtual ~GameObject();
#endif
    virtual void update();
    virtual void draw(RenderContext *context);
    virtual void v04();
};

class GameObjectList : public GameObject {
    friend class GameObjectController;
    int linked;
    int priority;
    GameObjectController *controller;
    GameObjectList *previous;
    GameObjectList *next;
    GameObject *object;
    static GameObjectController *defaultController;
public:
    GameObjectList(GameObject *object, GameObjectController *controller);
    virtual ~GameObjectList();
    virtual void update();
    virtual void draw(RenderContext *context);
    virtual void link();
    virtual void unlink();
    void setPriority(int pri);
    static void setDefaultController(GameObjectController *controller) { defaultController = controller; }
};

class GameObjectController : public GameObjectList {
    friend class GameObjectList;
    GameObjectList *first;
public:
    GameObjectController();
    virtual ~GameObjectController();
    virtual void update();
    virtual void draw(RenderContext *context);
    GameObjectList *getFirst() const;
    void setFirst(GameObjectList *list);
};

#endif
