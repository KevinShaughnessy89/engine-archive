#include "core/PrecompiledHeader.hpp"
#ifndef _OBSERVER
#define _OBSERVER

class MouseObserver {
    public:
        virtual ~MouseObserver() = default;
        virtual void mouseButtonEvent(int button, int action, int mods) {}
        virtual void mouseCursorEvent(double xposIn, double yposIn) {}
};

#endif
