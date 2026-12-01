#version 410 core

layout (quads, equal_spacing, ccw) in;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

in vec3 tcsPos[];
in vec2 uvBase[];

out vec2 uvGlobal;
out vec2 uvLocal;
out vec3 normal;
out vec3 worldPosition;

vec3 Bezier(float t, vec3 p0, vec3 p1, vec3 p2, vec3 p3)
{
	vec3 v01 = mix(p0, p1, t);
	vec3 v11 = mix(p1, p2, t);
	vec3 v21 = mix(p2, p3, t);

	vec3 v02 = mix(v01, v11, t);
	vec3 v12 = mix(v11, v21, t);

	return mix(v02, v12, t);
}

void main()
{
	float u = gl_TessCoord.x;
    float v = gl_TessCoord.y;

    uvGlobal =
    uvBase[0] * (1-u)*(1-v) +
    uvBase[3] * u*(1-v) +
    uvBase[12] * (1-u)*v +
    uvBase[15] * u*v;
    uvLocal = gl_TessCoord.xy;
    normal = vec3(0.0, 1.0, 0.0);

    vec3 curve0 = Bezier(u,
        tcsPos[0],
        tcsPos[1],
        tcsPos[2],
        tcsPos[3]);

    vec3 curve1 = Bezier(u,
        tcsPos[4],
        tcsPos[5],
        tcsPos[6],
        tcsPos[7]);

    vec3 curve2 = Bezier(u,
        tcsPos[8],
        tcsPos[9],
        tcsPos[10],
        tcsPos[11]);

    vec3 curve3 = Bezier(u,
        tcsPos[12],
        tcsPos[13],
        tcsPos[14],
        tcsPos[15]);

    vec3 position = Bezier(v,
        curve0,
        curve1,
        curve2,
        curve3);
    worldPosition = position;

    gl_Position =
        projection *
        view *
        model *
        vec4(position, 1.0);
}