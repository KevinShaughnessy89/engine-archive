#ifndef _OBSERVER
#define _OBSERVER

class Observer {
    public:
        virtual void keyboardEvent(int key, int scancode, int action, int mods) {}
        virtual void mouseButtonEvent(int button, int action, int mods) {}
};

#endif