#include "EventHandling.h"
#include "Movement.h"

void keyPressed( unsigned char key, int x, int y ) {
    processKeyboard(key, x, y);
}

void mouseMoveEvent( int x, int y ) {
    mouseMovement(x,y); // EventHandling function
}
