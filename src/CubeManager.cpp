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

// Ground
static const char* GROUND_TEXTURE_PATH = "textures/ground.png";
static const float GROUND_TILE_SIZE = 4.0f;
static const float GROUND_R = 0.35f, GROUND_G = 0.55f, GROUND_B = 0.25f; // green placeholder

// Roads
static const char* ROAD_TEXTURE_PATH = "textures/road.png";
static const float ROAD_R = 0.25f, ROAD_G = 0.25f, ROAD_B = 0.28f; // dark grey placeholder
static const char* INTERSECTION_TEXTURE_PATH = "textures/road_intersection.png";
static const float INTERSECTION_R = 0.40f, INTERSECTION_G = 0.40f, INTERSECTION_B = 0.48f; // light gray placholder
static const float ROAD_WIDTH = 4.0f;
static const float ROAD_CLEARANCE = 0.2f;

// if true the buildings get the taller types in the table and false means every type is equally likely on every building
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

    // deals with file errors since wolf doesn't iirc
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
    m_pRoadTexture = _loadTexture(ROAD_TEXTURE_PATH, ROAD_R, ROAD_G, ROAD_B);
    m_pIntersectionTexture = _loadTexture(INTERSECTION_TEXTURE_PATH, INTERSECTION_R, INTERSECTION_G, INTERSECTION_B);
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

    wolf::TextureManager::DestroyTexture(m_pGroundTexture);
    wolf::TextureManager::DestroyTexture(m_pRoadTexture);
    wolf::TextureManager::DestroyTexture(m_pIntersectionTexture);
    delete m_pMesh;
    glDeleteProgram(m_program);
}

void CubeManager::clear()
{
    m_buildings.clear();

    delete m_pGround;
    m_pGround = nullptr;

    delete m_pRoad;
    m_pRoad = nullptr;
}

void CubeManager::buildCity(int columns, int rows, float spacing)
{
    clear();

    const float groundWidth = columns * spacing + 2.0f * spacing;
    const float groundDepth = rows * spacing + 2.0f * spacing;

    m_pGround = new Plane(0);
    m_pGround -> setScale(glm::vec3(groundWidth, 1.0f, groundDepth));
    m_pGround -> setColor(1.0f, 1.0f, 1.0f);
    m_pGround -> setTileSize(GROUND_TILE_SIZE);

    m_columns = columns;
    m_rows = rows;
    m_spacing = spacing;

    // Roads
    const float maxFootprint = wolf::max(wolf::min(MAX_WIDTH, spacing * 0.9f), wolf::min(MAX_DEPTH, spacing * 0.9f));
    const float gap = spacing - maxFootprint - 2.0f * ROAD_CLEARANCE;
    m_roadWidth = wolf::min(ROAD_WIDTH, gap);
    if(m_roadWidth < 0.5f) m_roadWidth = 0.0f; // just get rid of the road if the gap's to small

    if(m_roadWidth > 0.0f)
    {
        m_pRoad = new Plane(0);
        m_pRoad -> setColor(1.0f, 1.0f, 1.0f);
        m_pRoad -> setTileSize(m_roadWidth);
    }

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

    _renderRoads(view, proj);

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

void CubeManager::_renderRoads(const glm::mat4& view, const glm::mat4& proj)
{
    if(!m_pRoad) return;

    const float w = m_roadWidth;
    const float cityWidth = m_columns * m_spacing; // along x
    const float cityDepth = m_rows * m_spacing; // along z

    // the roads lie on y=0 so this deals with the z-fighting
    // makes it so that everything drawn is nudged closer to the camer in the depth buffer
    // negative means nudge it closer
    glEnable(GL_POLYGON_OFFSET_FILL);

    // Roads along the z-axis
    m_pRoadTexture -> Bind(0);
    glPolygonOffset(-1.0f, -1.0f);
    m_pRoad -> setRotationY(MATH_PI / 2.0f);
    m_pRoad -> setScale(glm::vec3(cityDepth + w, 1.0f, w));
    for(int j = 0; j <= m_columns; ++j)
    {
        float x = (j - m_columns / 2.0f) * m_spacing;
        m_pRoad -> setPosition(glm::vec3(x, 0.0f, 0.0f));
        m_pRoad -> render(view, proj);
    }

    // Roads along the x-axis
    glPolygonOffset(-2.0f, -2.0f);
    m_pRoad -> setRotationY(0.0f);
    m_pRoad -> setScale(glm::vec3(cityWidth + w, 1.0f, w));
    for(int k = 0; k <= m_rows; ++k)
    {
        float z = (k - m_rows / 2.0f) * m_spacing;
        m_pRoad -> setPosition(glm::vec3(0.0f, 0.0f, z));
        m_pRoad -> render(view, proj);
    }

    // Intersections
    m_pIntersectionTexture -> Bind(0);
    glPolygonOffset(-3.0f, -3.0f);
    m_pRoad -> setRotationY(0.0f);
    m_pRoad -> setScale(glm::vec3(w, 1.0f, w));
    for(int k = 0; k <= m_rows; ++k)
    {
        for(int j = 0; j <= m_columns; ++j)
        {
            float x = (j - m_columns / 2.0f) * m_spacing;
            float z = (k - m_rows / 2.0f) * m_spacing;
            m_pRoad -> setPosition(glm::vec3(x, 0.0f, z));
            m_pRoad -> render(view, proj);
        }
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
}