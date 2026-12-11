#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "Shader.h"
#include "transform.h"
#include "Camera.h"

class Portal
{
private:

///////// PRIVATE ///////////////////

#pragma region portals resources

    //shader + tranform data for both portals
    Shader portalShader;
    Transform portalTransform;

#pragma endregion

#pragma region gpu buffers

    //gpu buffers for rendering portal quad
    GLuint vao = 0;
    GLuint vbo = 0;

#pragma endregion

#pragma region animation settings XD

    //controls portal shader animation
    float animationSpeed = 1.0f;
    //controls portals distrotion strength
    float distortionStrength = 3.0f;

#pragma endregion

public:

///////// PUBLIC ///////////////////

#pragma region init

    void init(
                    const glm::vec3& position,
                    const glm::vec3& rotation,
                    const glm::vec3& scale
            );

#pragma endregion

#pragma region getters

    //returns portals pos and rot matrix
    glm::mat4 getRigidTransform() const
    {
        return portalTransform.GetRigidTransform();
    }

#pragma endregion

#pragma region draw

    void draw(
                const Camera& camera,
                float time,
                GLuint portalTexture,
                int screenWidth,
                int screenHeight
                    );
#pragma endregion

#pragma region  cleanup

    //DECONSTRUCTOR releases portals gpu buffers
    ~Portal();

#pragma endregion
};
