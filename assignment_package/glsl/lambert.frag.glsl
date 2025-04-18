// ^ Change this to version 130 if you have compatibility issues

// This is a fragment shader. If you've opened this file first, please
// open and read lambert.vert.glsl before reading on.
// Unlike the vertex shader, the fragment shader actually does compute
// the shading of geometry. For every pixel in your program's output
// screen, the fragment shader is run for every bit of geometry that
// particular pixel overlaps. By implicitly interpolating the position
// data passed into the fragment shader by the vertex shader, the fragment shader
// can compute what color to apply to its pixel based on things like vertex
// position, light position, and vertex color.

uniform vec4 u_Color; // The color with which to render this instance of geometry.

// These are the interpolated values out of the rasterizer, so you can't know
// their specific values without knowing the vertices that contributed to them
in vec4 fs_Pos;
in vec4 fs_Nor;
in vec4 fs_LightVec;
in vec4 fs_Col;

uniform vec4 water;

uniform int u_Time;


out vec4 out_Col; // This is the final output color that you will see on your
// screen for the pixel that is currently being processed.
vec2 random2(vec2 p) {
    return fract(sin(vec2(dot(p, vec2(127.1, 311.7)),
                 dot(p, vec2(269.5,183.3))))
                 * 43758.5453);
}


float kernel[121] = float[](0.006849, 0.007239, 0.007559, 0.007795, 0.007941, 0.00799, 0.007941, 0.007795, 0.007559, 0.007239, 0.006849,
                            0.007239, 0.007653, 0.00799, 0.00824, 0.008394, 0.008446, 0.008394, 0.00824, 0.00799, 0.007653, 0.007239,
                            0.007559, 0.00799, 0.008342, 0.008604, 0.008764, 0.008819, 0.008764, 0.008604, 0.008342, 0.00799, 0.007559,
                            0.007795, 0.00824, 0.008604, 0.008873, 0.009039, 0.009095, 0.009039, 0.008873, 0.008604, 0.00824, 0.007795,
                            0.007941, 0.008394, 0.008764, 0.009039, 0.009208, 0.009265, 0.009208, 0.009039, 0.008764, 0.008394, 0.007941,
                            0.00799, 0.008446, 0.008819, 0.009095, 0.009265, 0.009322, 0.009265, 0.009095, 0.008819, 0.008446, 0.00799,
                            0.007941, 0.008394, 0.008764, 0.009039, 0.009208, 0.009265, 0.009208, 0.009039, 0.008764, 0.008394, 0.007941,
                            0.007795, 0.00824, 0.008604, 0.008873, 0.009039, 0.009095, 0.009039, 0.008873, 0.008604, 0.00824, 0.007795,
                            0.007559, 0.00799, 0.008342, 0.008604, 0.008764, 0.008819, 0.008764, 0.008604, 0.008342, 0.00799, 0.007559,
                            0.007239, 0.007653, 0.00799, 0.00824, 0.008394, 0.008446, 0.008394, 0.00824, 0.00799, 0.007653, 0.007239,
                            0.006849, 0.007239, 0.007559, 0.007795, 0.007941, 0.00799, 0.007941, 0.007795, 0.007559, 0.007239, 0.006849);

const int radius = 5;
const int dim = 11;

vec3 col;
vec4 beforeBlur;

void main()
{
    // Material base color (before shading)
    vec4 diffuseColor = fs_Col;

    // Add black lines between blocks (REMOVE WHEN YOU APPLY TEXTURES)
    bool xBound = fract(fs_Pos.x) < 0.0125 || fract(fs_Pos.x) > 0.9875;
    bool yBound = fract(fs_Pos.y) < 0.0125 || fract(fs_Pos.y) > 0.9875;
    bool zBound = fract(fs_Pos.z) < 0.0125 || fract(fs_Pos.z) > 0.9875;
    if((xBound && yBound) || (xBound && zBound) || (yBound && zBound)) {
        diffuseColor.rgb = vec3(0,0,0);
    }

    // Calculate the diffuse term for Lambert shading
    float diffuseTerm = dot(normalize(fs_Nor), normalize(fs_LightVec));
    // Avoid negative lighting values
    diffuseTerm = clamp(diffuseTerm, 0, 1);

    float ambientTerm = 0.2;
    float lightIntensity = diffuseTerm + ambientTerm;   //Add a small float value to the color multiplier
    //to simulate ambient lighting. This ensures that faces that are not
    //lit by our point light are not completely black.

    // Compute final shaded color
    // out_Col = vec4(diffuseColor.rgb * lightIntensity, diffuseColor.a);


    // vec3 p = vec3(fs_UV,u_Time*0.0005);


    //FOR BLUR
    vec3 avg = vec3(0.);
    vec3 blueFilter = vec3(1,1,2);
    vec3 redFilter = vec3(2,1,1);





    if(water[0] == 1) {
        vec4 beforeBlur = vec4(diffuseColor.rgb * lightIntensity * blueFilter, diffuseColor.a);

        for(int i = -radius ; i<radius+1 ; i++){
            for(int j = -radius ; j< radius+1 ; j++){
                ivec2 coord = ivec2(gl_FragCoord.x+i,gl_FragCoord.y+j);
                col = vec3(beforeBlur[0],beforeBlur[1],beforeBlur[2]);
                avg += col * kernel[i + radius + dim*(j+radius)];
            }
        }

       vec4 afterBlur = vec4(avg,diffuseColor.a);
        out_Col = afterBlur;
        // out_Col = vec4(diffuseColor.rgb * lightIntensity * blueFilter * noise, diffuseColor.a);
    } else if (water[0] == 2) {
        vec4 beforeBlur = vec4(diffuseColor.rgb * lightIntensity * redFilter, diffuseColor.a);

        for(int i = -radius ; i<radius+1 ; i++){
            for(int j = -radius ; j< radius+1 ; j++){
                ivec2 coord = ivec2(gl_FragCoord.x+i,gl_FragCoord.y+j);
                col = vec3(beforeBlur[0],beforeBlur[1],beforeBlur[2]);
                avg += col * kernel[i + radius + dim*(j+radius)];
            }
        }

       vec4 afterBlur = vec4(avg,diffuseColor.a);
        out_Col = afterBlur;

    }else {
        out_Col = vec4(diffuseColor.rgb * lightIntensity, diffuseColor.a);
    }
}
