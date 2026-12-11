#pragma once
#include <GL/glew.h>

class Framebuffer
{
private:

    ///////// PRIVATE ///////////////////

#pragma region gpu resources


    //resources for rendering scene into --> texture
    GLuint framebuffer = 0;
    GLuint colourTexture = 0;
    GLuint depthBuffer = 0;

#pragma endregion

#pragma region dimensions

    int width = 0;
    int height = 0;

#pragma endregion

public:

    ///////// PUBLIC ///////////////////

#pragma region constructor

    Framebuffer() = default;
    //prevents accidental dupes
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

#pragma endregion

#pragma region initialisation

    //makes framebuffer with colour + depth
    bool init(int textureWidth, int textureHeight);

#pragma endregion

#pragma region binding

    //switych between framebuffer and default
    void bind() const;
    static void unbind();

#pragma endregion

#pragma region getters

    GLuint getColourTexture() const
    {
        return colourTexture;
    }

    int getWidth() const
    {
        return width;
    }

    int getHeight() const
    {
        return height;
    }

#pragma endregion

#pragma region resource cleanup

    void release();//releases set resources
    ~Framebuffer();

#pragma endregion
};