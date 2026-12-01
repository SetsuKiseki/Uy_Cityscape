#pragma once
#include "../wolf/wolf.h"

class CubeMesh
{
public:
    explicit CubeMesh(GLuint program);
    ~CubeMesh();

    CubeMesh(const CubeMesh&) = delete;
    CubeMesh& operator = (const CubeMesh&) = delete;

    void bind() const; // Makes this mesh the active mesh for rendering
    void draw() const; // Draws the mesh

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ibo = 0;
};