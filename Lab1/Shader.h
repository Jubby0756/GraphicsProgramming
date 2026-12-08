#pragma once
#include <string>
#include <GL\glew.h>
#include "transform.h"
#include "Camera.h"
#include <iostream>
#include <fstream>
#include <unordered_map> //newnew

class Shader
{
public:
	Shader();

	void Bind(); //Set gpu to use our shaders
	void Update(const Transform& transform, const Camera& camera);
	void init(const std::string& vertFile, const std::string& fragFile); 
	//void initGeo();
	void initGeo(
				const std::string& vertFile,
				const std::string& geomFile,
				const std::string& fragFile
				);
	void initCompute(const std::string& compFile);

	GLuint getID() const{ return this->shaderID; }//communicates that retrieving shaderID aint modify the object
	//bro i removed Shader casue why need the class qualification in class declaration?
	std::string LoadShader(const std::string& fileName);
	void CheckShaderError(GLuint shader, GLuint flag, bool isProgram, const std::string& errorMessage);
	GLuint CreateShader(const std::string& text, unsigned int type);

    ~Shader();

	// ------------------------------------------------------------------------
	void setBool(const std::string& name, bool value) const
	{
		setInt(name, static_cast<int>(value));//true into 1, flase into 0
	}
	// ------------------------------------------------------------------------
	void setInt(const std::string& name, int value) const
	{
		//glUniform1i(glGetUniformLocation(shaderID, name.c_str()), value);

		/*
		* if ((glGetUniformLocation(shaderID, name.c_str()) == -1))
		{
			std::cerr << "Unable to load shader: " << name.c_str() << std::endl;
			__debugbreak();
		}
		*/

		GLint location = getUniformLocation(name);

		if (location != -1) 
		{
			glUniform1i(location, value);
		}
	}
	// ------------------------------------------------------------------------
	void setFloat(const std::string& name, float value) const
	{
		//glUniform1f(glGetUniformLocation(shaderID, name.c_str()), value);

		GLint location = getUniformLocation(name);

		if (location != -1) 
		{
			glUniform1f(location, value);
		}
	}
	// ------------------------------------------------------------------------
	void setVec2(const std::string& name, const glm::vec2& value) const
	{
		GLint location = getUniformLocation(name);
		if (location != -1) 
		{
			glUniform2fv(location, 1, &value[0]);
		}
		
	}
	void setVec2(const std::string& name, float x, float y) const
	{
		/*
		* glUniform2f(glGetUniformLocation(shaderID, name.c_str()), x, y);

		if ((glGetUniformLocation(shaderID, name.c_str()) == -1))
		{
			std::cerr << "Unable to load shader: " << name.c_str() << std::endl;
			__debugbreak();
		}
		*/
		setVec2(name, glm::vec2(x, y));
		
	}
	// ------------------------------------------------------------------------
	void setVec3(const std::string& name, const glm::vec3& value) const
	{
		GLint location = getUniformLocation(name);
		if (location != -1) 
		{
			glUniform3fv(location, 1, &value[0]);
		}

	}
	void setVec3(const std::string& name, float x, float y, float z) const
	{
		setVec3(name, glm::vec3(x, y, z));
	}
	// ------------------------------------------------------------------------
	void setVec4(const std::string& name, const glm::vec4& value) const
	{
		GLint location = getUniformLocation(name);
		if (location != -1)
		{
			glUniform4fv(location, 1, &value[0]);
		}
	}
	void setVec4(const std::string& name, float x, float y, float z, float w) const
	{
		setVec4(name, glm::vec4(x, y, z, w));
	}
	// ------------------------------------------------------------------------
	void setMat2(const std::string& name, const glm::mat2& mat) const
	{
		GLint location = getUniformLocation(name);
		if (location != -1)
		{
			glUniformMatrix2fv(location, 1, GL_FALSE, &mat[0][0]);
		}
	}
	// ------------------------------------------------------------------------
	void setMat3(const std::string& name, const glm::mat3& mat) const
	{
		GLint location = getUniformLocation(name);
		if (location != -1)
		{
			glUniformMatrix3fv(location, 1, GL_FALSE, &mat[0][0]);
		}
	}
	// ------------------------------------------------------------------------
	void setMat4(const std::string& name, const glm::mat4& mat) const
	{
		GLint location = getUniformLocation(name);
		if (location != -1)
		{
			glUniformMatrix4fv(location, 1, GL_FALSE, &mat[0][0]);
		}
	}


//protected: ?
private:
	static const unsigned int NUM_SHADERS = 2; // number of shaders

	enum
	{
		TRANSFORM_U,

		NUM_UNIFORMS
	};

	GLuint shaderID; // Track the shader program
	GLuint shaders[NUM_SHADERS]; //array of shaders
	GLuint shaders1[3];
	GLint uniforms[NUM_UNIFORMS]; //no of uniform variables
	//^^ GLuint -> GLint cause glGetUnifromLocation returns signed integer
	//cos -1 represents unavailable uniform 
	//basically made it go from unsigned integer to a signed one :p

	//new
	GLint getUniformLocation(const std::string& name) const;
	mutable std::unordered_map<std::string, GLint> uniformLocations;
};
