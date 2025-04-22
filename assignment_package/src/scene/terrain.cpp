#include "terrain.h"
#include "cube.h"
#include <stdexcept>
#include <iostream>
#include <cmath>
#include <glm.h>

Terrain::Terrain(OpenGLContext *context)
    : m_chunks(), m_generatedTerrain(), m_geomCube(context),
      m_chunkVBOsNeedUpdating(true), mp_context(context)
{}

Terrain::~Terrain() {
    m_geomCube.destroyVBOdata();
}

// Combine two 32-bit ints into one 64-bit int
// where the upper 32 bits are X and the lower 32 bits are Z
int64_t toKey(int x, int z) {
    int64_t xz = 0xffffffffffffffff;
    int64_t x64 = x;
    int64_t z64 = z;

    // Set all lower 32 bits to 1 so we can & with Z later
    xz = (xz & (x64 << 32)) | 0x00000000ffffffff;

    // Set all upper 32 bits to 1 so we can & with XZ
    z64 = z64 | 0xffffffff00000000;

    // Combine
    xz = xz & z64;
    return xz;
}

glm::ivec2 toCoords(int64_t k) {
    // Z is lower 32 bits
    int64_t z = k & 0x00000000ffffffff;
    // If the most significant bit of Z is 1, then it's a negative number
    // so we have to set all the upper 32 bits to 1.
    // Note the 8    V
    if(z & 0x0000000080000000) {
        z = z | 0xffffffff00000000;
    }
    int64_t x = (k >> 32);

    return glm::ivec2(x, z);
}

// Surround calls to this with try-catch if you don't know whether
// the coordinates at x, y, z have a corresponding Chunk
BlockType Terrain::getGlobalBlockAt(int x, int y, int z) const
{
    if(hasChunkAt(x, z)) {
        // Just disallow action below or above min/max height,
        // but don't crash the game over it.
        if(y < 0 || y >= 256) {
            return EMPTY;
        }
        const uPtr<Chunk> &c = getChunkAt(x, z);
        glm::vec2 chunkOrigin = glm::vec2(floor(x / 16.f) * 16, floor(z / 16.f) * 16);
        return c->getLocalBlockAt(static_cast<unsigned int>(x - chunkOrigin.x),
                                  static_cast<unsigned int>(y),
                                  static_cast<unsigned int>(z - chunkOrigin.y));
    }
    else {
        throw std::out_of_range("Coordinates " + std::to_string(x) +
                                " " + std::to_string(y) + " " +
                                std::to_string(z) + " have no Chunk!");
    }
}

BlockType Terrain::getGlobalBlockAt(glm::vec3 p) const {
    return getGlobalBlockAt(p.x, p.y, p.z);
}

bool Terrain::hasChunkAt(int x, int z) const {
    // Map x and z to their nearest Chunk corner
    // By flooring x and z, then multiplying by 16,
    // we clamp (x, z) to its nearest Chunk-space corner,
    // then scale back to a world-space location.
    // Note that floor() lets us handle negative numbers
    // correctly, as floor(-1 / 16.f) gives us -1, as
    // opposed to (int)(-1 / 16.f) giving us 0 (incorrect!).
    int xFloor = static_cast<int>(glm::floor(x / 16.f));
    int zFloor = static_cast<int>(glm::floor(z / 16.f));
    return m_chunks.find(toKey(16 * xFloor, 16 * zFloor)) != m_chunks.end();
}


uPtr<Chunk>& Terrain::getChunkAt(int x, int z) {
    int xFloor = static_cast<int>(glm::floor(x / 16.f));
    int zFloor = static_cast<int>(glm::floor(z / 16.f));
    return m_chunks[toKey(16 * xFloor, 16 * zFloor)];
}


const uPtr<Chunk>& Terrain::getChunkAt(int x, int z) const {
    int xFloor = static_cast<int>(glm::floor(x / 16.f));
    int zFloor = static_cast<int>(glm::floor(z / 16.f));
    return m_chunks.at(toKey(16 * xFloor, 16 * zFloor));
}

void Terrain::setGlobalBlockAt(int x, int y, int z, BlockType t)
{
    if(hasChunkAt(x, z)) {
        uPtr<Chunk> &c = getChunkAt(x, z);
        glm::vec2 chunkOrigin = glm::vec2(floor(x / 16.f) * 16, floor(z / 16.f) * 16);
        c->setLocalBlockAt(static_cast<unsigned int>(x - chunkOrigin.x),
                           static_cast<unsigned int>(y),
                           static_cast<unsigned int>(z - chunkOrigin.y),
                           t);
    }
    else {
        throw std::out_of_range("Coordinates " + std::to_string(x) +
                                " " + std::to_string(y) + " " +
                                std::to_string(z) + " have no Chunk!");
    }
}

Chunk* Terrain::instantiateChunkAt(int x, int z) {
    uPtr<Chunk> chunk = mkU<Chunk>(x, z);
    Chunk *cPtr = chunk.get();
    m_chunks[toKey(x, z)] = move(chunk);
    // Set the neighbor pointers of itself and its neighbors

    if(hasChunkAt(x, z + 16)) {
        auto &chunkNorth = m_chunks[toKey(x, z + 16)];
        cPtr->linkNeighbor(chunkNorth, ZPOS);
    }
    if(hasChunkAt(x, z - 16)) {
        auto &chunkSouth = m_chunks[toKey(x, z - 16)];
        cPtr->linkNeighbor(chunkSouth, ZNEG);
    }
    if(hasChunkAt(x + 16, z)) {
        auto &chunkEast = m_chunks[toKey(x + 16, z)];
        cPtr->linkNeighbor(chunkEast, XPOS);
    }
    if(hasChunkAt(x - 16, z)) {
        auto &chunkWest = m_chunks[toKey(x - 16, z)];
        cPtr->linkNeighbor(chunkWest, XNEG);
    }

    //CUSTOM METHOD
    populateChunk(x,z);


    return cPtr;
    return cPtr;
}

// TODO: When you make Chunk inherit from Drawable, change this code so
// it draws each Chunk with the given ShaderProgram
void Terrain::draw(int minX, int maxX, int minZ, int maxZ, ShaderProgram *shaderProgram) {

    if(m_chunkVBOsNeedUpdating) {
        m_geomCube.clearOffsetBuf();
        m_geomCube.clearColorBuf();

        std::vector<glm::vec3> offsets, colors;

        for(int x = minX; x < maxX; x += 16) {
            for(int z = minZ; z < maxZ; z += 16) {
                const uPtr<Chunk> &chunk = getChunkAt(x, z);
                for(int i = 0; i < 16; ++i) {
                    for(int j = 0; j < 256; ++j) {
                        for(int k = 0; k < 16; ++k) {
                            BlockType t = chunk->getLocalBlockAt(i, j, k);

                            if(t != EMPTY) {
                                offsets.push_back(glm::vec3(i+x, j, k+z));
                                switch(t) {
                                case GRASS:
                                    colors.push_back(glm::vec3(95.f, 159.f, 53.f) / 255.f);
                                    break;
                                case DIRT:
                                    colors.push_back(glm::vec3(121.f, 85.f, 58.f) / 255.f);
                                    break;
                                case STONE:
                                    colors.push_back(glm::vec3(0.5f));
                                    break;
                                case WATER:
                                    colors.push_back(glm::vec3(0.f, 0.f, 0.75f));
                                    break;
                                case SNOW:
                                    colors.push_back(glm::vec3(1.f,1.f,1.f));
                                    break;
                                case LAVA:
                                    colors.push_back(glm::vec3(1.f,0.f,0.f));
                                    break;
                                default:
                                    // Other block types are not yet handled, so we default to debug purple
                                    colors.push_back(glm::vec3(1.f, 0.f, 1.f));
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
        m_geomCube.createInstancedVBOdata(offsets, colors);
        m_chunkVBOsNeedUpdating = false;
    }
    shaderProgram->drawInstanced(m_geomCube);
}





glm::vec2 random2( glm::vec2 p ) {
    return glm::normalize(2.f * glm::fract(  glm::sin(  glm::vec2(  glm::dot(p,glm::vec2(127.1,311.7)),  glm::dot(p,glm::vec2(269.5,183.3)) ))*43758.5453f) - 1.f);
}

float surflet(glm::vec2 P, glm::vec2 gridPoint)
{
    // Compute falloff function by converting linear distance to a polynomial (quintic smootherstep function)
    float distX = abs(P.x - gridPoint.x);
    float distY = abs(P.y - gridPoint.y);
    float tX = 1 - 6 * pow(distX, 5.0) + 15 * pow(distX, 4.0) - 10 * pow(distX, 3.0);
    float tY = 1 - 6 * pow(distY, 5.0) + 15 * pow(distY, 4.0) - 10 * pow(distY, 3.0);

    // Get the random vector for the grid point
    glm::vec2 gradient = random2(gridPoint);
    //  //std::cout << "gradient: " << gradient[0] << "," << gradient[1] << std::endl;

    // Get the vector from the grid point to P
    glm::vec2 diff = P - gridPoint;
    //  //std::cout << "Diff: " << diff[0] << "," << diff[1] << std::endl;

    // Get the value of our height field by dotting grid->P with our gradient
    float height = glm::dot(diff, gradient);
    //  //std::cout << "Height(surflet): " << height << std::endl;
    //  //std::cout << "tX,tY" << tX << "," << tY << std::endl;


    // Scale our height field (i.e. reduce it) by our polynomial falloff function
    float result = height * tX * tY;
    return result;
}



float PerlinNoise(glm::vec2 uv)
{
    // Tile the space
    glm::vec2 uvXLYL = glm::floor(uv);
    glm::vec2 uvXHYL = uvXLYL + glm::vec2(1.f,0);
    glm::vec2 uvXHYH = uvXLYL + glm::vec2(1.f,1.f);
    glm::vec2 uvXLYH = uvXLYL + glm::vec2(0.f,1.f);

    return surflet(uv, uvXLYL) + surflet(uv, uvXHYL) + surflet(uv, uvXHYH) + surflet(uv, uvXLYH);
}



float WorleyNoise(glm::vec2 uv) {
    uv *= 100.0; // Now the space is 10x10 instead of 1x1. Change this to any number you want.
    glm::vec2 uvInt = glm::floor(uv);
    glm::vec2 uvFract = glm::fract(uv);
    float minDist = 1.0; // Minimum distance initialized to max.
    for(int y = -1; y <= 1; ++y) {
        for(int x = -1; x <= 1; ++x) {
            glm::vec2 neighbor = glm::vec2(float(x), float(y)); // Direction in which neighbor cell lies
            glm::vec2 point = random2(uvInt + neighbor); // Get the Voronoi centerpoint for the neighboring cell
            glm::vec2 diff = neighbor + point - uvFract; // Distance between fragment coord and neighbor’s Voronoi point
            float dist = glm::length(diff);
            minDist = glm::min(minDist, dist);
        }
    }
    return minDist;
}

float noise2D(glm::vec2 p ) {
    return glm::fract(glm::sin(glm::dot(p, glm::vec2(127.1, 311.7))) *
                 43758.5453);
}


float interpNoise2D(float x, float y) {
    int intX = int(floor(x));
    float fractX = glm::fract(x);
    int intY = int(floor(y));
    float fractY = glm::fract(y);

    float v1 = noise2D(glm::vec2(intX, intY));
    float v2 = noise2D(glm::vec2(intX + 1, intY));
    float v3 = noise2D(glm::vec2(intX, intY + 1));
    float v4 = noise2D(glm::vec2(intX + 1, intY + 1));

    float i1 = glm::mix(v1, v2, fractX);
    float i2 = glm::mix(v3, v4, fractX);
    return glm::mix(i1, i2, fractY);
}


float fbm(glm::vec2 xz) {
    float total = 0;
    float persistence = 0.5f;
    int octaves = 8;
    float freq = 2.f;
    float amp = 0.5f;
    for(int i = 1; i <= octaves; i++) {
        total += interpNoise2D(xz[0] * freq,
                               xz[1] * freq) * amp;
        freq *= 2.f;
        amp *= persistence;
    }
    return total;
}

/*
 *
 *
 * 3D NOISE FUNCTIONS
 *
 *
 */
glm::vec3 random3(glm::vec3 p ) {
    return glm::fract(glm::sin(glm::vec3(glm::dot(p,glm::vec3(127.1, 311.7,245.5)),
                                         glm::dot(p,glm::vec3(269.5, 183.3,245.5)),
                                         glm::dot(p,glm::vec3(420.6, 631.2,245.5))
                                         )) * 43758.5453f);
}


float surflet(glm::vec3 p, glm::vec3 gridPoint) {
    // Compute the distance between p and the grid point along each axis, and warp it with a
    // quintic function so we can smooth our cells
    glm::vec3 t2 = glm::abs(p - gridPoint);
    glm::vec3 t = glm::vec3(1.f) - 6.f * glm::pow(t2, glm::vec3(5.f)) + 15.f * glm::pow(t2, glm::vec3(4.f)) - 10.f * glm::pow(t2, glm::vec3(3.f));
    // Get the random vector for the grid point (assume we wrote a function random2
    // that returns a vec2 in the range [0, 1])
    glm::vec3 gradient = random3(gridPoint) * 2.f - glm::vec3(1., 1., 1.);
    // Get the vector from the grid point to P
    glm::vec3 diff = p - gridPoint;
    // Get the value of our height field by dotting grid->P with our gradient
    float height = glm::dot(diff, gradient);
    // Scale our height field (i.e. reduce it) by our polynomial falloff function
    return height * t.x * t.y * t.z;
}


float perlinNoise3D(glm::vec3 p) { //BIG HOLE NOISE
    float surfletSum = 0.f;
    // Iterate over the four integer corners surrounding uv
    for(int dx = 0; dx <= 1; ++dx) {
        for(int dy = 0; dy <= 1; ++dy) {
            for(int dz = 0; dz <= 1; ++dz) {
                surfletSum += surflet(p, glm::floor(p) + glm::vec3(dx, dy, dz));
            }
        }
    }
    return surfletSum;
}


/*
 * SMALL HOLE NOISE
 * */
glm::vec2 GetGradient(glm::vec2 intPos, float t) {

    // Uncomment for calculated rand
    //float rand = fract(sin(dot(intPos, vec2(12.9898, 78.233))) * 43758.5453);;

    // Texture-based rand (a bit faster on my GPU)
    // float rand = texture(iChannel0, intPos / 64.0).r;
    float rand = noise2D(intPos);


    // Rotate gradient: random starting rotation, random rotation rate
    float angle = 6.283185 * rand + 4.0 * t * rand;

    return glm::vec2(cos(angle), sin(angle));
}


float Pseudo3dNoise(glm::vec3 pos) {
    glm::vec2 i = glm::vec2(floor(pos.x),floor(pos.y));
    glm::vec2 f = glm::vec2(pos.x,pos.y) - i;
    glm::vec2 blend = f * f * ((3.0f - 2.0f) * f);

    // glm::vec2 testVal =
    //     glm::mix(
    //     glm::dot(GetGradient(glm::vec2(0, 0), pos.z), f - glm::vec2(0, 0)),
    //     glm::dot(GetGradient(glm::vec2(1, 0), pos.z), f - glm::vec2(1, 0)),
    //     blend.x);

    float noiseVal =
        glm::mix(
            glm::mix(
                glm::dot(GetGradient(i+ glm::vec2(0, 0), pos.z), f - glm::vec2(0, 0)),
                glm::dot(GetGradient(i+ glm::vec2(1, 0), pos.z), f - glm::vec2(1, 0)),
                blend.x),
            glm::mix(
                glm::dot(GetGradient(i+glm::vec2(0, 1), pos.z), f - glm::vec2(0, 1)),
                glm::dot(GetGradient(i+glm::vec2(1, 1), pos.z), f - glm::vec2(1, 1)),
                blend.x),
            blend.y
            );
    // std::cout <<"NOISE VAL" << noiseVal << std::endl;
    // std::cout <<"TEST VAL" << testVal[0] << std::endl;


    noiseVal = abs(noiseVal);
    glm::vec2 a = glm::vec2(noiseVal,1);
    glm::vec2 b = glm::vec2(0.1,1);

    // glm::lessThan(1,2);
    if(noiseVal < 0.3f){
        noiseVal = noiseVal;
    } else {
        noiseVal = 1.f;
    }
    // noiseVal = noiseVal;
    // noiseVal = glm::step(0.1f,noiseVal);
    return noiseVal / 0.7f; // normalize to about [-1..1]
}



float returnCave(int x, int y, int z,float denom) {
    float noiseOffset = 1.0f;
    float fract = fbm(glm::vec2(x,z));
    float h1 = perlinNoise3D((glm::vec3(float(x)*noiseOffset,float(y)*noiseOffset,float(z)*noiseOffset)/denom)); // In Range 0 to 1
    float h = (h1+1.0)/2.0;
    float scalar = 255.f;
    float amp = 0.5;
    float hScaled = h * scalar;
    float bottomOffset = 0.f;
    float yLimit = hScaled + bottomOffset * fract;
    return yLimit;
}

bool isBlockStone(int x, int y, int z,float denom) {
    // float h = PerlinNoise(glm::vec2(float(x),float(z))); // In Range 0 to 1
    // float h = WorleyNoise(glm::vec2(float(x),float(z))); // In Range 0 to 1
    float h = fbm((glm::vec2(float(x),float(z))/denom)); // In Range 0 to 1
    float scalar = 100.f;
    float amp = 0.5;
    // for(int i = 0; i < 4; ++i){
    //     float h1 = fbm(glm::vec2(float(x),float(z))); // In Range 0 to 1
    //     h1 = 0.5 * (h1 + 1.0);
    //     h += h1 * amp;
    // }

    // h = glm::smoothstep(0.5f,0.9f,h);

    //  //std::cout << "H(Worley): " << h << std::endl;

    float hScaled = h * scalar;
    float bottomOffset = 128.f; //
    float yLimit = hScaled + bottomOffset;
    //  //std::cout << "yLimit: " << h << std::endl;

    return (y <= yLimit);
}

float returnBlockStone(int x, int z,float denom) {
    // float h = PerlinNoise(glm::vec2(float(x),float(z))); // In Range 0 to 1
    // float h = WorleyNoise(glm::vec2(float(x),float(z))); // In Range 0 to 1
    float h = fbm((glm::vec2(float(x),float(z))/denom)); // In Range 0 to 1
    float scalar = 100.f;
    float amp = 0.5;
    // for(int i = 0; i < 4; ++i){
    //     float h1 = fbm(glm::vec2(float(x),float(z))); // In Range 0 to 1
    //     h1 = 0.5 * (h1 + 1.0);
    //     h += h1 * amp;
    // }

    // h = glm::smoothstep(0.5f,0.9f,h);

    //  //std::cout << "H(Worley): " << h << std::endl;

    // h = (glm::smoothstep(0.5f,0.6f,h) * 0.9f + (0.1f*h));

    float hScaled = h * scalar;
    float bottomOffset = 128.f; //
    float yLimit = hScaled + bottomOffset;
    //  //std::cout << "yLimit: " << h << std::endl;

    return yLimit;
}




bool isBlockDirt(int x, int y, int z,float denom) {
    float h = fbm((glm::vec2(float(x),float(z))/denom)); // In Range 0 to 1
    float scalar = 20.f;
    float amp = 0.5;

    //  //std::cout << "H(Worley): " << h << std::endl;

    float hScaled = h * scalar;
    float bottomOffset = 128.f; //
    float yLimit = hScaled + bottomOffset;
    //  //std::cout << "yLimit: " << h << std::endl;

    return (y <= yLimit);
}


float returnBlockDirt(int x, int z,float denom) {
    float h = fbm((glm::vec2(float(x),float(z))/denom)); // In Range 0 to 1
    float scalar = 20.f;
    float amp = 0.5;

    //  //std::cout << "H(Worley): " << h << std::endl;

    float hScaled = h * scalar;
    float bottomOffset = 128.f; //
    float yLimit = hScaled + bottomOffset;
    //  //std::cout << "yLimit: " << h << std::endl;

    return yLimit;
}

float biomeBlender(int x, int z, float denom) {
    return fbm((glm::vec2(float(x),float(z))/denom));
}





float perlinWorm(int x, int y, int z) {
    float oct1 = perlinNoise3D(glm::vec3(x,y,z));
    float oct2 = perlinNoise3D(glm::vec3(x,y,z));
    float oct3 = perlinNoise3D(glm::vec3(x,y,z));
}



void Terrain::buildTrees(int x, int z){
    float treeNoise = PerlinNoise(glm::vec2(float(x)+0.1f,float(z)+0.1f) * 3.f);
    treeNoise = abs(treeNoise);
    std::cout << "TREE NOISE: " << treeNoise << std::endl;
    int offset = int(14 * treeNoise);
    std::cout << "Within Chunk Offset: " << offset << std::endl;
    int newX = x+offset+2;
    int newZ = z+offset+2;

    int groundLevel = 0;
    //Find ground level (first empty block)
     for(int blockY = 129; blockY<140; blockY++) {
        if(getGlobalBlockAt(newX,blockY,newZ) != EMPTY){

        } else {
            groundLevel = blockY;
            break;
        }
     }

     if(getGlobalBlockAt(newX,groundLevel-1,newZ) == WATER){
        //Don't build a tree on water
     } else {



         //Build the tree starting from ground level
         //Build the Trunk
        for(int blockY = groundLevel; blockY<groundLevel+12; blockY++) {
            setGlobalBlockAt(newX, blockY, newZ, STONE);
        }

        for(int blockY = groundLevel+6; blockY<groundLevel+12; blockY++){

            for(int blockX = newX-2; blockX<=newX+2; blockX++){
                for(int blockZ = newZ-2; blockZ<=newZ+2; blockZ++){
                    if(blockX != newX || blockZ != newZ){
                        setGlobalBlockAt(blockX, blockY, blockZ, LAVA);
                    }
                }

            }

        }

     }
}


void Terrain::populateChunk(int x, int z){ //CUSTOM METHOD
    //Archipelago
    int biomeDenom = 300;
    int mountainDenom = 30;
    int grassDenom = 30;


    //Bigger
    // int biomeDenom = 100;
    // int mountainDenom = 100;
    // int grassDenom = 100;


    for(int blockX = x; blockX< x+16; blockX++){
        for(int blockZ = z; blockZ< z+16; blockZ++){
            //Do magic
            int currX = blockX;
            int currZ = blockZ;
            float t = biomeBlender(currX,currZ,biomeDenom);
            float mountainH = returnBlockStone(currX,currZ,mountainDenom);
            mountainH = floor(mountainH);
            float grassH = returnBlockDirt(currX,currZ,grassDenom);
            grassH = floor(grassH);
            t = glm::smoothstep(0.5f,0.6f,t);
            //FORCE T
            t = 0.f;
            float adjustH = glm::mix(grassH,mountainH,t);
            adjustH = glm::floor(adjustH);

            //  //std::cout << "T(Biome): " << t << std::endl;
            for(int blockY = 0; blockY< 256; blockY++){ //GOING UP A COLUMN
                int currY = blockY;
                float caveH = returnCave(currX,currY,currZ,30.f);
                caveH = floor(caveH);
                //  //std::cout << "AdjustH: " << adjustH << std::endl;
                //Work with the current values
                if(currY >= 0 && currY <= 128) { //STONE 0 - 128

                    if(currY >= 10 && currY <= 128) {
                         //std::cout << caveH << std::endl;


                        //CAVE GEN 1
                        // if(currY > caveH) {
                        //     setGlobalBlockAt(currX, currY, currZ, EMPTY);
                        // } else if(currY == caveH){
                        //     setGlobalBlockAt(currX, currY, currZ, SNOW);
                        // } else {
                        //     setGlobalBlockAt(currX, currY, currZ, STONE);
                        // }

                        setGlobalBlockAt(currX, currY, currZ, STONE);


                    } else if(currY <= 128) {
                        setGlobalBlockAt(currX, currY, currZ, STONE);
                    }
                }

                else if(currY> 128 && currY<=255) { //Parse other Block Types
                    //  //std::cout << "After currY: " << currY << std::endl;
                    // currY*=adjustH;
                    // currY = adjustH;


                    if(t > 0.5 ) { //
                        // isBlockStone(currX,currY,currZ,30)
                        if(currY <= adjustH) { //STONE
                            if(currY > 200) {
                                setGlobalBlockAt(currX, currY, currZ, SNOW);
                            } else {
                                setGlobalBlockAt(currX, currY, currZ, STONE);
                            }
                        } else if(currY > 128 && currY<=138) { //WATER:
                            //If block has not been set yet, and is within y = 128-138, set to water
                            setGlobalBlockAt(currX, currY, currZ, WATER);
                        }
                    } else if(t <= 0.5) { //GRASSLAND BIOME
                        //isBlockDirt(currX,currY,currZ,30)
                        //  //std::cout << "Compare:" << currY << ", " << grassH << std::endl;
                        if(currY == adjustH) {
                            if(currY <138) {
                                setGlobalBlockAt(currX, currY, currZ, DIRT);
                            } else {
                                setGlobalBlockAt(currX, currY, currZ, GRASS);
                            }

                        } else if(currY < adjustH){ //DIRT & GRASS
                                setGlobalBlockAt(currX, currY, currZ, DIRT);
                        } else if(currY > 128 && currY<=138){ //WATER:
                            //If block has not been set yet, and is within y = 128-138, set to water
                            setGlobalBlockAt(currX, currY, currZ, WATER);
                        }
                    }

                    ///CAVE ENTRANCE GENERATION:
                    // if(currY > caveH){
                    //     setGlobalBlockAt(currX, currY, currZ, EMPTY);
                    // }
                }

            }



        }
    }


    buildTrees(x,z);



    //CARVE
    for(int blockX = x; blockX< x+16; blockX++){
        for(int blockZ = z; blockZ< z+16; blockZ++){
            for(int blockY = 0; blockY<= 138; blockY++){
                float offset = fbm(glm::vec2(float(blockX),float(blockZ)));

                if(blockY > 128){
                    float noise = perlinNoise3D(glm::vec3(blockX,blockY,blockZ) / 90.f);
                    if(noise > 0.05) {
                        // setGlobalBlockAt(blockX, blockY, blockZ, EMPTY);
                    } else {

                    }
                } else {
                    // float noise =  0.5 + 0.5 * Pseudo3dNoise(glm::vec3(float(blockX+0.3f)/2.f,float(blockY+0.3f)/2.f,float(blockZ+0.3f))/40.f);

                    // METHOD 2: Best so far
                    float noise1 = perlinNoise3D(glm::vec3(float(blockX+0.3f),float(blockZ+0.3f),float(blockY+0.3f)*5.f) / 40.f);

                    //METHOD 3
                    // float tempDenom = 1000.f;
                    // float newX = WorleyNoise(glm::vec2(blockX+0.3f,blockZ+0.3f)/tempDenom);
                    // float newY = WorleyNoise(glm::vec2(blockZ+0.3f,blockY+0.3f)/tempDenom);
                    // float newZ = WorleyNoise(glm::vec2(blockZ+0.3f,blockX+0.3f)/tempDenom);

                    // float noise = perlinNoise3D(glm::vec3(newX*blockX,newZ*blockZ,newY*blockY) / 400.f);

                    //METHOD 4: SECOND BEST
                    // float noise2 = perlinNoise3D(glm::vec3(blockX,blockZ,blockY) / 25.f);


                    float noise2 = perlinNoise3D(glm::vec3(blockX,blockY,blockZ) / 25.f);



                    float noise = noise2*0.2/noise1;


                    noise = abs(noise);
                    // std::cout<< "NOISE: " << noise << std::endl;
                    if(noise > 0.2) {
                        if(blockY < 25){
                            setGlobalBlockAt(blockX, blockY, blockZ, LAVA);

                        } else {
                            setGlobalBlockAt(blockX, blockY, blockZ, EMPTY);

                        }

                    } else {
                        // setGlobalBlockAt(blockX, blockY, blockZ, STONE);
                        // setGlobalBlockAt(blockX, blockY, blockZ, EMPTY);
                    }
                }
        }
     }
    }

}

void Terrain::CreateTestScene()
{
    // TODO: DELETE THIS LINE WHEN YOU DELETE m_geomCube!
    m_geomCube.createVBOdata();

    // Create the Chunks that will
    // store the blocks for our
    // initial world space
    for(int x = 0; x < 128; x += 16) {
        for(int z = 0; z < 128; z += 16) {
            instantiateChunkAt(x, z);
        }
    }
    // Tell our existing terrain set that
    // the "generated terrain zone" at (0,0)
    // now exists.
    m_generatedTerrain.insert(toKey(0, 0));




    //CUSTOM METHOD: SETTING BLOCKS FOR A CHUNK
    //Pass in X and Z


    // Create the basic terrain floor
    // for(int x = 0; x < 64; ++x) {
    //     for(int z = 0; z < 64; ++z) {
    //         if((x + z) % 2 == 0) {
    //             setGlobalBlockAt(x, 128, z, STONE);
    //         }
    //         else {
    //             setGlobalBlockAt(x, 128, z, DIRT);
    //         }
    //     }
    // }





    // // Add "walls" for collision testing
    // for(int x = 0; x < 64; ++x) {
    //     setGlobalBlockAt(x, 129, 16, GRASS);
    //     setGlobalBlockAt(x, 130, 16, GRASS);
    //     setGlobalBlockAt(x, 129, 48, GRASS);
    //     setGlobalBlockAt(16, 130, x, GRASS);
    // }
    // // Add a central column
    // for(int y = 129; y < 140; ++y) {
    //     setGlobalBlockAt(32, y, 32, GRASS);
    // }
}
