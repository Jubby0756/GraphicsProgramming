#pragma once
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

struct Camera
{
public:

///////// PUBLIC ///////////////////

#pragma region constructor + initialise

    Camera()
    {
        //
    }

    void initCamera(const glm::vec3& pos, float fov, float aspect, float nearClip, float farClip)
    {
        this->pos = pos;
        this->forward = glm::vec3(0.0f, 0.0f, 1.0f);
        this->up = glm::vec3(0.0f, 1.0f, 0.0f);
        this->projection = glm::perspective(fov, aspect, nearClip, farClip);
        pitchAngle = 0.0f;
    }

#pragma endregion

#pragma region camera getters :p

    glm::vec3 getPos() const
    {
        return pos;
    }

    //returns cameras forward direction ---->
    glm::vec3 getForward() const
    {
        return forward;
    }

    //returns camerass up direction ^^^^
    glm::vec3 getUp() const
    {
        return up;
    }

    inline glm::mat4 getViewProjection() const
    {
        return projection * glm::lookAt(pos, pos + forward, up);
    }

    inline glm::mat4 getProjection() const
    {
        return projection;
    }

    inline glm::mat4 getView() const
    {
        return glm::lookAt(pos, pos + forward, up);
    }

#pragma endregion

#pragma region camera positioning

    //sets cameras pos + orientation for portal rendering and teleportation
    void setPose(
                const glm::vec3& position,
                const glm::vec3& forwardDirection,
                const glm::vec3& upDirection)
    {
        pos = position;
        forward = glm::normalize(forwardDirection);
        //this rebuilds parpendicular camera dir vectors
        const glm::vec3 right = glm::normalize(glm::cross(upDirection, forward));
        up = glm::normalize(glm::cross(forward, right));
        //and this updates pitch tracking to match the transformed orientation
        pitchAngle = glm::asin(glm::clamp(forward.y, -1.0f, 1.0f));
    }
    //points the camera towards a position in the scene
    void setLook(glm::vec3 modelPos)
    {
        forward = glm::vec3(glm::normalize(modelPos - pos));
        pitchAngle = glm::asin(forward.y);
    }
    //allows custom projection matrices
    void setProjection(const glm::mat4& newProjection)
    {
        projection = newProjection;
    }

#pragma endregion

#pragma region cameras movement

    //moves camera forward
    void MoveForward(float amt)
    {
        pos += forward * amt;
    }
    //moves sideways
    void MoveRight(float amt)
    {
        pos += glm::cross(up, forward) * amt;
    }
    //moves camera up + down the yaxis
    void MoveVertical(float amt)
    {
        pos.y += amt;
    }

#pragma endregion

#pragma region cameras rotation 

    //vertical rot with pitch limit
    void Pitch(float angle)
    {
        const float maxPitch = glm::radians(89.0f);
        //stops camera from rotating beyond its pitch limit
        float newPitch = glm::clamp(pitchAngle + angle, -maxPitch, maxPitch);
        angle = newPitch - pitchAngle;
        pitchAngle = newPitch;
        glm::vec3 right = glm::normalize(glm::cross(up, forward));
        forward = glm::vec3(glm::normalize(glm::rotate(angle, right) * glm::vec4(forward, 0.0)));
        up = glm::normalize(glm::cross(forward, right));
    }
    //horizontal rot around the world y axis
    void RotateY(float angle)
    {
        static const glm::vec3 UP(0.0f, 1.0f, 0.0f);
        glm::mat4 rotation = glm::rotate(angle, UP);
        forward = glm::vec3(glm::normalize(rotation * glm::vec4(forward, 0.0)));
        up = glm::vec3(glm::normalize(rotation * glm::vec4(up, 0.0)));
    }

#pragma endregion

private:

///////// PRIVATE ///////////////////

#pragma region cameras transformation data

    glm::mat4 projection;
    glm::vec3 pos;
    glm::vec3 forward;
    glm::vec3 up;

#pragma endregion

#pragma region pitchAngle

    float pitchAngle = 0.0f;//tracks vertical camera rot

#pragma endregion
};
