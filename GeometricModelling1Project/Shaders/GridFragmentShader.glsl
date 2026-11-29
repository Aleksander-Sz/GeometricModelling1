#version 330 core

in vec2 gridCoords;
in float distanceFromCamera;
in vec4 worldPos;

uniform mat4 view;

out vec4 FragColor;

void main()
{
    /*FragColor = vec4(1.0f,0.0f,1.0f,1.0f);return;*/
    float minorSpacing = 1.0;

    float minorsPerMajor = 5.0;

    float distanceFromCamera = length(view * worldPos);
    
    vec2 coord = gridCoords;

    // Anti-aliased grid distance
    vec2 minorCoord = coord / minorSpacing;
    vec2 grid = abs(fract(minorCoord - 0.5) - 0.5) / fwidth(minorCoord);

    // Minor lines
    float minorLine = min(grid.x, grid.y);

    // Major lines
    vec2 majorCoord = coord / minorsPerMajor;
    vec2 majorGrid = abs(fract(majorCoord - 0.5) - 0.5) / fwidth(majorCoord);
    float majorLine = min(majorGrid.x, majorGrid.y);

    float line = min(minorLine, majorLine);

    vec3 color = vec3(0.5);
    float fadeStart = 500.0;
    float fadeStop = 5000.0;

    // Major thicker lines
    if (majorLine < minorLine)
    {
        color = vec3(0.8);
        fadeStart = 100.0;
        fadeStop = 2000.0;
    }

    // Axis lines
    if (abs(coord.x) < fwidth(coord.x))
    {
        color = vec3(1,1,1);
        fadeStart = 100.0;
        fadeStop = 3000.0;
    }

    if (abs(coord.y) < fwidth(coord.y))
    {
        color = vec3(1,1,1);
        fadeStart = 200.0;
        fadeStop = 3000.0;
    }

    float alpha = 1.0 - clamp(line, 0.0, 1.0);
    
    if(distanceFromCamera > fadeStop)
        discard;

    float fade = 1.0 - smoothstep(fadeStart,fadeStop,distanceFromCamera);
    alpha *= fade;
    if (alpha <= 0.1)
        discard;
    FragColor = vec4(color, alpha);
}
