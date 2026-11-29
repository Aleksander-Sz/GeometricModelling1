#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 uvIn;

out vec3 vertexPos;
out vec2 uv;
out vec3 normal;

void main()
{
	normal = vec3(0.0, 1.0, 0.0);
	uv = uvIn;
	vertexPos = aPos;
	gl_Position = vec4(aPos, 1.0);
}