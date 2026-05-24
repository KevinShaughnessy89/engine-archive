#include "core/PrecompiledHeader.hpp"
#ifndef _KEYOBSERVER
#define _KEYOBSERVER
#include "core/KeyHandling.hpp"

class KeyObserver {
   public:
    virtual ~KeyObserver() = default;
    virtual void onKeyEvent(int key, int scancode, int action, int mods) = 0;
    virtual void onContinuousInput(double deltaTime, const KeyHandling& keyHandler) = 0;
};

#endif
