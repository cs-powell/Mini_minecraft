#version 150
// ^ Change this to version 130 if you have compatibility issues

//This is a vertex shader. While it is called a "shader" due to outdated conventions, this file
//is used to apply matrix transformations to the arrays of vertex data passed to it.
//Since this code is run on your GPU, each vertex is transformed simultaneously.
//If it were run on your CPU, each vertex would have to be processed in a FOR loop, one at a time.
//This simultaneous transformation allows your program to run much faster, especially when rendering
//geometry with millions of vertices.

uniform mat4 u_Model;       // The matrix that defines the transformation of the
                            // object we're rendering. In this assignment,
                            // this will be the result of traversing your scene graph.

uniform mat4 u_ModelInvTr;  // The inverse transpose of the model matrix.
                            // This allows us to transform the object's normals properly
                            // if the object has been non-uniformly scaled.

uniform mat4 u_ViewProj;    // The matrix that defines the camera's transformation.
                            // We've written a static matrix for you to use for HW2,
                            // but in HW3 you'll have to generate one yourself

uniform vec4 u_Color;       // When drawing the cube instance, we'll set our uniform color to represent different block types.

uniform int u_Time;

in vec4 vs_Pos;             // The array of vertex positions passed to the shader

in vec4 vs_Nor;             // The array of vertex normals passed to the shader

in vec4 vs_Col;             // The array of vertex colors passed to the shader.

uniform vec4 water; // ADDED BY CHRIS

out vec4 fs_Pos;
out vec4 fs_Nor;            // The array of normals that has been transformed by u_ModelInvTr. This is implicitly passed to the fragment shader.
out vec4 fs_LightVec;       // The direction in which our virtual light lies, relative to each vertex. This is implicitly passed to the fragment shader.
out vec4 fs_Col;            // The color of each vertex. This is implicitly passed to the fragment shader.
out vec4 fs_Water;

const vec4 lightDir = normalize(vec4(0.5, 1, 0.75, 0));  // The direction of our virtual light, which is used to compute the shading of
                                        // the geometry in the fragment shader.


vec3 random3( vec3 p3) {
    // return fract(sin(vec3(dot(p,vec2(127.1, 311.7)),
    //                       dot(p,vec2(269.5, 183.3)),
    //                       dot(p, vec2(420.6, 631.2))
    //                 )) * 43758.5453);

    vec3 p = fract(p3 * vec3(.1031,.11369,.13787));
   p += dot(p, p.yxz+19.19);
   return -1.0 + 2.0 * fract(vec3((p.x + p.y)*p.z, (p.x+p.z)*p.y, (p.y+p.z)*p.x));
}


float WorleyNoise(vec3 fsPos) {
    fsPos *= 25.0; // Now the space is 10x10 instead of 1x1. Change this to any number you want.
    vec3 uvInt = floor(fsPos);
    vec3 uvFract = fract(fsPos);

    float minDist = 1.0; // Minimum distance initialized to max.
    for(int y = -1; y <= 1; ++y) {
        for(int x = -1; x <= 1; ++x) {
            for(int z = -1; z<= 1;++z){

                vec3 neighbor = vec3(float(x), float(y),float(z)); // Direction in which neighbor cell lies
                vec3 point = random3(uvInt + neighbor); // Get the Voronoi centerpoint for the neighboring cell

                vec3 diff = neighbor + point - uvFract; // Distance between fragment coord and neighbor’s Voronoi point
                float dist = dot(diff,diff);
                minDist = min(minDist, dist);
            }


        }
    }
    return 1-minDist;
}

void main()
{
    fs_Water = water;


    if(water[0] == 1){
        int time = int(u_Time);
        float timePerturb = (time % 500) + 20;
        vec3 noise = vec3(WorleyNoise((vs_Pos.xyz * timePerturb)*2.0-1.0));
        // vec3 noise = vec3(WorleyNoise((vs_Pos.xyz * u_Time*0.005)*2.0-1.0));
        fs_Pos = vs_Pos * vec4(noise,noise[2]);

        // fs_Pos = vs_Pos / vec4(u_Time%40*0.2,u_Time%40*0.3,u_Time%40*0.4,u_Time%40*0.5);
    } else {
        fs_Pos = vs_Pos;
    }


    fs_Pos = vs_Pos; // ORIGINAL LINE
    fs_Col = vs_Col;                         // Pass the vertex colors to the fragment shader for interpolation

    mat3 invTranspose = mat3(u_ModelInvTr);
    fs_Nor = vec4(invTranspose * vec3(vs_Nor), 0);          // Pass the vertex normals to the fragment shader for interpolation.
                                                            // Transform the geometry's normals by the inverse transpose of the
                                                            // model matrix. This is necessary to ensure the normals remain
                                                            // perpendicular to the surface after the surface is transformed by
                                                            // the model matrix.

    vec4 modelposition = u_Model * vs_Pos;   // Temporarily store the transformed vertex positions for use below

    fs_LightVec = (lightDir);  // Compute the direction in which the light source lies

    gl_Position = u_ViewProj * modelposition;// gl_Position is a built-in variable of OpenGL which is
                                             // used to render the final positions of the geometry's vertices
}
