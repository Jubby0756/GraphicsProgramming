#pragma once
#include <glm\glm.hpp>
#include <GL\glew.h>
#include <string>
#include "obj_loader.h"

// Task 1: one interleaved vertex. Position, texcoord, normal, packed.
//   position  offset  0  (12 bytes)
//   texCoord  offset 12  ( 8 bytes)
//   normal    offset 20  (12 bytes)
//   stride 32
struct Vertex
{
	glm::vec3 position;
	glm::vec2 texCoord;
	glm::vec3 normal;
};
static_assert(sizeof(Vertex) == 32, "Vertex must be 32 bytes, check the layout");

struct Sphere
{
public:

	Sphere() {}

	Sphere(glm::vec3& pos, float radius)
	{
		this->pos = pos;
	}

	glm::vec3 GetPos() { return pos; }
	float GetRadius() { return radius; }

	void SetPos(glm::vec3 pos)
	{
		this->pos = pos;
	}

	void SetRadius(float radius)
	{
		this->radius = radius;
	}

private:
	glm::vec3 pos;
	float radius;
};

class Mesh
{
public:
	Mesh();
	~Mesh();


	void draw();
	void drawInstanced(unsigned int instanceCount);   // Week 8 task 2: every copy in one call
	void drawIndirect(GLintptr commandOffsetBytes);   // Week 8 extension: arguments come from GL_DRAW_INDIRECT_BUFFER
	unsigned int getIndexCount() { return drawCount; }
	void init(Vertex* vertices, unsigned int numVertices, unsigned int* indices, unsigned int numIndices);
	void loadModel(const std::string& filename);
	void initModel(const IndexedModel& model);
	void updateSphereData(glm::vec3 pos, float radius);
	glm::vec3 getSpherePos() { return meshSphere.GetPos(); }
	float getSphereRadius() { return meshSphere.GetRadius(); }

private:

	Sphere meshSphere;
	GLuint vao;        // DSA vertex array, describes the layout below
	GLuint vbo;        // one buffer, every vertex interleaved
	GLuint ebo;        // index buffer
	unsigned int drawCount; //how much of the vertexArrayObject do we want to draw
};
