#ifndef _KEYOBSERVER
#define _KEYOBSERVER
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"

class KeyObserver {
    public:
        virtual ~KeyObserver() = default;
        virtual void onKeyEvent(int key, int scancode, int action, int mods) = 0;
        virtual void onContinuousInput(float deltaTime, const KeyHandling& keyHandler) = 0;
};

#endif