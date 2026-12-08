#include "Mesh.h"
#include <vector>
#include <cstddef> // offsetof

// Attribute index is what the shader sees (layout location 0, 1, 2).
// Binding slot 0 is the one vertex buffer every attribute reads from.
static const GLuint VERTEX_BINDING_SLOT = 0;

void Mesh::init(Vertex* vertices, unsigned int numVertices, unsigned int* indices, unsigned int numIndices)
{
	IndexedModel model;

	for (unsigned int i = 0; i < numVertices; i++)
	{
		model.positions.push_back(vertices[i].position);
		model.texCoords.push_back(vertices[i].texCoord);
		model.normals.push_back(vertices[i].normal);
	}

	for (unsigned int i = 0; i < numIndices; i++)
		model.indices.push_back(indices[i]);

	initModel(model);
}

void Mesh::initModel(const IndexedModel& model)
{
	drawCount = model.indices.size();

	// Task 1: zip the three separate vectors into one interleaved array.
	std::vector<Vertex> vertices(model.positions.size());
	for (unsigned int i = 0; i < vertices.size(); i++)
	{
		vertices[i].position = model.positions[i];
		vertices[i].texCoord = model.texCoords[i];
		vertices[i].normal = model.normals[i];
	}

	// Immutable storage, flags 0: the mesh never changes after this call,
	// so nothing is allowed to write to it. The driver can place it in the
	// fastest memory it has.
	glCreateBuffers(1, &vbo);
	glNamedBufferStorage(vbo, vertices.size() * sizeof(Vertex), vertices.data(), 0);

	glCreateBuffers(1, &ebo);
	glNamedBufferStorage(ebo, model.indices.size() * sizeof(unsigned int), model.indices.data(), 0);

	// DSA vertex array. No glBindVertexArray, every call names the VAO.
	glCreateVertexArrays(1, &vao);
	glVertexArrayVertexBuffer(vao, VERTEX_BINDING_SLOT, vbo, 0, sizeof(Vertex));
	glVertexArrayElementBuffer(vao, ebo);

	struct Attrib { GLuint index; GLint count; GLuint offset; };
	const Attrib attribs[] = {
		{ 0, 3, offsetof(Vertex, position) },
		{ 1, 2, offsetof(Vertex, texCoord) },
		{ 2, 3, offsetof(Vertex, normal) },
	};

	for (const Attrib& a : attribs)
	{
		glEnableVertexArrayAttrib(vao, a.index);
		glVertexArrayAttribFormat(vao, a.index, a.count, GL_FLOAT, GL_FALSE, a.offset);
		glVertexArrayAttribBinding(vao, a.index, VERTEX_BINDING_SLOT);
	}
}

Mesh::Mesh()
{
	drawCount = 0;
	vao = 0;
	vbo = 0;
	ebo = 0;
}

void Mesh::loadModel(const std::string& filename)
{
	IndexedModel model = OBJModel(filename).ToIndexedModel();
	initModel(model);
	Sphere meshSphere();
}

Mesh::~Mesh()
{
	glDeleteVertexArrays(1, &vao);
	glDeleteBuffers(1, &vbo);
	glDeleteBuffers(1, &ebo);
}

void Mesh::draw()
{
	glBindVertexArray(vao);

	glDrawElements(GL_TRIANGLES, drawCount, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
}

// Week 8 task 2. Same VAO, same indices, instanceCount runs of the vertex
// shader per vertex. gl_InstanceID in the shader counts 0 to instanceCount-1.
void Mesh::drawInstanced(unsigned int instanceCount)
{
	glBindVertexArray(vao);
	glDrawElementsInstanced(GL_TRIANGLES, drawCount, GL_UNSIGNED_INT, 0, instanceCount);
	glBindVertexArray(0);
}

// Week 8 extension. No counts passed: the GPU reads a DrawElementsIndirectCommand
// from the buffer bound to GL_DRAW_INDIRECT_BUFFER, commandOffsetBytes in.
// Binding the VAO is still needed: DSA removed bind-to-edit, not bind-to-draw.
void Mesh::drawIndirect(GLintptr commandOffsetBytes)
{
	glBindVertexArray(vao);
	glDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, (const void*)commandOffsetBytes);
	glBindVertexArray(0);
}

void Mesh::updateSphereData(glm::vec3 pos, float radius)
{
	meshSphere.SetPos(pos);
	meshSphere.SetRadius(radius);
}
