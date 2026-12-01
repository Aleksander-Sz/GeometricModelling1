#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 uvValue;

uniform sampler2D heightMap;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform int useHeight;
uniform vec2 materialSize;

out vec4 screenPos;
out vec2 uv;
out vec3 normal;
out vec3 worldPosition;

void main()
{
	uv = uvValue;
	vec3 pos = aPos;
    worldPosition = pos;
    
    vec3 n = vec3(0.0, 1.0, 0.0);
	if(useHeight==1)
	{
		ivec2 textureDimensions = textureSize(heightMap, 0);

		ivec2 texel = ivec2(round(
			uvValue * vec2(textureDimensions - ivec2(1))
		));

		// Retrieve the exact height assigned to this vertex.
		pos.y = texelFetch(heightMap, texel, 0).r;

		// Sample neighboring texels.
        int leftX  = max(texel.x - 1, 0);
        int rightX = min(texel.x + 1, textureDimensions.x - 1);

        int downZ = max(texel.y - 1, 0);
        int upZ   = min(texel.y + 1, textureDimensions.y - 1);

        float hLeft = texelFetch(
            heightMap, ivec2(leftX, texel.y), 0
        ).r;

        float hRight = texelFetch(
            heightMap, ivec2(rightX, texel.y), 0
        ).r;

        float hDown = texelFetch(
            heightMap, ivec2(texel.x, downZ), 0
        ).r;

        float hUp = texelFetch(
            heightMap, ivec2(texel.x, upZ), 0
        ).r;

        // Physical distance between sampled vertices.
        float dx = materialSize.x
                 * float(rightX - leftX)
                 / float(textureDimensions.x - 1);

        float dz = materialSize.y
                 * float(upZ - downZ)
                 / float(textureDimensions.y - 1);

        // Estimate the height derivatives.
        float dhdx = (hRight - hLeft) / dx;
        float dhdz = (hUp - hDown) / dz;

        // Surface normal in material-local coordinates.
        n = normalize(vec3(-dhdx, 1.0, -dhdz));
	}
    mat3 normalMatrix = mat3(
        transpose(inverse(model))
    );

    normal = normalize(normalMatrix * n);

	screenPos = gl_Position = projection * view * model * vec4(pos, 1.0);
}