#include "Movement.h"

// global boolean that records if this is the first mouse movement, prevents screen jumping around
bool firstMouse = true;
// mouse input variables
float lastX = GLUT_SCREEN_WIDTH / 2;
float movementSpeed = 2;
float lastY = GLUT_SCREEN_HEIGHT / 2;

void handleKeyboardEvent( unsigned char key, int x, int y ) {

    std::cin.sync_with_stdio(true);  // Synchronize with stdio

    switch (key) {
        case GLUT_KEY_UP: {
            std::cout << "moveUp()" << std::endl;
            CameraManager.moveUp();
            break;
        }
        case GLUT_KEY_DOWN: {
            CameraManager.moveDown();
            break;
        }
        case GLUT_KEY_LEFT: { 
            CameraManager.moveLeft();
            break;
        }
        case GLUT_KEY_RIGHT: {
            CameraManager.moveRight();
            break;
        }
    }
}


// processes input received from a mouse input system. Expects the offset value in both the x and y direction.
void handleMouseEvent( int x, int y) {
    
    // keep view center-screened
    glutWarpPointer(GLUT_WINDOW_WIDTH / 2, GLUT_WINDOW_HEIGHT / 2);
    
    if (firstMouse == true) {
        glutSetCursor(GLUT_CURSOR_NONE);
        lastX = x;
        lastY = y;
        firstMouse = false;
    }

    float xoffset = x - lastX;
    float yoffset = lastY - y;

    lastX = x;
    lastY = y;

    xoffset *= CameraManager.getMouseSensitivity();
    yoffset *= CameraManager.getMouseSensitivity();

    CameraManager.yaw   += xoffset;
    CameraManager.pitch += yoffset;

    // make sure that when pitch is out of bounds, screen doesn't get flipped
    if (CameraManager.getPitch() > 89.0f)
        CameraManager.setPitch(89.0f);
    if (CameraManager.getPitch() < -89.0f)
        CameraManager.setPitch(-89.0f);

    // update Front, Right and Up Vectors using the updated Euler angles
    CameraManager.updateCameraVectors();
    CameraManager.recalculateViewMatrix();
}

/*void processMouseScroll(float yoffset) {
    
    CameraManager.zoom -= (float)yoffset;
    if (CameraManager.zoom < 1.0f)
        CameraManager.zoom = 1.0f;
    if (CameraManager.zoom > 45.0f)
        CameraManager.zoom = 45.0f;
}*/