#include "Model.h"

/*Model::Model( int numVertices ) {

    vertices = new GLfloat[numVertices];
    modelMatrix = glm::mat4(1.0f);
    loadVertexArray();
}

void Model::loadVertexArray() {

    GLfloat tempVertices[] = {-1.0f,-1.0f,-1.0f,
                              -1.0f,-1.0f, 1.0f,
                              -1.0f, 1.0f, 1.0f };

    for (int i = 0; i < 9; i++) {
        vertices[i] = tempVertices[i];
    }
}*/

/*void Model::loadVertexBuffer() {
    GLuint VBO;
    glGenBuffers( 1, &VBO );
    glBindBuffer( GL_ARRAY_BUFFER, VBO );
    glBufferData( GL_ARRAY_BUFFER, sizeof(*vertices), vertices, GL_STATIC_DRAW );

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(
        0,                                // attribute. No particular reason for 1, but must match the layout in the shader.
        3,                                // size
        GL_float,                         // type
        GL_FALSE,                         // normalized?
        0,                                // stride
        (void*)0                          // array buffer offset
);
}*/