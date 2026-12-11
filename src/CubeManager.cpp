#include "CubeManager.h"
#include <cstdio>

static const float MIN_WIDTH  = 0.8f;
static const float MAX_WIDTH  = 6.0f;
static const float MIN_HEIGHT = 0.8f;
static const float MAX_HEIGHT = 6.0f;
static const float MIN_DEPTH  = 0.8f;
static const float MAX_DEPTH  = 6.0f;

static const float BRICK_TILE_SIZE = 3.0f;

struct BuildingType
{
    const char* path;
    float tileSize;
    float r, g, b;
};

// contains the path, then the colour placeholder if the textures don't work
static const BuildingType BUILDING_TYPES[] = {
    {"textures/wood.png",       2.0f, 0.60f, 0.40f, 0.20f},
    {"textures/brick.tga",      3.0f, 0.75f, 0.25f, 0.20f},
    {"textures/concrete.png",   3.0f, 0.55f, 0.55f, 0.55f},
    {"textures/skyscraper.png", 6.0f, 0.25f, 0.55f, 0.98f}
};
static const int NUM_BUILDING_TYPES = sizeof(BUILDING_TYPES) / sizeof(BUILDING_TYPES[0]);

static const char* GROUND_TEXTURE_PATH = "textures/ground.png";
static const float GROUND_TILE_SIZE = 4.0f;
static const float GROUND_R = 0.35f, GROUND_G = 0.55f, GROUND_B = 0.25f; // green placeholder

static const bool TEXTURE_FOLLOWS_HEIGHT = true;

static const float TINT_MIN = 0.75f;

// Acts like the GMOD missing purple textures
static wolf::Texture* _makeFallbackTexture(float r, float g, float b)
{
    unsigned char data[8 * 8 * 4];
    for(int y = 0; y < 8; ++y)
    {
        for(int x = 0; x < 8; ++x)
        {
            bool light = (((x / 2) + (y / 2)) % 2) == 0;
            float k = light ? 1.0f : 0.4f;
            unsigned char* px = &data[(y * 8 + x) * 4];
            px[0] = (unsigned char)(r * k * 255.0f);
            px[1] = (unsigned char)(g * k * 255.0f);
            px[2] = (unsigned char)(b * k * 255.0f);
            px[3] = 255;
        }
    }
    return wolf::TextureManager::CreateTexture(data, 8, 8, wolf::Texture::FMT_8888);
}

static::wolf::Texture* _loadTexture(const char* path, float r, float g, float b)
{
    wolf::Texture* pTex = nullptr;

    FILE* pFile = fopen(path, "rb");
    if(pFile)
    {
        fclose(pFile);
        pTex = wolf::TextureManager::CreateTexture(path);
    }
    else
    {
        printf("CubeManager: '%s' not found, using placeholder\n", path);
        pTex = _makeFallbackTexture(r, g, b);
    }

    pTex->SetWrapMode(wolf::Texture::WM_Repeat);
    return pTex;
}

// picks the building type based on the height
static int _pickType(float height)
{
    if(!TEXTURE_FOLLOWS_HEIGHT)
        return (int)wolf::randFloat(0.0f, (float)NUM_BUILDING_TYPES - 0.001f);
    
    float t = (height - MIN_HEIGHT) / (MAX_HEIGHT - MIN_HEIGHT);
    t += wolf::randFloat(-0.25f, 0.25f);
    if(t < 0.0f) t = 0.0f;
    if(t > 0.999f) t = 0.999f;

    return (int)(t * NUM_BUILDING_TYPES);
}

CubeManager::CubeManager()
{
    // The program comes first, mesh asks where its attributes are
    m_program = wolf::LoadShaders("data/cube.vsh", "data/cube.fsh");
    if(!m_program)
        printf("CubeManager failed to load cube shaders\n");
    else
    {
        m_locTransformed = glGetUniformLocation(m_program, "transformed");
        m_locColor = glGetUniformLocation(m_program, "u_color");
        m_locScale = glGetUniformLocation(m_program, "u_scale");
        m_locTileSize = glGetUniformLocation(m_program, "u_tileSize");

        glUseProgram(m_program);
        glUniform1i(glGetUniformLocation(m_program, "tex"), 0);
    }

    m_pMesh = new CubeMesh(m_program);

    // Textures
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for(int i = 0; i < NUM_BUILDING_TYPES; ++i)
    {
        const BuildingType& type = BUILDING_TYPES[i];
        m_buildingTextures.push_back(_loadTexture(type.path, type.r, type.g, type.b));
    }
    m_pGroundTexture = _loadTexture(GROUND_TEXTURE_PATH, GROUND_R, GROUND_G, GROUND_B);
    /*
    // Wrap
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glGenerateMipmap(GL_TEXTURE_2D);
    */
}

CubeManager::~CubeManager()
{
    clear();
    for(wolf::Texture* pTex : m_buildingTextures)
        wolf::TextureManager::DestroyTexture(pTex);

    delete m_pMesh;
    glDeleteProgram(m_program);
}

void CubeManager::clear()
{
    m_buildings.clear();

    delete m_pGround;
    m_pGround = nullptr;
}

void CubeManager::buildCity(int columns, int rows, float spacing)
{
    clear();

    const float groundWidth = columns * spacing + 2.0f * spacing;
    const float groundDepth = rows * spacing + 2.0f * spacing;

    m_pGround = new Plane(0);
    m_pGround -> setScale(glm::vec3(groundWidth, 1.0f, groundDepth));
    m_pGround -> setColor(0.25f, 0.25f, 0.28f);
    m_pGround -> setTileSize(BRICK_TILE_SIZE);

    m_columns = columns;
    m_rows = rows;
    m_spacing = spacing;

    // one cube per grid cell, and randomize handles the rest
    m_buildings.assign(columns * rows, Cube());
    randomize();

    m_boundsMin = glm::vec3(
                    -groundWidth / 2.0f,
                    0.0f,
                    -groundDepth / 2.0f);
    m_boundsMax = glm::vec3(
                    groundWidth / 2.0f,
                    MAX_HEIGHT,
                    groundDepth / 2.0f);
}

void CubeManager::randomize()
{
    // Prevents buildings from touching neighbours
    const float maxWidth = wolf::min(MAX_WIDTH, m_spacing * 0.9f);
    const float maxDepth = wolf::min(MAX_DEPTH, m_spacing * 0.9f);

    for(int i = 0; i < m_buildings.size(); ++i)
    {
        // turns list index into grid cell coordinates
        int col = i % m_columns;
        int row = i / m_columns;

        float width = wolf::randFloat(MIN_WIDTH, maxWidth);
        float height = wolf::randFloat(MIN_HEIGHT, MAX_HEIGHT);
        float depth = wolf::randFloat(MIN_DEPTH, maxDepth);

        float x = (col - (m_columns - 1) / 2.0f) * m_spacing;
        float z = (row - (m_rows - 1) / 2.0f) * m_spacing;

        Cube& building = m_buildings[i];
        building.setScale(glm::vec3(width, height, depth));
        building.setPosition(glm::vec3(x, height / 2.0f, z));
        building.setColor(
            wolf::randFloat(0.3f, 1.0f),
            wolf::randFloat(0.3f, 1.0f),
            wolf::randFloat(0.3f, 1.0f),
            1.0f
        );
        building.setTextureId(_pickType(height));
    }
}

void CubeManager::update(float dt)
{
    for(Cube& building : m_buildings)
        building.update(dt);
}

void CubeManager::render(const glm::mat4& view, const glm::mat4& proj)
{
    m_pGroundTexture->Bind(0);

    if(m_pGround)
        m_pGround -> render(view, proj);

    glUseProgram(m_program);
    m_pMesh->bind(); // once for all cubes

    const glm::mat4 viewProj = proj * view;

    for(int type = 0; type < NUM_BUILDING_TYPES; ++type)
    {
        m_buildingTextures[type] -> Bind(0);
        glUniform1f(m_locTileSize, BUILDING_TYPES[type].tileSize);
        for(const Cube& building : m_buildings)
        {
            if(building.getTextureId() != type)
                continue;
            
            glm::mat4 transformed = viewProj * building.getWorldMatrix();

            glUniformMatrix4fv(
                m_locTransformed,
                1,
                GL_FALSE,
                glm::value_ptr(transformed)
            );
            glUniform4fv(
                m_locColor,
                1,
                glm::value_ptr(building.getColor())
            );
        // This cube's scale
            glUniform3fv(
                m_locScale,
                1,
                glm::value_ptr(building.getScale())
            );

        m_pMesh->draw();
        }
    }
}