#pragma once
#include <vector>
#include "Shader.h"
#include <fstream>
#include <iostream>
#include <chrono>
#include <algorithm>
#include <filesystem>
#include "Shapes.h"
#include <iomanip>
#include <string.h>
#include <stdio.h>
#include <math.h>

enum CommandType
{
	UNDEF,
	G00,
	G01,
};

struct GCommand
{
public:
	GCommand(CommandType _command, float _x = 0.0f, float _y = 0.0f, float _z = 0.0f);
	GCommand(std::string line);
	CommandType command;
	float x, y, z;
	aa::vec3 xyz();
};

class MachinedMaterial
{
public:
	MachinedMaterial(float x, float z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset);
	void Draw(Shader& shader);
	void ResetHeight(float height);
	void SetHeightMap(const std::vector<float>& newHeights);
	void ApplyToolpathSegment(const aa::vec3& start, const aa::vec3& end, float toolDiameter, bool isSpherical);
	void CallError(std::string _errorMessage);
	std::string getError();
	unsigned int resolutionX, resolutionZ;
	float sizeX, sizeZ;
	aa::vec3 offset;
private:
	unsigned int VAO, VBO, EBO;
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int heightTexture;
	std::vector<float> heights;
	std::string errorMessage = "";
	std::chrono::steady_clock::time_point errorTimestamp;
};

class PathSimulator
{
public:
	PathSimulator();
	void LoadGCode(const char* filename);
	void StartSimulation();
	void FinishSimulation();
	void Draw(Shader& shader);
	void NewMaterial(float _x, float _z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset);
	std::string getError();
	MachinedMaterial Material = MachinedMaterial(150.0f, 150.0f, 1000, 1000, aa::vec3(-75.0f, 0.0f, -75.0f));
	bool displayMaterial = false;
	float materialHeight = 50.0f;
	float toolDiameter = 16.0f;
	bool isToolSpherical = false;
	float stepsPerSecond = 1.0f;
private:
	std::vector<GCommand> commands;
	unsigned int VAO, VBO;
	bool simulationInProgress = false;
	unsigned int finishedSteps = 0;
	std::chrono::steady_clock::time_point lastTimestamp;
	double currentStep = 0.0;
	bool finishNow = false;
	size_t uploadedSteps = 0;
};

struct PerimeterSegment
{
	std::string surfaceName;
	aa::vec3 intersectionPoint;
	std::vector<aa::vec3> line;
};

struct EdgeSegment
{
	std::string surface1;
	std::string surface2;
	aa::vec3 intersectionPoint;
	std::vector<aa::vec3> line;
};

class PathCreator
{
public:
	PathCreator();
	void RoughMachining(std::vector<float>& heightMap);
	void GenerateMachiningLine(
		float startX, float endX, float z, float startY,
		float clearance, float sampleSpacing, const std::vector<float>& heightMap);
	float SampleSafeHeightMap(
		const std::vector<float>& heightMap, float x, float z, float startY, float clearance, float toolRadius = 8.0f) const;
	float SampleExactHeightMap(
		const std::vector<float>& heightMap, float x, float z, float startY, float toolRadius) const;
	void FlatBitMachining(std::vector<int>& shapes, float height, float sampleSpacing = 0.1f, float toolDiameter = 10.0f);
	void FinishMachining(std::vector<int>& shapes, const std::vector<float>& heightMap, float height, float sampleSpacing = 0.1f, float toolDiameter = 10.0f);
	void NewMaterial(float _x, float _z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset);
	void SaveGCode(const char* filename);
	void K01Machining();
	void DrawBezier(float p1x, float p1y, float p2x, float p2y, float p3x, float p3y, float p4x, float p4y);
private:
	std::vector<GCommand> commands;
	unsigned int resolutionX = 1000, resolutionZ = 1000;
	// Match the default material geometry used by PathSimulator.
	float sizeX = 150.0f, sizeZ = 150.0f;
	aa::vec3 offset = aa::vec3(-75.0f, 0.0f, -75.0f);
	float maxDescentRate = 3.0f; // Maximum descent rate in mm per mm of horizontal travel.
	float crossXZ(const aa::vec3& a, const aa::vec3& b);
	bool SegmentsIntersectXZ(const aa::vec3& p1, const aa::vec3& p2, const aa::vec3& q1, const aa::vec3& q2, aa::vec3& outHit);
	bool ExtendLinesIntersectXZ(const aa::vec3& aPrev, const aa::vec3& aEnd,
		const aa::vec3& bStart, const aa::vec3& bNext, aa::vec3& outHit, float maxExtension = 30.0f);
};

class Machining
{
public:
	PathSimulator Simulator;
	PathCreator Creator;
};