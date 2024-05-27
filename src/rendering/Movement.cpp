#include "Movement.h"

// global boolean that records if this is the first mouse movement, prevents screen jumping around
bool firstMouse = true;
// mouse input variables
float lastX = GLUT_SCREEN_WIDTH / 2;
float movementSpeed = 2;
float lastY = GLUT_SCREEN_HEIGHT / 2;

}




/*void processMouseScroll(float yoffset) {
    
    CameraManager.zoom -= (float)yoffset;
    if (CameraManager.zoom < 1.0f)
        CameraManager.zoom = 1.0f;
    if (CameraManager.zoom > 45.0f)
        CameraManager.zoom = 45.0f;
}*/