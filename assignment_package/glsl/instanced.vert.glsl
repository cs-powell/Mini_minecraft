#version 400

//This is a vertex shader. While it is called a "shader" due to outdated conventions, this file
//is used to apply matrix transformations to the arrays of vertex data passed to it.
//Since this code is run on your GPU, each vertex is transformed simultaneously.
//If it were run on your CPU, each vertex would have to be processed in a FOR loop, one at a time.
//This simultaneous transformation allows your program to run much faster, especially when rendering
//geometry with millions of vertices.

uniform mat4 u_ViewProj;    // The matrix that defines the camera's transformation.
                            // We've written a static matrix for you to use for HW2,
                            // but in HW3 you'll have to generate one yourself

in vec4 vs_Pos;             // The array of vertex positions passed to the shader
in vec4 vs_Nor;             // The array of vertex normals passed to the shader

in vec3 vs_ColInstanced;    // The array of vertex colors passed to the shader.
in vec3 vs_OffsetInstanced; // Used to position each instance of the cube

out vec4 fs_Pos;
out vec4 fs_Nor;            // The array of normals that has been transformed by u_ModelInvTr. This is implicitly passed to the fragment shader.
out vec4 fs_LightVec;       // The direction in which our virtual light lies, relative to each vertex. This is implicitly passed to the fragment shader.
out vec4 fs_Col;            // The color of each vertex. This is implicitly passed to the fragment shader.

const vec4 lightDir = normalize(vec4(0.5, 1, 0.75, 0));  // The direction of our virtual light, which is used to compute the shading of
                                        // the geometry in the fragment shader.


const vec3 gradient;


vec3 noise2D( float p ) { //CUSTOM
    return fract(sin(vec2(p * 127.1,
                          p * 269.5)) *
                 43758.5453);
}

vec3 random3( vec2 p ) {
    return fract(sin(vec3(dot(p,vec2(127.1, 311.7)),
                          dot(p,vec2(269.5, 183.3)),
                          dot(p, vec2(420.6, 631.2))
                    )) * 43758.5453);
}

float surflet(vec3 p, vec3 gridPoint) {
    // Compute the distance between p and the grid point along each axis, and warp it with a
    // quintic function so we can smooth our cells
    vec3 t2 = abs(p - gridPoint);
    vec3 t = vec3(1.f) - 6.f * pow(t2, 5.f) + 15.f * pow(t2, 4.f) - 10.f * pow(t2, 3.f);
    // Get the random vector for the grid point (assume we wrote a function random2
    // that returns a vec2 in the range [0, 1])
    gradient = random3(gridPoint) * 2. - vec3(1., 1., 1.);
    // Get the vector from the grid point to P
    vec3 diff = p - gridPoint;
    // Get the value of our height field by dotting grid->P with our gradient
    float height = dot(diff, gradient);
    // Scale our height field (i.e. reduce it) by our polynomial falloff function
    return height * t.x * t.y * t.z;
}

float perlinNoise(vec2 uv) {
        float surfletSum = 0.f;
        // Iterate over the four integer corners surrounding uv
        for(int dx = 0; dx <= 1; ++dx) {
                for(int dy = 0; dy <= 1; ++dy) {
                        surfletSum += surflet(uv, floor(uv) + vec2(dx, dy));
                }
        }
        return surfletSum;
}


float perlinNoise3D(vec3 p) {
        float surfletSum = 0.f;
        // Iterate over the four integer corners surrounding uv
        for(int dx = 0; dx <= 1; ++dx) {
                for(int dy = 0; dy <= 1; ++dy) {
                        for(int dz = 0; dz <= 1; ++dz) {
                                surfletSum += surflet(p, floor(p) + vec3(dx, dy, dz));
                        }
                }
        }
        return surfletSum;
}



float interpNoise2D(float x, float y) {
    int intX = int(floor(x));
    float fractX = fract(x);
    int intY = int(floor(y));
    float fractY = fract(y);

    float v1 = noise2D(vec2(intX, intY));
    float v2 = noise2D(vec2(intX + 1, intY));
    float v3 = noise2D(vec2(intX, intY + 1));
    float v4 = noise2D(vec2(intX + 1, intY + 1));

    float i1 = mix(v1, v2, fractX);
    float i2 = mix(v3, v4, fractX);
    return mix(i1, i2, fractY);
}


float fbm(float x, float y) {
    float total = 0;
    float persistence = 0.5f;
    int octaves = 8;
    float freq = 2.f;
    float amp = 0.5f;
    for(int i = 1; i <= octaves; i++) {
        total += interpNoise2D(x * freq,
                               y * freq) * amp;

        freq *= 2.f;
        amp *= persistence;
    }
    return total;
}


float grasslandHeight(vec2 xz, float denom){
    float h = 0;
    float amp = 0.5;
    float freq = 256;
    for(int i = 0; i<4; ++i){
        vec2 offset = vec2(fbm(xz,denom), fbm(xz,denom + 30));
        float h1 = perlinNoise((xz+offset *75)/freq);
        h += h1*amp;

        amp *= 0.5;
        freq *= 0.5;
    }
    h= floor(75 * h * 100);
    return h;
}


float stoneHeight(vec2 xz, float denom){
    float h = 0;
    float amp = 0.5;
    float freq = 256;
    for(int i = 0; i<4; ++i){
        vec2 offset = vec2(fbm(xz,denom), fbm(xz,denom + 30));
        float h1 = perlinNoise((xz+offset *75)/freq);
        h += h1*amp;

        amp *= 0.5;
        freq *= 0.5;
    }
    h= floor(75 * h * 100);
    return h;
}


 // + vec2(1000)
float biomeblender(vec2 xz){
    return 0.5 * (perlinNoise(xz/1024) + 1.f);
}


void main()
{
    vec4 offsetPos = vs_Pos + vec4(vs_OffsetInstanced, 0.);
                            // Pass the vertex colors to the fragment shader for interpolation

    vec2 xz = vs_OffsetInstanced.xz;
    float grassH = grasslandHeight(xz,10000);
    float stoneH = stoneHeight(xz,10000);   //NOT FINISHED
    float t = biomeblender(xz);
    t = smoothstep(0.4,0.6,t);
    // t = step(0.5,t);

    float h = mix(stoneH,grassH, t);

    offsetPos.y *= h;
    fs_Pos = offsetPos;
    fs_Col = vec4(vs_ColInstanced, 1.);

    //FS_COL CONDITIONS???


    fs_Nor = vs_Nor;


    fs_LightVec = (lightDir);  // Compute the direction in which the light source lies

    gl_Position = u_ViewProj * offsetPos;    // gl_Position is a built-in variable of OpenGL which is
                                             // used to render the final positions of the geometry's vertices
}
