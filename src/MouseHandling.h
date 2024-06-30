#ifndef _MOUSEHANDLING
#define _MOUSEHANDLING

#include "/home/kevinshaughnessy89/engine/src/Observer.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class MouseHandling : public Observer {

    public:
        void mouseButton_callback(int button, int action, int mods);
        void addObserver(Observer* observer);
        void removeObserver(Observer* observer);
        void notify(int button, int action, int mods);
        
    private:
    std::vector<Observer*> observers;
};

#endif