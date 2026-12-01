#pragma once
#include "Shader.h"

class ShaderTable
{
private:
	ShaderTable();
	ShaderTable(ShaderTable const&) = delete;
	ShaderTable& operator=(const ShaderTable&) = delete;
public:
	static ShaderTable& getInstance();
	Shader& GetShader();
	Shader& GetTessellationShader();
	Shader& GetSurfaceC0TessellationShader();
	Shader& GetSurfaceC2TessellationShader();
	Shader& GetGregoryShader();
	enum RenderTarget
	{
		MAIN,
		HEIGHTMAP,
	};
	RenderTarget currentRenderTarget;

	Shader shader;
	Shader tessellationShader;
	Shader surfaceC0TessellationShader;
	Shader surfaceC2TessellationShader;
	Shader gregoryShader;
	Shader heightMapMainShader;
	Shader heightMapTessellationShader;
	Shader heightMapSurfaceC0TessellationShader;
	Shader heightMapSurfaceC2TessellationShader;
	Shader heightMapGregoryShader;
};