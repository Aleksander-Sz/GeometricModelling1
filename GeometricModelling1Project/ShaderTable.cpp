#include "ShaderTable.h"

ShaderTable::ShaderTable()
{
	currentRenderTarget=MAIN;
	shader = Shader("Shaders/VertexShader.glsl", "Shaders/FragmentShader.glsl");
	tessellationShader = Shader("Shaders/BezierVertexShader.glsl", "Shaders/BezierTessellationControlShader.glsl", "Shaders/BezierTessellationEvaluationShader.glsl", "Shaders/FragmentShader.glsl");
	surfaceC0TessellationShader = Shader("Shaders/SurfaceVertexShader.glsl", "Shaders/SurfaceTessellationControlShader.glsl", "Shaders/SurfaceTessellationEvaluationShader.glsl", "Shaders/SurfaceFragmentShader.glsl");
	surfaceC2TessellationShader = Shader("Shaders/SurfaceVertexShader.glsl", "Shaders/SurfaceTessellationControlShader.glsl", "Shaders/SurfaceC2TessellationEvaluationShader.glsl", "Shaders/SurfaceFragmentShader.glsl");
	gregoryShader = Shader("Shaders/BezierVertexShader.glsl", "Shaders/GregoryTessellationControlShader.glsl", "Shaders/GregoryTessellationEvaluationShader.glsl", "Shaders/FragmentShader.glsl");
	heightMapMainShader = Shader("Shaders/VertexShader.glsl", "Shaders/HeightMapFragmentShader.glsl");
	heightMapTessellationShader = Shader("Shaders/BezierVertexShader.glsl", "Shaders/BezierTessellationControlShader.glsl", "Shaders/BezierTessellationEvaluationShader.glsl", "Shaders/HeightMapFragmentShader.glsl");
	heightMapSurfaceC0TessellationShader = Shader("Shaders/SurfaceVertexShader.glsl", "Shaders/SurfaceTessellationControlShader.glsl", "Shaders/SurfaceTessellationEvaluationShader.glsl", "Shaders/HeightMapSurfaceFragmentShader.glsl");
	heightMapSurfaceC2TessellationShader = Shader("Shaders/SurfaceVertexShader.glsl", "Shaders/SurfaceTessellationControlShader.glsl", "Shaders/SurfaceC2TessellationEvaluationShader.glsl", "Shaders/HeightMapSurfaceFragmentShader.glsl");
	heightMapGregoryShader = Shader("Shaders/BezierVertexShader.glsl", "Shaders/GregoryTessellationControlShader.glsl", "Shaders/GregoryTessellationEvaluationShader.glsl", "Shaders/HeightMapFragmentShader.glsl");
}

ShaderTable& ShaderTable::getInstance()
{
	static ShaderTable instance;
	return instance;
}

Shader& ShaderTable::GetShader()
{
	if(currentRenderTarget == MAIN)
	{
		return shader;
	}
	if (currentRenderTarget == HEIGHTMAP)
	{
		return heightMapMainShader;
	}
}

Shader& ShaderTable::GetTessellationShader()
{
	if (currentRenderTarget == MAIN)
	{
		return tessellationShader;
	}
	if (currentRenderTarget == HEIGHTMAP)
	{
		return heightMapTessellationShader;
	}
}

Shader& ShaderTable::GetSurfaceC0TessellationShader()
{
	if (currentRenderTarget == MAIN)
	{
		return surfaceC0TessellationShader;
	}
	if (currentRenderTarget == HEIGHTMAP)
	{
		return heightMapSurfaceC0TessellationShader;
	}
}

Shader& ShaderTable::GetSurfaceC2TessellationShader()
{
	if (currentRenderTarget == MAIN)
	{
		return surfaceC2TessellationShader;
	}
	if (currentRenderTarget == HEIGHTMAP)
	{
		return heightMapSurfaceC2TessellationShader;
	}
}

Shader& ShaderTable::GetGregoryShader()
{
	if (currentRenderTarget == MAIN)
	{
		return gregoryShader;
	}
	if (currentRenderTarget == HEIGHTMAP)
	{
		return heightMapGregoryShader;
	}
}

