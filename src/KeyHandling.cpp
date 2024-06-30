#include "KeyHandling.h"

void KeyHandling::addObserver(Observer* observer) {
    observers.push_back(observer);
}

void KeyHandling::removeObserver(Observer* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void KeyHandling::notify(int key, int scancode, int action, int mods) {
    for (auto& observer : observers ) {
        observer->keyboardEvent(key, scancode, action, mods);
    }
}

void KeyHandling::keyboard_callback(int key, int scancode, int action, int mods) {
    notify(key, scancode, action, mods);
}