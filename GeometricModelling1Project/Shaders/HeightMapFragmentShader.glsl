#version 330 core

in vec3 worldPosition;

layout(location = 0) out float outHeight;

void main()
{
    outHeight = worldPosition.y;
}