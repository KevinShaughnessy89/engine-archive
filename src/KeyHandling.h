#ifndef _KEYHANDLING
#define _KEYHANDLING

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/Observer.h"

class KeyHandling {
  public:
    void addObserver(Observer* observer);
    void removeObserver(Observer* observer);
    void notify(int key, int scancode, int action, int mods);
    void keyboard_callback(int key, int scancode, int action, int mods);

  private:
    std::vector<Observer*> observers;
};

#endif