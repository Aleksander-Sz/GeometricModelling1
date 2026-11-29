#version 410 core

layout (location = 0) in vec3 aPos;

out vec3 vertexPos;
out vec3 normal;

void main()
{
	normal = vec3(0.0, 1.0, 0.0);
	vertexPos = aPos;
	gl_Position = vec4(aPos, 1.0);
}