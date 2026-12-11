#include "Portal.h"

#pragma region init

void Portal::init(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale)
{
    //loads portal vert + frag shaders
    portalShader.init(
        "../res/portal.vert",
        "../res/portal.frag"
    );

    //portal geometry (3 floats for pos, 2 floats for uv)
    const float vertices[] =
    {
        //triangle no 1 :)
        -0.5f, -0.5f, 0.0f,   0.0f, 0.0f,
         0.5f, -0.5f, 0.0f,   1.0f, 0.0f,
         0.5f,  0.5f, 0.0f,   1.0f, 1.0f,
         //triangle no 2 :)
         -0.5f, -0.5f, 0.0f,   0.0f, 0.0f,
          0.5f,  0.5f, 0.0f,   1.0f, 1.0f,
         -0.5f,  0.5f, 0.0f,   0.0f, 1.0f
    };

    //initialise da gpu buffers
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    //uploads static vertex data to gpu
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    //attribute 0 ----> vertex pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    //attribute 1 -------> uv coords
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //unbind buffers
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    //initialise portal transforms
    portalTransform.SetPos(position);
    portalTransform.SetRot(rotation);
    portalTransform.SetScale(scale);
}
#pragma endregion

#pragma region draw

void Portal::draw(
                        const Camera& camera,
                        float time,
                        GLuint portalTexture,
                        int screenWidth,
                        int screenHeight)
{
    //bind + update tranform data
    portalShader.Bind();
    portalShader.Update(portalTransform, camera);
    //passes animation settings to shader :D
    portalShader.setFloat("time", time);
    portalShader.setFloat("animationSpeed", animationSpeed);
    portalShader.setFloat("distortionStrength", distortionStrength);
    //passes display res
    portalShader.setVec2("screenResolution", static_cast<float>(screenWidth), static_cast<float>(screenHeight));
    //binds 2nd camera framebuffer texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, portalTexture);
    //assign texture unit to portal
    portalShader.setInt("portalTexture", 0);
    //keeps prev culling state
    const GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);
    //allow portal to be seen ON BOTH SIDES
    glDisable(GL_CULL_FACE);
    //renders 2 triangles
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    //unbinds texture
    glBindTexture(GL_TEXTURE_2D, 0);
    //restore previous culling state
    if (cullingEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
    else
    {
        glDisable(GL_CULL_FACE);
    }
}

#pragma endregion

#pragma region resource cleanup

Portal::~Portal()
{
    //releases vertex buffer

    if (vbo != 0)
    {
        glDeleteBuffers(1, &vbo);
    }

    //releases vertex array

    if (vao != 0)
    {
        glDeleteVertexArrays(1, &vao);
    }
}

#pragma endregion
