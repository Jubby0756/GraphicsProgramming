#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "Shader.h"

class UIRenderer
{
private:

///////// PRIVATE ///////////////////

#pragma region uiShader

    Shader uiShader;//used for rendering 2d ui elements

#pragma endregion

#pragma region gpu buffers

    //renders rectangle geom
    GLuint vao = 0;
    GLuint vbo = 0;

#pragma endregion

#pragma region ui projection

    glm::mat4 projection;//orthographic proj, renders screen space

#pragma endregion

public:

///////// PUBLIC ///////////////////

#pragma region init 

    void init(int screenWidth, int screenHeight);//init ui resources

#pragma endregion

#pragma region ui rendering

    void begin();
    void drawRectangle(float x, float y, float width, float height, const glm::vec4& colour);//darws
    void end();

#pragma endregion

#pragma region resuorce cleanup

    ~UIRenderer();

#pragma endregion
};
