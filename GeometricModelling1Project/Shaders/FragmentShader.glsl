#version 330 core

uniform vec3 color;
uniform int clip;
uniform sampler2D clipTex;

uniform int useHeight;

in vec2 uv;
in vec3 normal;

out vec4 FragColor;

void main()
{
	if(useHeight==1)
	{
		vec3 n = normalize(normal);

		// A flat, horizontal surface has n.y = 1.
		// Steeper surfaces have a smaller n.y.
		float slope = 1.0 - clamp(n.y, 0.0, 1.0);

		// Darken steep slopes.
		float shading = 1.0 - 0.55 * slope;

		FragColor = vec4(color * shading, 1.0);
		return;
	}
	if(clip>=1)
	{
        float clipSignal = texture(clipTex, uv).r;
        if(clip==2)
        {
            clipSignal = 1.0f - clipSignal;
        }
		if(clipSignal < 0.5f)
		{
			discard;
		}
	}
	FragColor = vec4(color, 1.0f);
}