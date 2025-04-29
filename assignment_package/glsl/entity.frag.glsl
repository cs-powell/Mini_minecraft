#version 330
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

// uniform vec4 u_Color; // The color with which to render this instance of geometry.

uniform sampler2D textureSampler;

uniform float u_Time;

// These are the interpolated values out of the rasterizer, so you can't know
// their specific values without knowing the vertices that contributed to them
in vec4 fs_Pos;
in vec4 fs_Nor;
in vec4 fs_LightVec;
// in vec4 fs_Col;

in vec4 fs_UV; // NEW
uniform vec4 water; // ADDED BY CHRIS

out vec4 out_Col; // This is the final output color that you will see on your
// screen for the pixel that is currently being processed.

void main()
{

    float timeVar = float(u_Time/10);
    float x = cos(timeVar) * cos(180);
    float y = sin(timeVar);
    float z = cos(timeVar) * sin(180);
       // vec3 sunDir = normalize(vec3(0, 0.1, 1.0));
           // vec3 sunDir = normalize(vec3(0, -float(int(u_Time)%1000)/100, 0.5));
    vec3 sunDir = normalize(vec3(x, y, z));
    vec4 newLightVec = vec4(sunDir,0.f);
    float dayNightCycle = sin(u_Time/10) + 0.2;

    // animate WATER and LAVA NEW
    // if LAVA or WATER
    float tileWidth = 0.16;
    float lessTime = 0.00005;
    float uOffset = (fs_UV.z == 1.0) ? mod(u_Time * lessTime, 1.9) * tileWidth : 0.0;
     // float vOffset = (uOffset >= 1.0) ? mod(u_Time * 0.0008, 1.0) * tileWidth : 0.001;

    float u = fs_UV.x + uOffset;
    float v = fs_UV.y;



    // Get Texture COLOR, NEW
    vec4 diffuseColor = texture(textureSampler, vec2(u, v));
    if (diffuseColor.a == 0.f) {
        discard;
    }

    // // Add black lines between blocks (REMOVE WHEN YOU APPLY TEXTURES)
    // bool xBound = fract(fs_Pos.x) < 0.0125 || fract(fs_Pos.x) > 0.9875;
    // bool yBound = fract(fs_Pos.y) < 0.0125 || fract(fs_Pos.y) > 0.9875;
    // bool zBound = fract(fs_Pos.z) < 0.0125 || fract(fs_Pos.z) > 0.9875;
    // if((xBound && yBound) || (xBound && zBound) || (yBound && zBound)) {
    //     diffuseColor.rgb = vec3(0,0,0);
    // }

    // Calculate the diffuse term for Lambert shading
    // float diffuseTerm = dot(normalize(fs_Nor), normalize(fs_LightVec));
    float diffuseTerm = 0.f;
    if(dayNightCycle >= 0){
        diffuseTerm = dot(normalize(fs_Nor), normalize(newLightVec));
    } else {
        diffuseTerm = dot(normalize(fs_Nor), normalize(fs_Nor * -1));
    }

    // Avoid negative lighting values
    diffuseTerm = clamp(diffuseTerm, 0, 1);

    float ambientTerm = 0.2;
    float lightIntensity = diffuseTerm + ambientTerm;   //Add a small float value to the color multiplier
    //to simulate ambient lighting. This ensures that faces that are not
    //lit by our point light are not completely black.

    lightIntensity = lightIntensity; //TEST
    // Compute final shaded color


    vec3 blueFilter = vec3(1,1,2);
    vec3 redFilter = vec3(2,1,1);

    if(water[0] == 1) {
        out_Col = vec4(diffuseColor.rgb * lightIntensity * blueFilter, diffuseColor.a) ;
    } else if(water[0] == 2){
        out_Col = vec4(diffuseColor.rgb * lightIntensity * redFilter, diffuseColor.a) ;
    } else {
        out_Col = vec4(diffuseColor.rgb * lightIntensity, diffuseColor.a);
    }
}
