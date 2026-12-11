#include "Framebuffer.h"
#include <iostream>

#pragma region initialisation

bool Framebuffer::init(int textureWidth, int textureHeight)
{
    if (textureWidth <= 0 || textureHeight <= 0)
    {
        return false;
    }

    //release prev set resources
    release();
    width = textureWidth;
    height = textureHeight;


    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);


    glGenTextures(1, &colourTexture);
    glBindTexture(GL_TEXTURE_2D, colourTexture);

    glTexImage2D(
                        GL_TEXTURE_2D,
                        0,
                        GL_RGBA8,
                        width,
                        height,
                        0,
                        GL_RGBA,
                        GL_UNSIGNED_BYTE,
                        nullptr
                );

    //texture sampling
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    //attachs colour texture
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colourTexture, 0);

    //depth buffer
    glGenRenderbuffers(1, &depthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);

    //attachs depth buffer
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);

    //validates :p
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    //unbinding
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (!complete)
    {
        std::cerr << "framebuffer  AINT incomplete smh" << std::endl;
        release();
        return false;
    }

    std::cout << "woohoo framebuffer initialised---> " << width << " x " << height << std::endl;
    return true;
}

#pragma endregion

#pragma region binding

void Framebuffer::bind() const
{
    //redirects rendering to framebuffer + adjusts viewpoint
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, width, height);
}

void Framebuffer::unbind()
{
    //returns rendering to default
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

#pragma endregion

#pragma region resource cleanup

void Framebuffer::release()//deletes allocated gpu resources and resets ids
{
    if (depthBuffer != 0)
    {
        glDeleteRenderbuffers(1, &depthBuffer);
        depthBuffer = 0;
    }

    if (colourTexture != 0)
    {
        glDeleteTextures(1, &colourTexture);
        colourTexture = 0;
    }

    if (framebuffer != 0)
    {
        glDeleteFramebuffers(1, &framebuffer);
        framebuffer = 0;
    }

    width = 0;
    height = 0;
}

Framebuffer::~Framebuffer()
{
    //releases resources upon object being destroyed
    release();
}

#pragma endregion