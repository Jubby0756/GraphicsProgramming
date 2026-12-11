#pragma once
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include "camera.h"

struct Transform
{
public:

#pragma region constructor
	Transform(const glm::vec3& pos = glm::vec3(), const glm::vec3& rot = glm::vec3(), const glm::vec3& scale = glm::vec3(1.0f, 1.0f, 1.0f))
	{
		this->pos = pos;
		this->rot = rot;
		this->scale = scale;
	}
#pragma endregion

#pragma region transform matrices
	//returns pos + rot without visual scale
	inline glm::mat4 GetRigidTransform() const
	{
		const glm::mat4 posMat = glm::translate(pos);

		const glm::mat4 rotX =
			glm::rotate(rot.x, glm::vec3(1.0f, 0.0f, 0.0f));

		const glm::mat4 rotY =
			glm::rotate(rot.y, glm::vec3(0.0f, 1.0f, 0.0f));

		const glm::mat4 rotZ =
			glm::rotate(rot.z, glm::vec3(0.0f, 0.0f, 1.0f));

		return posMat * rotX * rotY * rotZ;
	}

	//returns complete model transform
	inline glm::mat4 GetModel() const
	{
		return GetRigidTransform() * glm::scale(scale);
	}
#pragma endregion

#pragma region getters

	inline glm::vec3* GetPos() { return &pos; } //getters
	inline glm::vec3* GetRot() { return &rot; }
	inline glm::vec3* GetScale() { return &scale; }

#pragma endregion

#pragma region setters

	inline void SetPos(const glm::vec3& pos)
	{
		this->pos = pos;
	}

	inline void SetRot(const glm::vec3& rot)
	{
		this->rot = rot;
	}

	inline void SetScale(const glm::vec3& scale)
	{
		this->scale = scale;
	}

#pragma endregion

protected:
private:

#pragma region private
	glm::vec3 pos;
	glm::vec3 rot;
	glm::vec3 scale;

#pragma endregion
};


