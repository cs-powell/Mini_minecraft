#version 150

uniform mat4 u_ViewProj;    // We're actually passing the inverse of the viewproj
                            // from our CPU, but it's named u_ViewProj so we don't
                            // have to bother rewriting our ShaderProgram class

uniform ivec2 u_Dimensions; // Screen dimensions

uniform vec3 u_Eye; // Camera pos


uniform vec3 R; // Camera right
uniform vec3 U; // Camera up
uniform vec3 F; // Camera forward

uniform float u_Time;
uniform float u_Aspect;
uniform float u_FOV;

out vec4 outColor;

const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;

in vec2 fs_UV;
in vec4 fs_Pos;


//ORIGINAL PALETTES

// Sunset palette
// const vec3 sunset[5] = vec3[](vec3(255, 229, 119) / 255.0,
//                                vec3(254, 192, 81) / 255.0,
//                                vec3(255, 137, 103) / 255.0,
//                                vec3(253, 96, 81) / 255.0,
//                                vec3(57, 32, 51) / 255.0);

// Dusk palette
// const vec3 dusk[5] = vec3[](vec3(144, 96, 144) / 255.0,
//                             vec3(96, 72, 120) / 255.0,
//                             vec3(72, 48, 120) / 255.0,
//                             vec3(48, 24, 96) / 255.0,
//                             vec3(0, 24, 72) / 255.0);
const vec3 morning[5] = vec3[](vec3(255,233,166) / 255.0,
                               vec3(255,205,128) / 255.0,
                               vec3(255,246,207) / 255.0,
                               vec3(169,241,246) / 255.0,
                               vec3(255,219,0) / 255.0);

const vec3 daytime[5] = vec3[](vec3(235,206 , 235) / 255.0,
                               vec3(135, 206, 235) / 255.0,
                               vec3(135, 206, 235) / 255.0,
                               vec3(135, 206, 235) / 255.0,
                               vec3(135, 206, 235) / 255.0);


//TEST PALETTES
// const vec3 sunset[5] = vec3[](vec3(255,0 , 235) / 255.0,
//                                vec3(25, 206, 235) / 255.0,
//                                vec3(50, 206, 235) / 255.0,
//                                vec3(100, 206, 245) / 255.0,
//                                vec3(135, 206, 255) / 255.0);

const vec3 sunset[5] = vec3[](vec3(255, 229, 119) / 255.0,
                               vec3(254, 192, 81) / 255.0,
                               vec3(255, 137, 103) / 255.0,
                               vec3(253, 96, 81) / 255.0,
                               vec3(57, 32, 51) / 255.0);

// vec3(255, 206, 235) / 255.0)

// Dusk palette
const vec3 dusk[5] = vec3[](vec3(255, 206, 235) / 255.0,
                            vec3(255, 0, 128) / 255.0,
                            vec3(255, 206, 235) / 255.0,
                            vec3(255, 206, 235) / 255.0,
                            vec3(255, 206, 235) / 255.0);

const vec3 sunColor = vec3(255, 255, 190) / 255.0;
const vec3 bloodColor = vec3(255, 10, 10) / 255.0;

const vec3 cloudColor = sunset[3];

// vec2 sphereToUV(vec3 p) {
//     float phi = atan(p.z, p.x);
//     if(phi < 0) {
//         phi += TWO_PI;
//     }
//     float theta = acos(p.y);
//     return vec2(1 - phi / TWO_PI, 1 - theta / PI);
// }


vec2 random2( vec2 p ) {
    return fract(sin(vec2(dot(p,vec2(127.1,311.7)),dot(p,vec2(269.5,183.3))))*43758.5453);
}

vec3 random3( vec3 p ) {
    return fract(sin(vec3(dot(p,vec3(127.1, 311.7, 191.999)),
                          dot(p,vec3(269.5, 183.3, 765.54)),
                          dot(p, vec3(420.69, 631.2,109.21))))
                 *43758.5453);
}

float WorleyNoise3D(vec3 p)
{
    // Tile the space
    vec3 pointInt = floor(p);
    vec3 pointFract = fract(p);

    float minDist = 1.0; // Minimum distance initialized to max.

    // Search all neighboring cells and this cell for their point
    for(int z = -1; z <= 1; z++)
    {
        for(int y = -1; y <= 1; y++)
        {
            for(int x = -1; x <= 1; x++)
            {
                vec3 neighbor = vec3(float(x), float(y), float(z));

                // Random point inside current neighboring cell
                vec3 point = random3(pointInt + neighbor);

                // Animate the point
                point = 0.5 + 0.5 * sin(u_Time * 0.01 + 6.2831 * point); // 0 to 1 range

                // Compute the distance b/t the point and the fragment
                // Store the min dist thus far
                vec3 diff = neighbor + point - pointFract;
                float dist = length(diff);
                minDist = min(minDist, dist);
            }
        }
    }
    return minDist;
}

float WorleyNoise(vec2 uv)
{
    // Tile the space
    vec2 uvInt = floor(uv);
    vec2 uvFract = fract(uv);

    float minDist = 1.0; // Minimum distance initialized to max.

    // Search all neighboring cells and this cell for their point
    for(int y = -1; y <= 1; y++)
    {
        for(int x = -1; x <= 1; x++)
        {
            vec2 neighbor = vec2(float(x), float(y));

            // Random point inside current neighboring cell
            vec2 point = random2(uvInt + neighbor);

            // Animate the point
            point = 0.5 + 0.5 * sin(u_Time * 0.01 + 6.2831 * point); // 0 to 1 range

            // Compute the distance b/t the point and the fragment
            // Store the min dist thus far
            vec2 diff = neighbor + point - uvFract;
            float dist = length(diff);
            minDist = min(minDist, dist);
        }
    }
    return minDist;
}

float worleyFBM(vec3 uv) {
    float sum = 0;
    float freq = 4;
    float amp = 0.5;
    for(int i = 0; i < 8; i++) {
        sum += WorleyNoise3D(uv * freq) * amp;
        freq *= 2;
        amp *= 0.5;
    }
    return sum;
}

//#define RAY_AS_COLOR
//#define SPHERE_UV_AS_COLOR
#define WORLEY_OFFSET


struct Ray {
    vec3 origin;
    vec3 dir;
};


Ray raycast(){
    vec3 ref = u_Eye + F;

    vec3 V = U * tan(radians(u_FOV /2.f));
    vec3 H = R * tan(radians(u_FOV /2.f) * u_Aspect);

    // float sx = fs_UV.x * 2 - 1;
    // float sy = fs_UV.y * 2 - 1;


    float sx = fs_UV.x * 2 - 1;
    float sy = fs_UV.y * 2 - 1;


    vec3 P = ref + sx * H + sy * V;
    Ray result;
    result.origin = u_Eye;
    result.dir = normalize(P-u_Eye);

    return result;
}



//SAMPLE CODE
vec3 morningLerp(float t) {
    t *= 4;
    float fract_t = fract(t);
    int low_t = int(floor(t));
    int high_t = low_t + 1;
    return mix(morning[low_t], morning[high_t], fract_t);
}

vec3 dayLerp(float t) {
    t *= 4;
    float fract_t = fract(t);
    int low_t = int(floor(t));
    int high_t = low_t + 1;
    return mix(daytime[low_t], daytime[high_t], fract_t);
}


vec3 sunsetLerp(float t) {
    t *= 4;
    float fract_t = fract(t);
    int low_t = int(floor(t));
    int high_t = low_t + 1;
    return mix(sunset[low_t], sunset[high_t], fract_t);
}

// lerps through sunset colors for a nice dusk skyline
vec3 duskLerp(float t) {
    t *= 4;
    float fract_t = fract(t);
    int low_t = int(floor(t));
    int high_t = low_t + 1;
    return mix(dusk[low_t], dusk[high_t], fract_t);
}



void main()
{
    Ray ray = raycast();

    float t = clamp(dot(ray.dir, vec3(0, 1, 0)), 0, 1);
    //Sun and Moon Movement based on U_Time
    float timeVar = float(u_Time/10);
    float x = cos(timeVar) * cos(180);
    float y = sin(timeVar);
    float z = cos(timeVar) * sin(180);
    vec3 sunDir = normalize(vec3(x, y, z));



    float angle = acos(dot(ray.dir, sunDir)) * 360.0 / PI;

    //Sun representations
    vec3 sunC1 = normalize(vec3(x, y, z));
    vec3 sunC2 = normalize(vec3(x, y, z)*-1);
    vec3 sunC3 = normalize(vec3(x, y, z));
    vec3 sunC4 = normalize(vec3(x, y, z));
    vec2 offset = vec2(worleyFBM(sunC4));
    offset *= 2.0;
    offset -= vec2(1.0);
    sunC4 = vec3(sunC4.x, sunC4.y, sunC4.z);
    //12
    //34
    float angle1 = acos(dot(ray.dir, sunC1)) * 360.0 / PI;
    float angle2 = acos(dot(ray.dir, sunC2)) * 360.0 / PI;
    float angle3 = acos(dot(ray.dir, sunC3)) * 360.0 / PI;
    float angle4 = acos(dot(ray.dir, sunC4)) * 360.0 / PI;
    float sunSize1 = 10;

    float dayNightCycle = sin(u_Time/10) + 0.2;

    //Alternative Star Noise Setups
    // float starNoise = WorleyNoise3D(fs_Pos.xyz * 10);
    // float starNoise = WorleyNoise3D(vec3(0.5,0.5,0.5) * 10);
    // float starNoise = worleyFBM(fs_Pos.xyz * 10);
    float starNoise = worleyFBM(ray.dir *100);

    // float starFlicker = float((int(u_Time)%200))/200.f;
    float starFlicker = WorleyNoise(ray.dir.xz );



    // vec3 dirInt = vec3((dot(sunDir.xyz * -1,ray.dir)));
    vec3 dirInt = vec3(1.f);


    if(angle1< sunSize1 || angle2< sunSize1 || angle3< sunSize1 || angle4 < sunSize1) {

        vec4 skyColor1 = vec4(mix(morningLerp(t),dayLerp(t),dayNightCycle) * dayNightCycle* dirInt,1.f);

        if(angle1 < sunSize1) {
                        outColor = vec4(sunColor,1);
        }

        if(angle2 < sunSize1) {
                        outColor = vec4(vec3(0,0,1),1);
        }

        if(angle3 < sunSize1) {
                        outColor = vec4(vec3(0,1,0),1);
        }
        if(angle4 < sunSize1) {
                outColor = vec4(vec3(1,0,0),1);

            if(angle4 < sunSize1/2) {
                            outColor = vec4(sunColor,1);
            } else if (angle4 < sunSize1) {
                outColor = mix(vec4(sunColor,1),skyColor1,((angle - angle/2) / 22.5)*x);
            }
        }

    } else {
        //Creating Night and Day
        if(ray.dir.y > -0.2) {

            if(dayNightCycle <= 0){
                if(starNoise < 0.3) {
                    dayNightCycle = dayNightCycle *-1;
                    outColor = (vec4(0.5f,0.5f,0.5f,1.f) + vec4(0.5f,0.5f,0.5f,1.f)*starFlicker)  * vec4(dayNightCycle,dayNightCycle,dayNightCycle,1.f);
                } else {

                    outColor = vec4(vec3(0.f),1.f);
                }
            } else {
                //Shift dayNight Cycle into a 0->2 Range
                // dayNightCycle = dayNightCycle + 1.f;

                if(dayNightCycle > 0 && dayNightCycle <=0.5){ //Horizon to 45, 45 down to Horizon
                    outColor = vec4(mix(morningLerp(t),dayLerp(t),dayNightCycle) * dayNightCycle* dirInt,1.f) ;

                } else if (dayNightCycle > 0.5 && dayNightCycle <=1.2f){ //45 to Apex, Apex to 45
                    // outColor = vec4(dayLerp(t) * dayNightCycle,1.f);
                    vec4 skyColor= vec4(mix(morningLerp(t),dayLerp(t),dayNightCycle) * dayNightCycle* dirInt,1.f) ;

                    outColor = skyColor;

                } else {
                    // outColor = vec4(morningLerp(t) * dayNightCycle,1.f); //Back to Morning
                    outColor = vec4(1,0,0,1);
                }


            }
        } else {
                outColor = vec4(sunsetLerp(t),1.f);
        }
    }


}


