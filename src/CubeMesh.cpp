#include "CubeMesh.h"

struct CubeVertex
{
    GLfloat x, y, z;
    GLubyte r, g, b, a;
};

static const unsigned short gs_cubeIndices [] = {
    0, 1, 2,        0, 2, 3,    // Front
    4, 5, 6,        4, 6, 7,    // Back
    8, 9, 10,       8, 10, 11,  // Left
    12, 13, 14,     12, 14, 15, // Right
    16, 17, 18,     16, 18, 19, // Top
    20, 21, 22,     20, 22, 23   // Bottom
};

static const CubeVertex gs_cubeVertices[] ={
    // Front (+z)
    { -0.5f, -0.5f,  0.5f, 255, 255, 255, 255 },
    {  0.5f, -0.5f,  0.5f, 255, 255, 255, 255 },
    {  0.5f,  0.5f,  0.5f, 255, 255, 255, 255 },
    { -0.5f,  0.5f,  0.5f, 255, 255, 255, 255 },

    // Back (-z)
    {  0.5f, -0.5f, -0.5f, 140, 140, 140, 255 },
    { -0.5f, -0.5f, -0.5f, 140, 140, 140, 255 },
    { -0.5f,  0.5f, -0.5f, 140, 140, 140, 255 },
    {  0.5f,  0.5f, -0.5f, 140, 140, 140, 255 },

    // Left (-x)
    { -0.5f, -0.5f, -0.5f, 200, 200, 200, 255 },
    { -0.5f, -0.5f,  0.5f, 200, 200, 200, 255 },
    { -0.5f,  0.5f,  0.5f, 200, 200, 200, 255 },
    { -0.5f,  0.5f, -0.5f, 200, 200, 200, 255 },

    // Right (+x)
    {  0.5f, -0.5f,  0.5f, 170, 170, 170, 255 },
    {  0.5f, -0.5f, -0.5f, 170, 170, 170, 255 },
    {  0.5f,  0.5f, -0.5f, 170, 170, 170, 255 },
    {  0.5f,  0.5f,  0.5f, 170, 170, 170, 255 },

    // Top (+y)
    { -0.5f,  0.5f,  0.5f, 230, 230, 230, 255 },
    {  0.5f,  0.5f,  0.5f, 230, 230, 230, 255 },
    {  0.5f,  0.5f, -0.5f, 230, 230, 230, 255 },
    { -0.5f,  0.5f, -0.5f, 230, 230, 230, 255 },

    // Bottom (-y)
    { -0.5f, -0.5f, -0.5f, 110, 110, 110, 255 },
    {  0.5f, -0.5f, -0.5f, 110, 110, 110, 255 },
    {  0.5f, -0.5f,  0.5f, 110, 110, 110, 255 },
    { -0.5f, -0.5f,  0.5f, 110, 110, 110, 255 },
};

static const int CUBE_NUM_INDICES = sizeof(gs_cubeIndices) / sizeof(gs_cubeIndices[0]); // 36 indices

CubeMesh::CubeMesh(GLuint program)
{
    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    glGenBuffers(1, &m_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(gs_cubeVertices), gs_cubeVertices, GL_STATIC_DRAW);

    glGenBuffers(1, &m_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(gs_cubeIndices), gs_cubeIndices, GL_STATIC_DRAW);

    int posAttr = glGetAttribLocation(program, "a_position");
    int colorAttr = glGetAttribLocation(program, "a_color");

    if(posAttr >= 0)
    {
        glVertexAttribPointer(
            posAttr,            // Attribute location
            3,                  // Number of components
            GL_FLOAT,           // Type of each component
            GL_FALSE,           // Normalize?
            sizeof(CubeVertex), // Stride
            0);                 // Offset
        glEnableVertexAttribArray(posAttr);
    }
    if(colorAttr >= 0)
    {
        glVertexAttribPointer(
            colorAttr,                      // Attribute location
            4,                              // Number of components
            GL_UNSIGNED_BYTE,               // Type of each component
            GL_TRUE,                        // Normalize?
            sizeof(CubeVertex),             // Stride
            (void *)(sizeof(GLfloat) * 3)); // Offset
        glEnableVertexAttribArray(colorAttr);
    }

    glBindVertexArray(0);
}

CubeMesh::~CubeMesh()
{
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_vbo);
    glDeleteBuffers(1, &m_ibo);
}

void CubeMesh::bind() const
{
    glBindVertexArray(m_vao);
}

void CubeMesh::draw() const
{
    glDrawElements(GL_TRIANGLES, CUBE_NUM_INDICES, GL_UNSIGNED_SHORT, 0);
}