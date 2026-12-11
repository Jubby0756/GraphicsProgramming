#include "UIRenderer.h"
#include <glm/gtc/matrix_transform.hpp>

#pragma region init

void UIRenderer::init(int screenWidth, int screenHeight)
{
    uiShader.init("../res/ui.vert", "../res/ui.frag");

    GLint linked = GL_FALSE;
    glGetProgramiv(uiShader.getID(), GL_LINK_STATUS, &linked);
    std::cout << "ui shader linked is " << linked << std::endl;

    std::cout << "ui width -> " << screenWidth << "ui height -> " << screenHeight << std::endl;

    //orthographic proj using dimensions
    projection = glm::ortho(
                            0.0f,
                            static_cast<float>(screenWidth),
                            static_cast<float>(screenHeight),
                            0.0f
                            );
    
    //rectangle made from 2 triangles 
    const float vertices[] =
    {
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,

        0.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f
    };

    //initialises gpu buffers
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    //uploads static vertexdata
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    //vertex attributes
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

#pragma endregion

#pragma region rendering

void UIRenderer::begin()//preps openGL state
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    uiShader.Bind();
    glBindVertexArray(vao);
    uiShader.setMat4("projection", projection); 
}

void UIRenderer::drawRectangle(float x, float y, float width, float height, const glm::vec4& colour)
{
    uiShader.setVec2("position", x, y);
    uiShader.setVec2("size", width, height);
    uiShader.setVec4("colour", colour);
    glDrawArrays(GL_TRIANGLES, 0, 6);

}
void UIRenderer::end()//returns openGL
{
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

}
#pragma endregion

#pragma region cleaning up

UIRenderer::~UIRenderer()
{
    if (vbo != 0)
    {
        glDeleteBuffers(1, &vbo);
    }
    if (vao != 0)
    {
        glDeleteVertexArrays(1, &vao);
    }
}

#pragma endregion