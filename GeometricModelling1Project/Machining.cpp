#include "Machining.h"
#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"

PathSimulator::PathSimulator()
{
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	float center[] = { 0.0f,0.0f,0.0f };
	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, 3 * sizeof(float), center, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 3, (void*)0);

	glBindVertexArray(0);
}

void PathSimulator::LoadGCode(const char* filename)
{
	// Parse tool information from the file extension.
	const std::string extension =
		std::filesystem::path(filename).extension().string();

	if (extension.size() != 4 ||
		(extension[1] != 'f' && extension[1] != 'k') ||
		!std::isdigit(static_cast<unsigned char>(extension[2])) ||
		!std::isdigit(static_cast<unsigned char>(extension[3])))
	{
		return;
		// Wrong extension
	}

	isToolSpherical = (extension[1] == 'k');

	toolDiameter = static_cast<float>(
		(extension[2] - '0') * 10 + (extension[3] - '0'));

	if (toolDiameter <= 0.0f)
		return; // Wrong diameter

	simulationInProgress = false;
	commands.clear();
	std::ifstream file(filename);
	if (!file.is_open())
		return; // Failed to open file
	std::string line;
	while (std::getline(file, line))
	{
		commands.push_back(GCommand(line));
	}
	file.close();

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, (commands.size() + 1) * 3 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	uploadedSteps = 0;
}

void PathSimulator::StartSimulation()
{
	if (commands.size() < 1)
		return;
	simulationInProgress = true;
	finishedSteps = 0;
	currentStep = 0.0;
	lastTimestamp = std::chrono::high_resolution_clock::now();
	finishNow = false;
	uploadedSteps = 0;
}

void PathSimulator::FinishSimulation()
{
	if (simulationInProgress)
		finishedSteps = 0;
	simulationInProgress = true;
	finishNow = true;
}

void PathSimulator::Draw(Shader& shader)
{
	if(displayMaterial)
		Material.Draw(shader);
	if (simulationInProgress)
	{
		// get time difference
		auto now = std::chrono::high_resolution_clock::now();
		double dt = std::chrono::duration<double>(now - lastTimestamp).count();
		lastTimestamp = now;
		currentStep += dt * stepsPerSecond;
		size_t simulationStep = static_cast<size_t>(currentStep);
		float stepProgress = static_cast<float>(currentStep - simulationStep);

		const size_t lastSegment = commands.size() - 1;
		size_t targetStep = finishNow ? lastSegment : std::min(simulationStep, lastSegment);

		// Instant finish
		if (finishNow)
		{
			simulationStep = commands.size() - 2;
		}

		if (simulationStep >= commands.size()-1)
		{
			simulationInProgress = false;
		}
		else
		{
			aa::vec3 headLocationA = commands[simulationStep].xyz();
			aa::vec3 headLocationB = commands[simulationStep+1].xyz();

			aa::vec3 headLocationInterpolated = headLocationA * (1.0f - stepProgress) + headLocationB * stepProgress;

			shader.use();
			glBindVertexArray(VAO);
			aa::mat4 model = aa::translate(headLocationInterpolated) * aa::scale(0.0f);
			shader.setMat4("model", model);
			shader.setVec3("color", aa::vec3(0.0f, 1.0f, 0.0f));
			glPointSize(10.0f);
			glDrawArrays(GL_POINTS, 0, 1);
			shader.setMat4("model", aa::mat4::identity());
			shader.setVec3("color", aa::vec3(0.5f, 1.0f, 0.5f));
			glLineWidth(1.0f);
			glDrawArrays(GL_LINE_STRIP, 0, uploadedSteps);

			// Remove the material if the next segment is finished

			while (targetStep > finishedSteps)
			{
				aa::vec3 start = commands[finishedSteps].xyz();
				aa::vec3 end = commands[finishedSteps + 1].xyz();
				Material.ApplyToolpathSegment(start, end, toolDiameter, isToolSpherical);
				finishedSteps++;
			}

			if (finishNow)
			{
				simulationInProgress = false;
				finishNow = false;
			}
		}
		while (simulationStep >= uploadedSteps)
		{
			float nextPos[3] = { commands[uploadedSteps].x, commands[uploadedSteps].y, commands[uploadedSteps].z };
			glBindBuffer(GL_ARRAY_BUFFER, VBO);
			glBufferSubData(GL_ARRAY_BUFFER, uploadedSteps * 3 * sizeof(float), sizeof(nextPos), nextPos);
			uploadedSteps++;
		}
	}

	shader.use();
	glBindVertexArray(VAO);
	shader.setMat4("model", aa::mat4::identity());
	shader.setVec3("color", aa::vec3(0.5f, 1.0f, 0.5f));
	glLineWidth(1.0f);
	glDrawArrays(GL_LINE_STRIP, 0, uploadedSteps);
	
	glBindVertexArray(0);
	
}

void PathSimulator::NewMaterial(float _x, float _z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset)
{
	Material = MachinedMaterial(_x, _z, _resolutionX, _resolutionZ, _offset);
}

GCommand::GCommand(CommandType _command, float _x, float _y, float _z)
{
	command = _command;
	x = _x;
	y = _y;
	z = _z;
}

GCommand::GCommand(std::string line)
{
	static float prevX, prevY, prevZ;
	command = CommandType::UNDEF;
	x = prevX;
	y = prevY;
	z = prevZ;
	size_t i = 0;
	size_t len = line.length();
	while (i < len && std::isspace(line[i])) {
		i++;
	}

	if (i < len && line[i] == 'N') {
		i++;

		std::string num_str = "";
		while (i < line.length() && std::isdigit(line[i])) {
			num_str += line[i];
			i++;
		}
		if (!num_str.empty()) {
			//result.line_number = std::stoi(num_str);
		}
	}
	if (i < len && std::isalpha(line[i])) {
		char command_letter = line[i];
		i++;

		int command_num = -1;
		std::string cmd_num_str = "";
		while (i < len && std::isdigit(line[i])) {
			cmd_num_str += line[i];
			i++;
		}
		if (!cmd_num_str.empty()) {
			command_num = std::stoi(cmd_num_str);
		}

		if (command_letter == 'G' && command_num == 0)
		{
			command = CommandType::G00;
		}
		else if (command_letter == 'G' && command_num == 1)
		{
			command = CommandType::G01;
		}
	}
	while (i < len) {
		if (std::isspace(line[i])) {
			i++;
			continue;
		}
		if (i < len - 1)
		{
			if (line[i] == '/' && line[i] == '/')
				break;
		}

		if (std::isalpha(line[i])) {
			char param_letter = line[i++];
			std::string val_str = "";

			while (i < len && (std::isdigit(line[i]) || line[i] == '.' || line[i] == '-')) {
				val_str += line[i++];
			}

			if (!val_str.empty()) {
				float value = std::stof(val_str);
				if (param_letter == 'X')
					prevX = x = -value;
				else if (param_letter == 'Z') // Z and Y swapped on purpose
					prevY = y = value;
				else if (param_letter == 'Y')
					prevZ = z = value;
			}
		}
		else {
			i++;
		}
	}
}

aa::vec3 GCommand::xyz()
{
	return aa::vec3(x, y, z);
}

MachinedMaterial::MachinedMaterial(float x, float z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset)
{
	resolutionX = _resolutionX;
	resolutionZ = _resolutionZ;
	sizeX = x;
	sizeZ = z;
	offset = _offset;
	heights.assign(static_cast<size_t>(resolutionX + 1) * (resolutionZ + 1), 50.0f);

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);
	vertices.clear();
	indices.clear();
	for (int i = 0; i <= resolutionX; i++)
	{
		for (int j = 0; j <= resolutionZ; j++)
		{
			// vertices
			float xval = x * static_cast<float>(i) / resolutionX;
			float yval = 0.0f;
			float zval = z * static_cast<float>(j) / resolutionZ;
			vertices.push_back(xval + offset.x);
			vertices.push_back(yval);
			vertices.push_back(zval + offset.z);
			// uv coords
			vertices.push_back(static_cast<float>(i) / resolutionX);
			vertices.push_back(static_cast<float>(j) / resolutionZ);
			// indices
			if (i == resolutionX || j == resolutionZ)
				continue; // skip the last row and column to avoid wrapping issues
			unsigned int v0 = i * (resolutionZ + 1) + j;
			unsigned int v1 = i * (resolutionZ + 1) + (j + 1);
			unsigned int v2 = (i + 1) * (resolutionZ + 1) + j;
			unsigned int v3 = (i + 1) * (resolutionZ + 1) + (j + 1);
			// Triangle 1
			indices.push_back(v0);
			indices.push_back(v1);
			indices.push_back(v2);

			// Triangle 2
			indices.push_back(v2);
			indices.push_back(v1);
			indices.push_back(v3);
		}
	}
	//prepare for drawing
	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

	// Define the stride: Total size of ONE vertex (3 floats for Pos + 2 floats for UV)
	GLsizei stride = sizeof(float) * 5;

	// Attribute 0: Position (3D Coordinates)
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);

	// Attribute 1: UV Coordinates (2D Texture Coordinates)
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float) * 3)); // Starts after 3 floats

	glBindVertexArray(0);

	//Texture:

	const int width = static_cast<int>(resolutionX) + 1;
	const int height = static_cast<int>(resolutionZ) + 1;

	glGenTextures(1, &heightTexture);
	glBindTexture(GL_TEXTURE_2D, heightTexture);

	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		GL_R32F,
		width,
		height,
		0,
		GL_RED,
		GL_FLOAT,
		heights.data()
	);

	// One texel per vertex: no interpolation between heights.
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	// Keep sampling within the texture.
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindTexture(GL_TEXTURE_2D, 0);
}

void MachinedMaterial::Draw(Shader& shader)
{
	shader.use();
	shader.setVec3("color", aa::vec3(0.8f, 0.8f, 0.8f));
	shader.setMat4("model", aa::mat4::identity());
	shader.setInt("useHeight", 1);
	shader.setVec2("materialSize", aa::vec2(sizeX, sizeZ));
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, heightTexture);
	shader.setInt("heightMap", 0);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);
	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
	shader.setInt("useHeight", 0);
	//glDisable(GL_DEPTH_TEST);
}

void MachinedMaterial::ResetHeight(float height)
{
	const unsigned int width = resolutionX + 1;
	const unsigned int heightCount = resolutionZ + 1;

	heights.assign(static_cast<size_t>(resolutionX + 1) * (resolutionZ + 1), height);

	glBindTexture(GL_TEXTURE_2D, heightTexture);

	glTexSubImage2D(
		GL_TEXTURE_2D,
		0,
		0, 0,
		width,
		heightCount,
		GL_RED,
		GL_FLOAT,
		heights.data()
	);

	glBindTexture(GL_TEXTURE_2D, 0);
}

void MachinedMaterial::SetHeightMap(const std::vector<float>& newHeights)
{
	if (newHeights.size() != heights.size())
	{
		CallError("Height map size mismatch!");
		return;
	}
	heights = newHeights;
	const unsigned int width = resolutionX + 1;
	const unsigned int heightCount = resolutionZ + 1;
	glBindTexture(GL_TEXTURE_2D, heightTexture);
	glTexSubImage2D(
		GL_TEXTURE_2D,
		0,
		0, 0,
		width,
		heightCount,
		GL_RED,
		GL_FLOAT,
		heights.data()
	);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void MachinedMaterial::ApplyToolpathSegment(
	const aa::vec3& start,
	const aa::vec3& end,
	float toolDiameter,
	bool isSpherical) // TODO: error on fast movement inside of the material
{
	if (toolDiameter <= 0.0f)
		return;

	const float radius = toolDiameter * 0.5f;
	const float radiusSquared = radius * radius;

	const unsigned int width = resolutionX + 1;
	const unsigned int heightCount = resolutionZ + 1;

	const aa::vec3 localStart(
		start.x - offset.x,
		start.y - offset.y,
		start.z - offset.z
	);

	const aa::vec3 localEnd(
		end.x - offset.x,
		end.y - offset.y,
		end.z - offset.z
	);

	// Tool movement in the horizontal XZ plane.
	const float dx = localEnd.x - localStart.x;
	const float dz = localEnd.z - localStart.z;
	const float lengthSquared = dx * dx + dz * dz;

	// Ignore purely vertical movements.
	//if (lengthSquared < 1e-12f)
	//	return;

	// Limit iteration to the segment's bounding box,
	// expanded by the tool radius.
	const float minX = std::min(localStart.x, localEnd.x) - radius;
	const float maxX = std::max(localStart.x, localEnd.x) + radius;
	const float minZ = std::min(localStart.z, localEnd.z) - radius;
	const float maxZ = std::max(localStart.z, localEnd.z) + radius;

	const int firstI = std::max(0, static_cast<int>(std::ceil(minX / sizeX * resolutionX)));

	const int lastI = std::min(
		static_cast<int>(resolutionX),
		static_cast<int>(std::floor(maxX / sizeX * resolutionX)));

	const int firstJ = std::max(0, static_cast<int>(std::ceil(minZ / sizeZ * resolutionZ)));

	const int lastJ = std::min(static_cast<int>(resolutionZ), static_cast<int>(std::floor(maxZ / sizeZ * resolutionZ)));

	for (int i = firstI; i <= lastI; ++i)
	{
		const float x = sizeX * static_cast<float>(i) / resolutionX;

		for (int j = firstJ; j <= lastJ; ++j)
		{
			const float z = sizeZ * static_cast<float>(j) / resolutionZ;

			// Vector from segment start to this grid vertex.
			const float px = x - localStart.x;
			const float pz = z - localStart.z;

			// Closest-point parameter along the segment.
			float t = (px * dx + pz * dz) / lengthSquared;
			t = std::clamp(t, 0.0f, 1.0f);

			// Closest point on the toolpath in XZ.
			const float closestX = localStart.x + t * dx;
			const float closestZ = localStart.z + t * dz;

			const float ex = x - closestX;
			const float ez = z - closestZ;

			const float distanceSquared = ex * ex + ez * ez;

			if (distanceSquared > radiusSquared)
				continue;

			// Interpolate the tool height along the segment.
			float toolHeight =
				localStart.y + t * (localEnd.y - localStart.y);

			if (isSpherical)
			{
				toolHeight += radius - std::sqrt(radiusSquared - distanceSquared);
			}

			// Texture data is stored row by row: x varies fastest.
			const size_t index =
				static_cast<size_t>(j) * width + i;

			// While reducing the height, I will also check whether I am cutting material in a prohibited fashion
			bool descending = localEnd.y < localStart.y;
			float cuttingDepth = heights[index] - toolHeight;
			if (cuttingDepth > 0.0f)
			{
				// We are cutting
				heights[index] = toolHeight;
				if (!isSpherical && descending)
				{
					CallError("Illegal descending with a flat bit!");
				}
				if (cuttingDepth > toolDiameter * 2.0f) // Cutting too deep
				{
					CallError("Cutting too deep!");
				}
			}
			else
			{
				// We are not cutting
			}
			//heights[index] = std::min(heights[index], toolHeight);
		}
	}

	// Upload the resulting height map.
	glBindTexture(GL_TEXTURE_2D, heightTexture);

	glTexSubImage2D(
		GL_TEXTURE_2D,
		0,
		0, 0,
		width,
		heightCount,
		GL_RED,
		GL_FLOAT,
		heights.data()
	);

	glBindTexture(GL_TEXTURE_2D, 0);
}

void MachinedMaterial::CallError(std::string _errorMessage)
{
	errorMessage = _errorMessage;
	errorTimestamp = std::chrono::high_resolution_clock::now();
}

std::string MachinedMaterial::getError()
{
	std::chrono::steady_clock::time_point currentTimestamp = std::chrono::high_resolution_clock::now();
	std::chrono::duration<double> elapsedTime = currentTimestamp - errorTimestamp;
	if(elapsedTime.count() < 10.0f)
	{
		return errorMessage;
	}
	return std::string();
}

std::string PathSimulator::getError()
{
	return Material.getError();
}

PathCreator::PathCreator()
{
	;
}

void PathCreator::RoughMachining(std::vector<float>& heightMap)
{
	commands.clear();
	float toolRadius = 8.0f; // 16 mm diameter
	float pathWidth = 12.0f; // 12 mm for a good roughing pass
	// Let's start by defining the bounding box for the toolpaths
	float margin = toolRadius + 1.0f; // Extra margin around the material for toolpaths
	float startX = offset.x - margin;
	float startZ = offset.z - margin;
	float endX = offset.x + sizeX + margin;
	float endZ = offset.z + sizeZ + margin;

	float safeY = 60.0f;
	float startY = 33.5f;
	float clearance = 1.0f;
	float sampleSpacing = 1.0f; // Sample every 1 mm along the path

	commands.push_back(GCommand(CommandType::G01, 0.0f, safeY, 0.0f));
	commands.push_back(GCommand(CommandType::G01, startX - 12.0f, safeY, startZ));
	commands.push_back(GCommand(CommandType::G01, startX - 12.0f, startY + 0.001f, startZ));

	// toolbit position
	aa::vec3 position(startX, startY, startZ);

	// two layers
	for (size_t i = 0; i < 2; i++)
	{
		// Line generation loop
		// zig-zag pattern
		float direction = 1.0f; // 1.0f for forward, -1.0f for backward
		while (position.z <= endZ)
		{
			// Implementation for generating toolpaths
			// Draw one line
			float targetX = (direction == 1.0f ? endX : startX);
			GenerateMachiningLine(
				position.x,
				targetX,
				position.z,
				startY,
				clearance,
				sampleSpacing,
				heightMap
			);
			position.x = targetX;
			position.z += pathWidth;
			if (position.z <= endZ)
			{
				commands.push_back(GCommand(CommandType::G01, position.x, startY, position.z)); // move to the next line
			}
			direction *= -1.0f; // Change direction for the next line
		}
		if (i == 0)
		{
			startY = 15.0f + clearance; // Lower the tool for the next layer
			commands.push_back(GCommand(CommandType::G01, position.x, safeY, position.z)); // move to safe height
			position.x = startX;
			position.y = startY;
			position.z = startZ;
			commands.push_back(GCommand(CommandType::G01, position.x, safeY,  position.z)); // move to safe height
			commands.push_back(GCommand(CommandType::G01, position.x, position.y, position.z)); // move to safe height
		}
	}
	commands.push_back(GCommand(CommandType::G01, position.x, safeY, position.z)); // move to safe height
	commands.push_back(GCommand(CommandType::G01, 0.0f, safeY, 0.0f)); // move to safe height
}

void PathCreator::GenerateMachiningLine(
	float startX,
	float endX,
	float z,
	float startY,
	float clearance,
	float sampleSpacing,
	const std::vector<float>& heightMap)
{
	float distance = std::abs(endX - startX);
	unsigned int steps = std::max(
		1u,
		static_cast<unsigned int>(std::ceil(distance / sampleSpacing))
	);
	for (unsigned int i = 0; i <= steps; i++)
	{
		float t = static_cast<float>(i) / steps;
		float x = startX + (endX - startX) * t;
		float targetY = SampleSafeHeightMap(
			heightMap,
			x,
			z,
			startY,
			clearance
		);
		GCommand& last = commands.back();
		bool canCollapse =
			commands.size() >= 2 &&
			last.command == CommandType::G01 &&
			last.y == targetY && last.z == z &&
			commands[commands.size() - 2].y == targetY &&
			commands[commands.size() - 2].z == z;
		if (last.x == x && last.y == targetY && last.z == z)
			continue;
		float dy = 0.0f;
		if (x - last.x >= 0.0001f)
			dy = (targetY - last.y) / (x - last.x);
		if (canCollapse)
		{
			last.x = x;
		}
		else if (dy<=-maxDescentRate)
		{
			targetY = last.y - maxDescentRate * (x - last.x);
			commands.push_back(GCommand(CommandType::G01, x, targetY, z));
		}
		else
		{
			commands.push_back(GCommand(CommandType::G01, x, targetY, z));
		}
	}
}

float PathCreator::SampleSafeHeightMap(
	const std::vector<float>& heightMap,
	float x,
	float z,
	float startY,
	float clearance,
	float toolRadius) const
{
	if (resolutionX == 0 || resolutionZ == 0)
		throw std::invalid_argument("Height map resolution must be positive.");
	if (sizeX <= 0.0f || sizeZ <= 0.0f)
		throw std::invalid_argument("Height map dimensions must be positive.");
	const unsigned int samplesX = resolutionX + 1;
	const unsigned int samplesZ = resolutionZ + 1;
	if (heightMap.size() != static_cast<size_t>(samplesX) * samplesZ)
		throw std::invalid_argument("Height map has an incorrect size.");
	const float pixelWidth = sizeX / static_cast<float>(resolutionX);
	const float pixelDepth = sizeZ / static_cast<float>(resolutionZ);
	const float radiusSquared = toolRadius * toolRadius;
	int minCellX = static_cast<int>(std::floor((x - toolRadius - offset.x) / pixelWidth));
	int maxCellX = static_cast<int>(std::floor((x + toolRadius - offset.x) / pixelWidth));
	int minCellZ = static_cast<int>(std::floor((z - toolRadius - offset.z) / pixelDepth));
	int maxCellZ = static_cast<int>(std::floor((z + toolRadius - offset.z) / pixelDepth));
	const int lastCellX = static_cast<int>(resolutionX) - 1;
	const int lastCellZ = static_cast<int>(resolutionZ) - 1;
	// Cutter footprint does not overlap the height map at all.
	if (maxCellX < 0 || minCellX > lastCellX || maxCellZ < 0 || minCellZ > lastCellZ)
		return startY;
	minCellX = std::clamp(minCellX, 0, lastCellX);
	maxCellX = std::clamp(maxCellX, 0, lastCellX);
	minCellZ = std::clamp(minCellZ, 0, lastCellZ);
	maxCellZ = std::clamp(maxCellZ, 0, lastCellZ);
	float requiredY = startY;
	for (int iz = minCellZ; iz <= maxCellZ; iz++)
	{
		for (int ix = minCellX; ix <= maxCellX; ix++)
		{
			float cellMinX = offset.x + ix * pixelWidth;
			float cellMaxX = cellMinX + pixelWidth;
			float cellMinZ = offset.z + iz * pixelDepth;
			float cellMaxZ = cellMinZ + pixelDepth;
			float closestX = std::clamp(x, cellMinX, cellMaxX);
			float closestZ = std::clamp(z, cellMinZ, cellMaxZ);
			float dx = x - closestX;
			float dz = z - closestZ;
			float distanceSquared = dx * dx + dz * dz;
			if (distanceSquared > radiusSquared)
				continue;
			float h00 = heightMap[static_cast<size_t>(iz) * samplesX + ix];
			float h10 = heightMap[static_cast<size_t>(iz) * samplesX + (ix + 1)];
			float h01 = heightMap[static_cast<size_t>(iz + 1) * samplesX + ix];
			float h11 = heightMap[static_cast<size_t>(iz + 1) * samplesX + (ix + 1)];
			float cellHeight = std::max({ h00, h10, h01, h11 });
			// Tip height required so the ball surface (tipY + R - sqrt(R^2 - d^2))
			// stays at or above (cellHeight + clearance).
			float verticalOffset = std::sqrt(radiusSquared - distanceSquared);
			float candidateY = cellHeight + verticalOffset - toolRadius + clearance;
			requiredY = std::max(requiredY, candidateY);
		}
	}
	return requiredY;
}

float PathCreator::SampleExactHeightMap(
	const std::vector<float>& heightMap,
	float x, float z, float startY, float toolRadius) const
{
	const unsigned int samplesX = resolutionX + 1;
	const unsigned int samplesZ = resolutionZ + 1;
	const float pixelWidth = sizeX / static_cast<float>(resolutionX);
	const float pixelDepth = sizeZ / static_cast<float>(resolutionZ);
	const float radiusSquared = toolRadius * toolRadius;

	int minI = static_cast<int>(std::ceil((x - toolRadius - offset.x) / pixelWidth));
	int maxI = static_cast<int>(std::floor((x + toolRadius - offset.x) / pixelWidth));
	int minJ = static_cast<int>(std::ceil((z - toolRadius - offset.z) / pixelDepth));
	int maxJ = static_cast<int>(std::floor((z + toolRadius - offset.z) / pixelDepth));

	if (maxI < 0 || minI > static_cast<int>(resolutionX) || maxJ < 0 || minJ > static_cast<int>(resolutionZ))
		return startY;

	minI = std::clamp(minI, 0, static_cast<int>(resolutionX));
	maxI = std::clamp(maxI, 0, static_cast<int>(resolutionX));
	minJ = std::clamp(minJ, 0, static_cast<int>(resolutionZ));
	maxJ = std::clamp(maxJ, 0, static_cast<int>(resolutionZ));

	float requiredY = startY;
	for (int j = minJ; j <= maxJ; j++)
	{
		float vz = offset.z + j * pixelDepth;
		float dz = z - vz;
		for (int i = minI; i <= maxI; i++)
		{
			float vx = offset.x + i * pixelWidth;
			float dx = x - vx;
			float dist2 = dx * dx + dz * dz;
			if (dist2 > radiusSquared)
				continue;

			float h = heightMap[static_cast<size_t>(j) * samplesX + i];
			float candidateY = h + std::sqrt(radiusSquared - dist2) - toolRadius;
			requiredY = std::max(requiredY, candidateY);
		}
	}
	return requiredY;
}

void PathCreator::FlatBitMachining(std::vector<int>& shapes, float height, float sampleSpacing, float toolDiameter)
{
	std::unordered_map<std::string, ISurface*> surfaceMap;
	for (size_t i = 0; i < shapes.size(); i++)
	{
		ISurface* surface = dynamic_cast<ISurface*>(ShapeTable::GetShapeByID(shapes[i]));
		if (surface != nullptr)
			surfaceMap[surface->getName()] = surface;
	}
	BezierSurface baseSurface = BezierSurface(aa::vec3(0.0f, height, 0.0f), 1, 1, sizeX, sizeZ, false, false);
	PerimeterSegment segments[] = {
		{ "HullSide", aa::vec3(0.0f, height, 31.0f) },
		{ "Stern", aa::vec3(59.7f, height, 7.8f) },
		{ "Deck", aa::vec3(54.7f, height, -5.0f) }, // Deck - back
		{ "BridgeBack", aa::vec3(53.1f, height, -7.0f) },
		{ "BridgeTop", aa::vec3(43.2f, height, -12.7f) },
		{ "BridgeFront", aa::vec3(29.5f, height, -4.4f) },
		{ "Deck", aa::vec3(26.4f, height, -5.0f) }, // Deck - center
		{ "Mast", aa::vec3(7.9f, height, -32.8f) },
		{ "Sail", aa::vec3(-41.1f, height, -36.8f) },
	};
	size_t numberOfSegments = sizeof(segments) / sizeof(segments[0]);
	for (size_t i = 0; i < numberOfSegments; i++)
	{
		// First lookup the surface with the correct name
		if (!surfaceMap.contains(segments[i].surfaceName))
		{
			std::cerr << "Surface not found: " << segments[i].surfaceName << std::endl;
			return;
		}
		ISurface* originalSurface = surfaceMap[segments[i].surfaceName];
		OffsetSurface offsetSurface = OffsetSurface(*originalSurface, toolDiameter * 0.5f, OffsetSurface::ToolType::FLAT);
		Intersection intersection = Intersection(&baseSurface, &offsetSurface, segments[i].intersectionPoint);
		// This is temporary, as a preview:
			std::vector<int> lineIDs = intersection.ConvertToCurve();
			int lineID = lineIDs[lineIDs.size() - 1];
			ShapeTable::GetShapeByID(lineID)->setName("Machining line " + originalSurface->getName());
			shapes.push_back(lineID);
		// Now let's save the line points
		segments[i].line = intersection.getPoints();
	}
	// Now let's orient the lines
	for (size_t i = 0; i < numberOfSegments; i++)
	{
		size_t prevIndex = (i == 0) ? numberOfSegments - 1 : i - 1;
		size_t nextIndex = (i + 1) % numberOfSegments;
		float forwardScore = aa::distance(segments[i].line.front(), segments[prevIndex].intersectionPoint);// + aa::distance(segments[i].line.back(), segments[nextIndex].intersectionPoint);
		float reverseScore = aa::distance(segments[i].line.back(), segments[prevIndex].intersectionPoint);// +aa::distance(segments[i].line.front(), segments[nextIndex].intersectionPoint);
		if (reverseScore < forwardScore)
		{
			std::reverse(segments[i].line.begin(), segments[i].line.end());
		}
	}
	// Let's look for line intersections
	for (size_t i = 0; i < numberOfSegments; i++)
	{
		size_t nextIndex = (i + 1) % numberOfSegments;
		std::vector<aa::vec3>& A = segments[i].line;
		std::vector<aa::vec3>& B = segments[nextIndex].line;
		bool found = false;
		float bestScore = std::numeric_limits<float>::max();
		size_t bestI = 0, bestJ = 0;
		aa::vec3 bestHit;
		for (size_t l = 0; l + 1 < A.size(); l++)
		{
			for (size_t j = 0; j + 1 < B.size(); j++)
			{
				aa::vec3 hit;
				if (SegmentsIntersectXZ(A[l], A[l + 1], B[j], B[j + 1], hit))
				{
					float score = aa::distance(hit, segments[i].intersectionPoint) + aa::distance(hit, segments[nextIndex].intersectionPoint);
					if (score < bestScore)
					{
						bestScore = score;
						bestI = l;
						bestJ = j;
						bestHit = hit;
						found = true;
					}
				}
			}
		}
		if (found)
		{
			// Trim the lines to the intersection point
			segments[i].line.resize(bestI + 1);
			segments[i].line.push_back(bestHit);
			segments[nextIndex].line.erase(segments[nextIndex].line.begin(), segments[nextIndex].line.begin() + bestJ + 1);
			segments[nextIndex].line.insert(segments[nextIndex].line.begin(), bestHit);

		}
		else
		{
			std::cout << "No intersection found between segments " << segments[i].surfaceName << " and " << segments[nextIndex].surfaceName << std::endl;
		}
	}
	commands.clear();
	// Preparing for the zig-zag machining pattern
	// The pattern will start at x = -75, y = height, z = -75 and continue creating lines along the X axis until x = 75, every 8 mm along the Z axis
	// How many lines do we need? (some of them will be two lines on either side)
	float lineSpacing = 0.9f * toolDiameter; // 80% of the tool diameter
	size_t numberOfZLines = sizeX / lineSpacing + 2;
	std::vector<float> topPerimeterZ(numberOfZLines, -75.0f);
	std::vector<float> bottomPerimeterZ(numberOfZLines, 75.0f);

	// Helper: records where edge (p1 -> p2) crosses each zig-zag line's X coordinate
	auto updatePerimeterBounds = [&](const aa::vec3& p1, const aa::vec3& p2)
		{
			for (size_t k = 0; k < numberOfZLines; k++)
			{
				float lineX = offset.x + k * lineSpacing; // X position of zig-zag line k
				if ((p1.x <= lineX && p2.x > lineX) || (p2.x <= lineX && p1.x > lineX))
				{
					float t = (lineX - p1.x) / (p2.x - p1.x);
					float hitZ = p1.z + t * (p2.z - p1.z);
					// topPerimeterZ starts at -1000 -> stores max Z (+Z side)
					// bottomPerimeterZ starts at +1000 -> stores min Z (-Z side)
					topPerimeterZ[k] = std::max(topPerimeterZ[k], hitZ + 1.5f);
					bottomPerimeterZ[k] = std::min(bottomPerimeterZ[k], hitZ - 1.5f);
				}
			}
		};

	// Preparing the perimeter GCODE commands
	float margin = toolDiameter / 2.0f + 1.0f; // Extra margin around the material for toolpaths
	float startX = offset.x - margin;
	float startZ = 0.0f;
	float endX = offset.x + sizeX + margin;
	float endZ = offset.z + sizeZ + margin;

	float safeY = 60.0f;
	commands.push_back(GCommand(CommandType::G01, 0.0f, safeY, 0.0f));
	commands.push_back(GCommand(CommandType::G01, startX - 12.0f, safeY, startZ));
	commands.push_back(GCommand(CommandType::G01, startX - 12.0f, height, startZ));
	aa::vec3 sailCatcher = aa::vec3(-52.3f, height, -20.4f);
	aa::vec3 previousPoint = aa::vec3(1000.0f, 1000.0f, 1000.0f);
	bool hasPreviousPoint = false;	
	for (size_t i = 0; i < numberOfSegments; i++)
	{
		auto& A = segments[i].line;
		for (size_t j = 0; j < A.size(); j++)
		{
			aa::vec3 point = A[j];
			if(aa::distance(point, previousPoint) > 0.01f)
			{
				if (hasPreviousPoint)
				{
					updatePerimeterBounds(previousPoint, point);
				}
				hasPreviousPoint = true;
				commands.push_back(GCommand(CommandType::G01, point.x, height, point.z));
				previousPoint = point;
			}
			if (distance(sailCatcher, point) < 1.0f)
			{
				A.resize(j + 1);
				break; // Stop machining when we reach the sail catcher point
			}
		}
		// If there is a gap to the next segment, bridge it by extending both end tangents
		const auto& B = segments[(i + 1) % numberOfSegments].line;
		if (A.size() >= 2 && B.size() >= 2 && aa::distance(A.back(), B.front()) > 0.5f)
		{
			aa::vec3 corner;
			if (ExtendLinesIntersectXZ(A[A.size() - 2], A.back(), B[0], B[1], corner))
			{
				if (!commands.empty())
					updatePerimeterBounds(previousPoint, corner);
				commands.push_back(GCommand(CommandType::G01, corner.x, height, corner.z));
				previousPoint = corner;
			}
		}
	}
	aa::vec3 firstPoint = segments[0].line.front(); // first (and last point of the path), closes it
	if (!commands.empty())
		updatePerimeterBounds(previousPoint, firstPoint);
	commands.push_back(GCommand(CommandType::G01, firstPoint.x, height, firstPoint.z));

	// Now flatten the base with a zig-zag pattern
	startX = offset.x;
	startZ = offset.z - toolDiameter / 2.0f - margin;
	commands.push_back(GCommand(CommandType::G01, firstPoint.x, safeY, firstPoint.z));
	commands.push_back(GCommand(CommandType::G01, startX, safeY, startZ));
	commands.push_back(GCommand(CommandType::G01, startX, height, startZ));
	for (size_t i = 0; i < numberOfZLines; i+=1)
	{
		commands.push_back(GCommand(CommandType::G01, offset.x + i * lineSpacing, height, startZ));
		// First move to the bottom perimeter line
		commands.push_back(GCommand(CommandType::G01, offset.x + i * lineSpacing, height, bottomPerimeterZ[i]));
		// Move to the next line along the bottom perimeter
		//commands.push_back(GCommand(CommandType::G01, offset.x + (i + 1) * lineSpacing, height, bottomPerimeterZ[i + 1]));
		// Now move to the bottom of the material
		commands.push_back(GCommand(CommandType::G01, offset.x + i * lineSpacing, height, startZ));
		// Move to the next line along the bottom of the material
		//commands.push_back(GCommand(CommandType::G01, offset.x + (i + 2) * lineSpacing, height, startZ));
	}
	startZ = offset.z + sizeZ + toolDiameter / 2.0f + margin;
	for (size_t i = numberOfZLines - 1; i > 0; i -= 1)
	{
		commands.push_back(GCommand(CommandType::G01, offset.x + i * lineSpacing, height, startZ));
		// First move to the top perimeter line
		commands.push_back(GCommand(CommandType::G01, offset.x + i * lineSpacing, height, topPerimeterZ[i]));
		// Move to the next line along the top perimeter
		//commands.push_back(GCommand(CommandType::G01, offset.x + (i - 1) * lineSpacing, height, topPerimeterZ[i - 1]));
		// Now move to the top of the material
		commands.push_back(GCommand(CommandType::G01, offset.x + i * lineSpacing, height, startZ));
		// Move to the next line along the top of the material
		//commands.push_back(GCommand(CommandType::G01, offset.x + (i - 2) * lineSpacing, height, startZ));
	}
}
void PathCreator::FinishMachining(std::vector<int>& shapes, const std::vector<float>& heightMap, float height, float sampleSpacing, float toolDiameter)
{
	std::unordered_map<std::string, ISurface*> surfaceMap;
	for (size_t i = 0; i < shapes.size(); i++)
	{
		ISurface* surface = dynamic_cast<ISurface*>(ShapeTable::GetShapeByID(shapes[i]));
		if (surface != nullptr)
			surfaceMap[surface->getName()] = surface;
	}
	// Creating the offset surfaces
	std::unordered_map<std::string, OffsetSurface*> offsetSurfacesMap;
	for (const auto& pair : surfaceMap) {
		std::cout << pair.first << ": " << pair.second << '\n';
		offsetSurfacesMap[pair.first] = new OffsetSurface(*pair.second, toolDiameter * 0.5f, OffsetSurface::ToolType::SPHERICAL);
	}

	float stepOver = 0.2f * toolDiameter; // Spacing between adjacent zig-zag lines
	float stepAlong = std::clamp(0.25f * toolDiameter, 0.5f, 1.5f); // Spacing along each line

	commands.clear();
	float toolRadius = toolDiameter * 0.5f;
	float safeY = 27.0f;
	float maxDirectMove = std::max(stepOver, stepAlong) * 2.5f;
	aa::vec3 lastPos(0.0f, safeY, 0.0f);
	bool inCut = false;

	commands.push_back(GCommand(CommandType::G01, 0.0f, safeY, 0.0f));

	for (const auto& pair : offsetSurfacesMap)
	{
		OffsetSurface* surf = pair.second;

		// Estimate max physical arc length along U (holding V fixed) and along V (holding U fixed)
		float maxLenU = 0.0f;
		float maxLenV = 0.0f;
		const int probeCurves = 5;
		const int probeSteps = 10;

		for (int c = 0; c < probeCurves; c++)
		{
			float fixedParam = static_cast<float>(c) / (probeCurves - 1);
			float lenU = 0.0f;
			float lenV = 0.0f;

			aa::vec3 prevU = surf->Evaluate(0.0f, fixedParam);
			aa::vec3 prevV = surf->Evaluate(fixedParam, 0.0f);
			for (int s = 1; s <= probeSteps; s++)
			{
				float t = static_cast<float>(s) / probeSteps;
				aa::vec3 curU = surf->Evaluate(t, fixedParam);
				aa::vec3 curV = surf->Evaluate(fixedParam, t);
				lenU += aa::distance(prevU, curU);
				lenV += aa::distance(prevV, curV);
				prevU = curU;
				prevV = curV;
			}
			maxLenU = std::max(maxLenU, lenU);
			maxLenV = std::max(maxLenV, lenV);
		}

		// Sweep along whichever parameter is longer (fewer turnarounds)
		bool sweepAlongU = (maxLenU >= maxLenV);
		float crossLen = sweepAlongU ? maxLenV : maxLenU;
		float sweepLen = sweepAlongU ? maxLenU : maxLenV;

		int numLines = std::max(2, static_cast<int>(std::ceil(crossLen / stepOver)));
		int pointsPerLine = std::max(4, static_cast<int>(std::ceil(sweepLen / stepAlong)));

		std::cout << pair.first << ": lenU=" << maxLenU << " lenV=" << maxLenV
			<< " -> " << numLines << " lines x " << pointsPerLine << " pts\n";
		// Always lift cleanly when switching to a new surface
		inCut = false;

		for (int line = 0; line <= numLines; line++)
		{
			float crossParam = static_cast<float>(line) / numLines;
			bool reverse = (line % 2 == 1);

			for (int p = 0; p <= pointsPerLine; p++)
			{
				float sweepParam = static_cast<float>(p) / pointsPerLine;
				if (reverse)
					sweepParam = 1.0f - sweepParam;

				float u = sweepAlongU ? sweepParam : crossParam;
				float v = sweepAlongU ? crossParam : sweepParam;

				aa::vec3 normal = surf->Normal(u, v);
				aa::vec3 center = surf->Evaluate(u, v);
				// OffsetSurface gives the ball CENTER; G-code/simulator expects the ball TIP
				aa::vec3 tip(center.x, center.y - toolRadius, center.z);

				// Keep only upward-facing points above the base plane
				// (Later in Stage 2, surface-vs-surface trimming will plug in right here)
				bool valid = (normal.y >= -0.02f) && (tip.y >= height);
				// Check against the heightmap so we don't gouge into neighboring surfaces.
				// Small tolerance absorbs discrete heightmap pixel conservatism on steep walls.
				if (valid)
				{
					float minSafeY = SampleExactHeightMap(heightMap, tip.x, tip.z, height, toolRadius);
					float gougeTolerance = 0.25f;
					if (tip.y < minSafeY - gougeTolerance)
						valid = false;
				}
				if (!valid)
				{
					inCut = false;
					continue;
				}

				float dist = aa::distance(tip, lastPos);
				if (!inCut || dist > maxDirectMove)
				{
					// Lift up from previous position, travel at safeY, then plunge
					if (lastPos.y < safeY)
						commands.push_back(GCommand(CommandType::G01, lastPos.x, safeY, lastPos.z));
					commands.push_back(GCommand(CommandType::G01, tip.x, safeY, tip.z));
					commands.push_back(GCommand(CommandType::G01, tip.x, tip.y, tip.z));
					lastPos = tip;
					inCut = true;
				}
				else if (dist > 0.01f)
				{
					commands.push_back(GCommand(CommandType::G01, tip.x, tip.y, tip.z));
					lastPos = tip;
				}
			}
		}
	}
	// Final retract back to home
	if (lastPos.y < safeY)
		commands.push_back(GCommand(CommandType::G01, lastPos.x, safeY, lastPos.z));
	commands.push_back(GCommand(CommandType::G01, 0.0f, safeY, 0.0f));

	// Free the OffsetSurface wrappers created at the start
	for (const auto& pair : offsetSurfacesMap)
		delete pair.second;

	// Now let's create the edge machining lines
	EdgeSegment segments[] = {
		{ "Mast", "Sail", aa::vec3(-2.7f, 16.3f, -20.0f) },
		{ "Mast", "Deck", aa::vec3(0.0f, 24.0f, -4.0f) },
		{ "BridgeSide", "Deck", aa::vec3(42.0f, 25.2f, -3.4f) },
		{ "FrontWindow", "HullSide", aa::vec3(-19.9f, 28.4f, 5.7f) },
		{ "MiddleWindow", "HullSide", aa::vec3(9.4f, 28.4f, 5.7f) },
		{ "BackWindow", "HullSide", aa::vec3(36.7f, 28.4f, 5.7f) },
		{ "FrontWindow", "HullSide", aa::vec3(-19.9f, 25.9f, 15.6f) }, // Inside now
		{ "MiddleWindow", "HullSide", aa::vec3(9.4f, 25.9f, 15.6f) },
		{ "BackWindow", "HullSide", aa::vec3(36.7f, 25.9f, 15.6f) },
		{ "Deck", "BridgeFront", aa::vec3(31.3f, 20.4f, -2.9f) },
		{ "Deck", "BridgeBack", aa::vec3(53.3f, 20.4f, -2.9f) },
		{ "Deck", "FrontFloor", aa::vec3(-27.7f, 19.0f, -2.4f) },
	};
	size_t numberOfSegments = sizeof(segments) / sizeof(segments[0]);

	for (size_t i = 0; i < numberOfSegments; i++)
	{
		// First lookup the surface with the correct name
		if (!surfaceMap.contains(segments[i].surface1))
		{
			std::cerr << "Surface not found: " << segments[i].surface1 << std::endl;
			return;
		}
		if (!surfaceMap.contains(segments[i].surface2))
		{
			std::cerr << "Surface not found: " << segments[i].surface2 << std::endl;
			return;
		}
		ISurface* originalSurface1 = surfaceMap[segments[i].surface1];
		ISurface* originalSurface2 = surfaceMap[segments[i].surface2];
		OffsetSurface offsetSurface1 = OffsetSurface(*originalSurface1, toolDiameter * 0.5f, OffsetSurface::ToolType::SPHERICAL);
		OffsetSurface offsetSurface2 = OffsetSurface(*originalSurface2, toolDiameter * 0.5f, OffsetSurface::ToolType::SPHERICAL);
		Intersection intersection = Intersection(&offsetSurface1, &offsetSurface2, segments[i].intersectionPoint);
		// This is temporary, as a preview:
		std::vector<int> lineIDs = intersection.ConvertToCurve();
		int lineID = lineIDs[lineIDs.size() - 1];
		ShapeTable::GetShapeByID(lineID)->setName("Machining line between " + segments[i].surface1 + " and " + segments[i].surface2);
		shapes.push_back(lineID);
		// Now let's save the line points
		segments[i].line = intersection.getPoints();

		// Now let's save the G-code commands for this edge segment
		GCommand& last = commands.back();
		commands.push_back(GCommand(CommandType::G01, last.x, safeY, last.z)); // Safe travel
		commands.push_back(GCommand(CommandType::G01, segments[i].line.front().x, safeY, segments[i].line.front().z)); // Move to start of edge
		for (const aa::vec3& point : segments[i].line)
		{
			float ycoord = point.y - toolDiameter * 0.5f; // Adjust for tool radius
			if(ycoord > height)
				commands.push_back(GCommand(CommandType::G01, point.x, ycoord, point.z));
		}
	}
}
// 2D cross product in XZ
float PathCreator::crossXZ(const aa::vec3& a, const aa::vec3& b)
{
	return a.x * b.z - a.z * b.x;
}
// Returns true if segment (p1->p2) intersects (q1->q2) in XZ, writing the intersection to outHit
bool PathCreator::SegmentsIntersectXZ(
	const aa::vec3& p1, const aa::vec3& p2,
	const aa::vec3& q1, const aa::vec3& q2,
	aa::vec3& outHit)
{
	// Fast AABB reject (skips ~99% of pairs in 4 comparisons)
	if (std::max(p1.x, p2.x) < std::min(q1.x, q2.x) ||
		std::max(q1.x, q2.x) < std::min(p1.x, p2.x) ||
		std::max(p1.z, p2.z) < std::min(q1.z, q2.z) ||
		std::max(q1.z, q2.z) < std::min(p1.z, p2.z))
		return false;
	aa::vec3 r = p2 - p1;
	aa::vec3 s = q2 - q1;
	float denom = crossXZ(r, s);
	if (std::fabs(denom) < 1e-8f)
		return false; // parallel / collinear
	aa::vec3 qp = q1 - p1;
	float t = crossXZ(qp, s) / denom;
	float u = crossXZ(qp, r) / denom;
	if (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f)
	{
		outHit = p1 + r * t;
		return true;
	}
	return false;
}

// Extends ray A forward (aPrev -> aEnd) and ray B backward (bNext -> bStart) in XZ.
// Returns true if they meet forward within maxExtension mm.
bool PathCreator::ExtendLinesIntersectXZ(
	const aa::vec3& aPrev, const aa::vec3& aEnd,
	const aa::vec3& bStart, const aa::vec3& bNext,
	aa::vec3& outHit, float maxExtension)
{
	aa::vec3 dA = aEnd - aPrev;
	dA.y = 0.0f;
	float lenA = aa::length(dA);

	aa::vec3 dB = bStart - bNext; // pointing backward out of B's start
	dB.y = 0.0f;
	float lenB = aa::length(dB);

	if (lenA < 1e-6f || lenB < 1e-6f)
		return false;

	dA /= lenA; // unit vectors so t and u are directly in mm
	dB /= lenB;

	float denom = crossXZ(dA, dB);
	if (std::fabs(denom) < 1e-4f)
		return false; // nearly parallel

	aa::vec3 diff = bStart - aEnd;
	float t = crossXZ(diff, dB) / denom;
	float u = crossXZ(diff, dA) / denom;

	if (t > 0.0f && u > 0.0f && t <= maxExtension && u <= maxExtension)
	{
		outHit = aEnd + dA * t;
		outHit.y = aEnd.y;
		return true;
	}
	return false;
}

void PathCreator::NewMaterial(float _x, float _z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset)
{
	sizeX = _x;
	sizeZ = _z;
	resolutionX = _resolutionX;
	resolutionZ = _resolutionZ;
	offset = _offset;
}

void PathCreator::SaveGCode(const char* filename)
{
	std::ofstream file(filename);
	if (!file.is_open())
		return; // Failed to open file
	file << std::fixed << std::setprecision(3);
	size_t i = 3;
	for (const GCommand& cmd : commands)
	{
		std::string commandStr;
		switch (cmd.command)
		{
		case CommandType::G00:
			commandStr = "G00";
			break;
		case CommandType::G01:
			commandStr = "G01";
			break;
		default:
			continue; // Skip undefined commands
		}
		file << "N" << i
			<< commandStr
			<< "X" << -cmd.x // Negate X for G-code
			<< "Y" << cmd.z  // Swap Y and Z for G-code
			<< "Z" << cmd.y  // Swap Y and Z for G-code
			<< "\n";
		i++;
	}
	file.close();
}

void PathCreator::K01Machining()
{
	struct NSVGimage* image;
	std::string svgFilePath[] = { "LogoMINI.svg","text.svg","cadcam.svg"};

	float scale[] = { 0.1f, 0.2f, 0.3f };
	float offsetX[] = { -88.93f, -180.98f, -100.0f };
	float offsetY[] = { -86.25f, -27.33f, -25.0f};
	float offset2X[] = { -50.0f, 15.0f, 40.0f };
	float offset2Y[] = { 50.0f, 50.0f, -50.0f };

	for (size_t f = 0; f < 3; f++)
	{
		image = nsvgParseFromFile(svgFilePath[f].c_str(), "px", 96);
		bool first = true;
		printf("size: %f x %f\n", image->width, image->height);
		for (NSVGshape* shape = image->shapes; shape != NULL; shape = shape->next) {
			for (NSVGpath* path = shape->paths; path != NULL; path = path->next) {
				for (int i = 0; i < path->npts; i++) {
					path->pts[i * 2] = (path->pts[i * 2] + offsetX[f]) * scale[f] + offset2X[f];
					path->pts[i * 2 + 1] = (path->pts[i * 2 + 1] + offsetY[f]) * scale[f] + offset2Y[f];
				}
				for (int i = 0; i < path->npts - 1; i += 3) {
					float* p = &path->pts[i * 2];
					if (first)
					{
						commands.push_back(GCommand(CommandType::G01, p[0], 27.0f, p[1]));
						first = false;
					}
					commands.push_back(GCommand(CommandType::G01, p[0], 15.5f, p[1])); // Move above the start point
					DrawBezier(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
					commands.push_back(GCommand(CommandType::G01, p[6], 15.5f, p[7])); // Move up
				}
			}
		}
		GCommand& last = commands.back();
		commands.push_back(GCommand(CommandType::G01, last.x, 27.0f, last.z));
		
	}
	
}

void PathCreator::DrawBezier(float p1x, float p1y, float p2x, float p2y, float p3x, float p3y, float p4x, float p4y)
{
	// first let's calculate the polyline length
	float l1 = std::sqrt((p2x - p1x) * (p2x - p1x) + (p2y - p1y) * (p2y - p1y));
	float l2 = std::sqrt((p3x - p2x) * (p3x - p2x) + (p3y - p2y) * (p3y - p2y));
	float l3 = std::sqrt((p4x - p3x) * (p4x - p3x) + (p4y - p3y) * (p4y - p3y));
	float totalLength = l1 + l2 + l3;
	float step = 1.0f / (totalLength / 0.5f); // 0.2 mm steps
	float t = 0.0f;
	while (t <= 1.0f)
	{
		// Layer 1: Interpolate between the 4 original control points
		float ax = p1x + t * (p2x - p1x);
		float ay = p1y + t * (p2y - p1y);

		float bx = p2x + t * (p3x - p2x);
		float by = p2y + t * (p3y - p2y);

		float cx = p3x + t * (p4x - p3x);
		float cy = p3y + t * (p4y - p3y);

		// Layer 2: Interpolate between the 3 resulting points
		float dx = ax + t * (bx - ax);
		float dy = ay + t * (by - ay);

		float ex = bx + t * (cx - bx);
		float ey = by + t * (cy - by);

		// Layer 3: Final point on the curve at parameter t
		float x = dx + t * (ex - dx);
		float y = dy + t * (ey - dy);
		commands.push_back(GCommand(CommandType::G01, x, 14.5, y));
		t += step;
	}
}
