#version 150
// ^ Change this to version 130 if you have compatibility issues
// copied from flat
// Refer to the lambert shader files for useful comments

uniform sampler2D textureSampler;

// in vec4 fs_Col;
in vec4 fs_UV;
out vec4 out_Col;

void main()
{
    // Copy the color; there is no shading.
    // out_Col = fs_Col;

    // change UV offsets to map to minecraft textures?
    float u = fs_UV.x;
    float v = fs_UV.y;
    out_Col = texture(textureSampler, vec2(u, v));
}
