#include "MouseHandling.h"

void MouseHandling::addObserver(Observer* observer) {
    observers.push_back(observer);
}

void MouseHandling::removeObserver(Observer* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void MouseHandling::notify(int button, int action, int mods) {
    for (auto* observer : observers) {
        observer->mouseButtonEvent(button, action, mods);
    }
}

void MouseHandling::mouseButton_callback(int button, int action, int mods) {
    notify(button, action, mods);
}