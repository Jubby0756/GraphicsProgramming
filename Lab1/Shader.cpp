#include "Shader.h"

#pragma region constructor + deconstructor
Shader::Shader()
{
	//initialises shader ids to stop any invalid shader cleanup
	shaderID = 0;
	for (unsigned int i = 0; i < NUM_SHADERS; i++)
		shaders[i] = 0;
	for (unsigned int i = 0; i < 3; i++)
		shaders1[i] = 0;
}

Shader::~Shader()
{
	for (unsigned int i = 0; i < NUM_SHADERS; i++)
	{
		if (shaders[i] == 0)
			continue;
		glDetachShader(shaderID, shaders[i]); //detachs shader from program
		glDeleteShader(shaders[i]); //deletes the sahders
	}
	for (unsigned int i = 0; i < 3; i++)
	{
		if (shaders1[i] == 0)
			continue;
		glDetachShader(shaderID, shaders1[i]);
		glDeleteShader(shaders1[i]);
	}
	glDeleteProgram(shaderID); //deletes the program
}

#pragma endregion

#pragma region init

void Shader::init(const std::string& vertFile, const std::string& fragFile)
{
	//clears cached uniform locations when creating new shader program
	uniformLocations.clear();
	shaderID = glCreateProgram();
	shaders[0] = CreateShader(LoadShader(vertFile), GL_VERTEX_SHADER);
	shaders[1] = CreateShader(LoadShader(fragFile), GL_FRAGMENT_SHADER);

	for (unsigned int i = 0; i < NUM_SHADERS; i++)
	{
		glAttachShader(shaderID, shaders[i]);
	}

	glBindAttribLocation(shaderID, 0, "VertexPosition");
	glBindAttribLocation(shaderID, 1, "VertexTexCoord");
	glBindAttribLocation(shaderID, 2, "VertexNormal");

	glLinkProgram(shaderID);
	CheckShaderError(shaderID, GL_LINK_STATUS, true, "shader program linking has failed X((");

	glValidateProgram(shaderID);
	CheckShaderError(shaderID, GL_VALIDATE_STATUS, true, "shader program aint valid!!");
	uniforms[TRANSFORM_U] = glGetUniformLocation(shaderID, "transform");
}

void Shader::initGeo(const std::string& vertFile, const std::string& geomFile, const std::string& fragFile)//more parametres
{
	//same as above
	uniformLocations.clear();
	shaderID = glCreateProgram();
	shaders1[0] = CreateShader(LoadShader(vertFile), GL_VERTEX_SHADER);//vertex shader
	shaders1[1] = CreateShader(LoadShader(geomFile), GL_GEOMETRY_SHADER);//geometry shader
	shaders1[2] = CreateShader(LoadShader(fragFile), GL_FRAGMENT_SHADER);//fragment shader

	for (unsigned int i = 0; i < 3; i++)
	{
		glAttachShader(shaderID, shaders1[i]);//adds all shaders
	}

	glBindAttribLocation(shaderID, 0, "VertexPosition");
	glBindAttribLocation(shaderID, 1, "VertexTexCoord");
	glBindAttribLocation(shaderID, 2, "VertexNormal");

	glLinkProgram(shaderID);
	CheckShaderError(shaderID, GL_LINK_STATUS, true, "shader program linking has failed X((");//cheack for error
	glValidateProgram(shaderID);
	CheckShaderError(shaderID, GL_VALIDATE_STATUS, true, "shader program aint valid!!");
	uniforms[TRANSFORM_U] = glGetUniformLocation(shaderID, "transform");
}

void Shader::initCompute(const std::string& compFile)
{
	//same as above
	uniformLocations.clear();
	shaderID = glCreateProgram();
	shaders[0] = CreateShader(LoadShader(compFile), GL_COMPUTE_SHADER);
	glAttachShader(shaderID, shaders[0]);
	glLinkProgram(shaderID);
	CheckShaderError(shaderID, GL_LINK_STATUS, true, "compute program IS NOT VALID");
	glValidateProgram(shaderID);
	CheckShaderError(shaderID, GL_VALIDATE_STATUS, true, "compute program IS NOT VALID");
}

#pragma endregion

#pragma region operations

void Shader::Bind()
{
	glUseProgram(shaderID);//installs program object
}

void Shader::Update(const Transform& transform, const Camera& camera)
{
	const glm::mat4 mvp = camera.getViewProjection() * transform.GetModel();
	glUniformMatrix4fv(uniforms[TRANSFORM_U], 1, GL_FALSE, &mvp[0][0]);
}

#pragma endregion

#pragma region shader loadin, create and error check

GLuint Shader::CreateShader(const std::string& text, unsigned int type)
{
	GLuint shader = glCreateShader(type);

	if (shader == 0)
		std::cerr << "errror type creation has failed " << type << std::endl;

	const GLchar* stringSource[1];
	stringSource[0] = text.c_str();
	GLint lengths[1];
	lengths[0] = text.length();
	glShaderSource(shader, 1, stringSource, lengths);
	glCompileShader(shader);
	CheckShaderError(shader, GL_COMPILE_STATUS, false, "ERROR in compiling shader!");
	return shader;
}

std::string Shader::LoadShader(const std::string& fileName)
{
	std::cout << "shader loading issss " << fileName << std::endl;
	std::ifstream file;
	file.open((fileName).c_str());
	std::string output;
	std::string line;

	if (file.is_open())
	{
		while (file.good())
		{
			getline(file, line);
			output.append(line + "\n");
		}
	}
	else
	{
		std::cerr << "cant load shader ---> " << fileName << std::endl;
	}

	std::cout << "shader size is -----> " << output.size() << std::endl;
	return output;
}

void Shader::CheckShaderError(GLuint shader, GLuint flag, bool isProgram, const std::string& errorMessage)
{
	GLint success = 0;
	GLchar error[1024] = { 0 };

	if (isProgram)
		glGetProgramiv(shader, flag, &success);
	else
		glGetShaderiv(shader, flag, &success);

	if (success == GL_FALSE)
	{
		if (isProgram)
			glGetProgramInfoLog(shader, sizeof(error), NULL, error);
		else
			glGetShaderInfoLog(shader, sizeof(error), NULL, error);
		std::cerr << errorMessage << ": '" << error << "'" << std::endl;
	}
}

#pragma endregion

#pragma region uniform caching

//retrieves uniform locations WITHOUT repeated openGL lookups
GLint Shader::getUniformLocation(const std::string& name) const
{
	//checks  if uniform locations are already cached
	auto found = uniformLocations.find(name);
	if (found != uniformLocations.end())
	{
		return found->second;
	}

	//IF NOT then retrieves + stores the uniform location
	GLint location = glGetUniformLocation(shaderID, name.c_str());
	uniformLocations[name] = location;
	return location;

}

#pragma endregion

