#ifndef SHAPES_H
#define SHAPES_H

#include <vector>
#include "ShaderTable.h"
#include "Camera.h"
#include "ShapeTable.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iostream>
#include <json.hpp>
#include <queue>

#define CONTROL_LINE_COLOR aa::vec3(0.6f, 0.6f, 0.9f)

// system constants
#define NONE_SELECTED 0
#define SHAPE_SELECTED 10
#define VIRTUAL_POINT_SELECTED 11

enum LockAxis {
	NONE, X, Y, Z, notX, notY, notZ
};

class Shape
{
public:
	virtual ~Shape();
	virtual void Draw() = 0;
	virtual void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f));
	virtual void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f));
	virtual void Translate(aa::vec3 t);
	virtual void TranslateAndConfirm(aa::vec3 t);
	void setModel(aa::mat4 m);
	void resetModel();
	virtual void ConfirmTransformations();
	virtual void CancelTransformations();
	virtual void PrintImGuiOptions() = 0;
	void PrintImGuiTransformOptions();
	std::string Name() { return shapeName; }
	void setName(std::string _name) { shapeName = _name; }
	bool Select(bool deselect = false);
	virtual aa::vec3 getPosition();
	aa::vec2 getScreenSpacePosition(Camera& camera);
	bool isSelected();
	void MarkForDeletion();
	bool isMarkedForDeletion();
	void setShader(Shader& _shader);
	bool dirty = true;
	virtual void Serialize(nlohmann::json& j) = 0;
protected:
	ShaderTable& shaderTable = ShaderTable::getInstance();
	unsigned int VAO = 0, VBO = 0;
	aa::mat4 model = aa::mat4(1.0f);
	aa::mat4 modelBackup = aa::mat4(1.0f);
	bool selected = false;
	std::string shapeName;
	bool markedForDeletion = false;
	Shader shader;
};

class Meshable : public Shape
{
public:
	~Meshable() override;
	void Draw() override;
	virtual void Mesh() = 0;
protected:
	unsigned int EBO = 0;
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
};

class Point : public Shape
{
public:
	Point(aa::vec3 coords);
	void Draw() override;
	void PrintImGuiOptions() override;
	void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Translate(aa::vec3 t) override;
	void TranslateAndConfirm(aa::vec3 t) override;
	void CancelTransformations() override;
	std::vector<int> dependentShapes;
	void Serialize(nlohmann::json& j) override;
private:
	void InvalidateDependentShapes();
};

class ISurface
{
public:
	virtual aa::vec3 Evaluate(float u, float v) = 0;

	virtual aa::vec3 Du(float u, float v) = 0;
	virtual aa::vec3 Dv(float u, float v) = 0;

	virtual void setClippingTexture(unsigned int textureID) = 0;
	unsigned int clippingTextureID = 0;
	bool usingClipping = false;

	bool reverseClip = false;

	bool WrapU = false;
	bool WrapV = false;

	bool offsetDirectionFlipped = false;

	virtual std::string getName() = 0;
};

class OffsetSurface : public ISurface
{
public:
	enum class ToolType
	{
		SPHERICAL,
		FLAT
	};

	OffsetSurface(
		ISurface& _baseSurface,
		float _offsetDistance,
		ToolType _toolType = ToolType::SPHERICAL,
		float _derivativeStep = 1e-4f);
	virtual ~OffsetSurface() = default;

	// ISurface interface
	aa::vec3 Evaluate(float u, float v) override;
	aa::vec3 Du(float u, float v) override;
	aa::vec3 Dv(float u, float v) override;
	void setClippingTexture(unsigned int textureID) override;

	// Offset controls
	void setOffsetDistance(float _offsetDistance);
	float getOffsetDistance() const;
	void setToolType(ToolType _toolType);
	ToolType getToolType() const;
	aa::vec3 Normal(float u, float v);
	aa::vec3 OffsetDirection(float u, float v);

	std::string getName() override { return "Offset Surface"; }

private:
	ISurface& baseSurface;
	float offsetDistance; // Signed: negate to flip offset direction if cross(Du, Dv) points inward
	ToolType toolType;
	float derivativeStep; // Step h for finite-difference Du / Dv

	float adjustParam(float t, bool wrap) const;
};

class Torus : public Meshable, public ISurface
{
public:
	Torus(float R, float r, unsigned int s1, unsigned int s2);
	~Torus() override;
	void Mesh() override;
	// torus specific functions
	void setSubdivision(unsigned int _s1, unsigned int _s2, bool force = false);
	void setR(float _R);
	void setr(float _r);
	void PrintImGuiOptions() override;
	void Serialize(nlohmann::json& j) override;
	// ISurface interface
	aa::vec3 Evaluate(float u, float v) override;
	aa::vec3 Du(float u, float v) override;
	aa::vec3 Dv(float u, float v) override;
	void setClippingTexture(unsigned int textureID) override;
	void Draw() override;
	std::string getName() override { return shapeName; }
private:
	float R, r;
	int s1, s2;
	unsigned int triangleEBO = 0;
	std::vector<unsigned int> triangleIndices;
};

class Ellipsoid : public Meshable
{
public:
	Ellipsoid(float _a, float _b, float _c, unsigned int _s);
	void Mesh() override;
	// elipsoid specific functions
	void PrintImGuiOptions() override;
	void Serialize(nlohmann::json& j) override;
private:
	float a, b, c;
	unsigned int s;
};

class IDependentOnOtherShapes
{
public:
	virtual void RemoveDeletedPoints() = 0;
};

class Line : public Meshable, public IDependentOnOtherShapes
{
public:
	Line(std::vector<int> _points);
	~Line() override;
	virtual void Mesh();
	void PrintImGuiOptions() override;
	void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Translate(aa::vec3 t) override;
	void ConfirmTransformations() override;
	void CancelTransformations() override;
	void AddPoint(int point);
	aa::vec3 getPosition() override;
	void RemoveDeletedPoints() override; // removes all the points marked for deletion from the points vector
	void Serialize(nlohmann::json& j) override;
protected:
	std::vector<int> points;
};

class BezierCurveC0 : public Line
{
public:
	BezierCurveC0(std::vector<int> _controlPoints) : Line(_controlPoints) { shapeName = "Bezier Curve C0"; Mesh(); };
	void Mesh() override;
	void PrintImGuiOptions() override;
	bool displayControlPolyline = false;
	void setTessellationShader(Shader& _shader);
	Shader tessellationShader;
	void Serialize(nlohmann::json& j) override;
};

class BezierCurveC1 : public BezierCurveC0
{
public:
	BezierCurveC1(std::vector<int> _controlPoints) : BezierCurveC0(_controlPoints) { shapeName = "Bezier Curve C1"; Mesh(); };
	void Mesh() override;
	void Serialize(nlohmann::json& j) override;
};

class IContainsVirtualPoints
{
public:
	virtual float LeftClick(Camera& camera, aa::vec2 clickPos) = 0; // returns the distance to the closest point, stashes it for selection
	virtual void ConfirmSelection(bool shiftPressed, bool justDeselectEverything = false) = 0; // Used, if no closer point was found
	int containsSelectedVirtualPoints = 0;
	virtual void VirtualPointsTranslate(aa::vec3 t) = 0;
	virtual void VirtualPointsConfirmTransformations() = 0;
	virtual void VirtualPointsCancelTransformations() = 0;
	virtual aa::vec3 GetVirtualPointsPosition() = 0;
protected:
	int preparedVirtualPoint = -1; // Used to store the index of the virtual point that is currently prepared for selection, -1 if no virtual point is prepared
};

class BezierCurveC2 : public BezierCurveC0, public IContainsVirtualPoints
{
public:
	BezierCurveC2(std::vector<int> _controlPoints) : BezierCurveC0(_controlPoints) { shapeName = "Bezier Curve C2"; Mesh(); };
	void Mesh() override;
	std::vector<aa::vec3> bernsteinPoints;
	int selectedVirtualPoint = -1;
	void PrintImGuiOptions() override;
	bool displayBernsteinPoints = false;
	// IContainsVirtualPoints interface functions
	float LeftClick(Camera& camera, aa::vec2 clickPos) override;
	void ConfirmSelection(bool shiftPressed, bool justDeselectEverything) override;
	void VirtualPointsTranslate(aa::vec3 t) override;
	void VirtualPointsConfirmTransformations() override;
	void VirtualPointsCancelTransformations() override;
	aa::vec3 GetVirtualPointsPosition() override;
	bool currentlyTranslatingVirtualPoints = false;
	aa::vec3 virtualPointPositionBackup = NULL;
	void Serialize(nlohmann::json& j) override;
};

class InterpolatingCurve : public BezierCurveC2
{
	public:
	InterpolatingCurve(std::vector<int> _points) : BezierCurveC2(_points) { shapeName = "Interpolating Curve"; Mesh(); };
	~InterpolatingCurve();
	void Mesh() override;
	void Serialize(nlohmann::json& j) override;
};

//Surfaces

struct SurfaceEdge;

class BezierSurface : public Meshable, public IDependentOnOtherShapes, public ISurface
{
public:
	BezierSurface(aa::vec3 position, int a, int b, float dimensionX, float dimensionZ, bool _isC2, bool _isCylinder);
	BezierSurface(std::vector<std::vector<int>> _controlPoints, bool _isC2, bool _isCylinder, int _subdivisionsU, int _subdivisionsV);
	~BezierSurface() override;
	void Mesh() override;
	std::vector<std::vector<int>> controlPoints;
	void PrintImGuiOptions() override;
	void RemoveDeletedPoints() override;
	void setTessellationShader(Shader& _shader);
	Shader tessellationShader;
	int subdivisionsU = 4;
	int subdivisionsV = 4;
	bool displayControlNet = false;
	void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Translate(aa::vec3 t) override;
	void ConfirmTransformations() override;
	void CancelTransformations() override;
	std::vector<unsigned int> netIndices;
	unsigned int netVAO, netEBO;
	bool isC2, isCylinder;
	void Serialize(nlohmann::json& j) override;
	std::vector<SurfaceEdge> GetBoundaryEdges();
	aa::vec3 getPosition() override;
	aa::vec3 Evaluate(float u, float v) override;
	aa::vec3 Du(float u, float v) override;
	aa::vec3 Dv(float u, float v) override;
	void setClippingTexture(unsigned int textureID) override;
	int uCount();
	int vCount();
	std::string getName() override { return shapeName; }
private:
	void MeshC0();
	void MeshC2();
};

struct SurfaceEdge // A helper struct for the GregoryPatch
{
	BezierSurface* surface;

	Point* boundary[4];
	Point* interior[4];

	Point* start() const { return boundary[0]; }
	Point* end() const { return boundary[3]; }
};
struct EdgeKey
{
	Point* firstPoint;
	Point* lastPoint;
	EdgeKey(Point* a, Point* b)
	{
		if (a < b)
		{
			firstPoint = a;
			lastPoint = b;
		}
		else
		{
			firstPoint = b;
			lastPoint = a;
		}
	}
	bool operator==(const EdgeKey& other) const
	{
		return firstPoint == other.firstPoint && lastPoint == other.lastPoint;
	}
};
struct EdgeKeyHash
{
	std::size_t operator()(const EdgeKey& k) const
	{
		auto h1 = std::hash<Point*>{}(k.firstPoint);
		auto h2 = std::hash<Point*>{}(k.lastPoint);

		return h1 ^ (h2 << 1);
	}
};

class GregoryPatch : public Meshable, public IDependentOnOtherShapes
{
public:
	GregoryPatch(std::vector<int> edge, std::vector<int> secondRow);
	~GregoryPatch() override;
	void Mesh() override;
	void PrintImGuiOptions() override;
	void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Translate(aa::vec3 t) override;
	void ConfirmTransformations() override;
	void CancelTransformations() override;
	void RemoveDeletedPoints() override;
	void Serialize(nlohmann::json& j) override;
	void Draw() override;
	std::vector<int> edgePoints;
	std::vector<int> secondRowPoints;
	Shader GregoryShader;
	void setGregoryShader(Shader& _shader);
	int tessLevel = 10;
	bool dispVectors = false;
	aa::vec3 getPosition() override;
};

// Intersection

struct TwoSurfacesState
{
	ISurface* first;
	ISurface* second;
	float u1;
	float v1;
	float u2;
	float v2;
};
struct ParamDirection
{
	float du1;
	float dv1;
	float du2;
	float dv2;
};
struct ParamDirection2D
{
	float du;
	float dv;
};
struct IntersectionPoint
{
	aa::vec3 point;
	float u1;
	float v1;
	float u2;
	float v2;
};

class Intersection : public Meshable
{
public:
	Intersection(ISurface* first, ISurface* second, Camera* _camera = nullptr, aa::vec2 _cursorPos = aa::vec2(0.0f, 0.0f));
	Intersection(ISurface* first, ISurface* second, aa::vec3 _initialPoint);
	~Intersection();
	void Mesh() override;
	void PrintImGuiOptions() override;
	void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f)) override;
	void Translate(aa::vec3 t) override;
	void ConfirmTransformations() override;
	void CancelTransformations() override;
	void Serialize(nlohmann::json& j) override;
	void Draw() override;
	void setTessellationShader(Shader& _shader);
	std::vector<int> ConvertToCurve();
	std::vector<aa::vec3> getPoints();
	bool displayPoints = true;
private:
	ISurface* firstSurface;
	ISurface* secondSurface;
	float MeasureDistance2(TwoSurfacesState state);
	aa::vec2 FindClosestUV(ISurface* surface, const aa::vec3& target);
	TwoSurfacesState RunMonteCarlo(TwoSurfacesState state, float width);
	ParamDirection ComputeTangent(const TwoSurfacesState& state, bool reverse);
	ParamDirection2D SolveSurfaceTangent(const aa::vec3& Su, const aa::vec3& Sv, const aa::vec3& curveTangent);
	aa::vec3 previousCurveTangent = aa::vec3(0.0f, 0.0f, 0.0f);
	TwoSurfacesState NewtonCorrect(TwoSurfacesState state, const ParamDirection& dir);
	bool SolveGaussNewtonStep(
		const aa::vec3& Su,
		const aa::vec3& Sv,
		const aa::vec3& Tu,
		const aa::vec3& Tv,
		const aa::vec3& F,
		float G,
		const ParamDirection& dir,
		float& du1,
		float& dv1,
		float& du2,
		float& dv2);
	std::vector<IntersectionPoint> GetThePointsInOneDirection(TwoSurfacesState bestGuess, aa::vec3 previousPoint, bool reverse);
	float distance_uv(float u1, float v1, float u2, float v2);
	Line* curve = nullptr;
	std::vector<aa::vec3> linePoints;
	Shader tessellationShader;
	unsigned int texture1ID, texture2ID;
	const int SIZE = 1024;
	void DrawLine(std::vector<uint8_t>& mask, float x0f, float y0f, float x1f, float y1f);
	bool isIntersectionLooped = false;
	bool trackCursor = false;
	Camera* camera = nullptr;
	aa::vec2 cursorPos;
	bool initial3DPointSelected = false;
	aa::vec3 initial3DPoint;
};

class DerivativePreview : public Meshable // For debug purposes only
{
public:
	DerivativePreview(ISurface* _surface);
	void Mesh() override;
	void PrintImGuiOptions() override {};
	void Scale(aa::vec3 s, aa::vec3 origin = aa::vec3(0.0f, 0.0f, 0.0f)) override {};
	void Rotate(float angle, aa::Axis axis, aa::vec3 pivot = aa::vec3(0.0f, 0.0f, 0.0f)) override {};
	void Translate(aa::vec3 t) override {};
	void ConfirmTransformations() override {};
	void CancelTransformations() override {};
	void Serialize(nlohmann::json& j) override { j = NULL; };
	void Draw() override;
private:
	float u = 0.0f, v = 0.0f;
	ISurface* surface;
};

// Auxiliary shapes

class Grid
{
public:
	void Draw(Camera &camera, char eye = 0);
	static Grid& getInstance();
private:
	Grid();
	unsigned int VAO, VBO, EBO;
	Shader gridShader = Shader("Shaders/GridVertexShader.glsl", "Shaders/GridFragmentShader.glsl");
};

class Cursor : public Shape
{
public:
	static Cursor& getInstance();
	static Cursor& centerOfGravityIndicator();
	void Draw() override;
	void Draw(aa::vec3 position);
	void UpdatePosition(Camera& camera, double xpos, double ypos, LockAxis lockedAxis);
	void PrintImGuiOptions();
	void Translate(aa::vec3 t) override;
	void ConfirmTransformations() override;
	void CancelTransformations() override;
	aa::vec3 getPosition();
	void Serialize(nlohmann::json& j) override;
private:
	Cursor(bool _isCenterOfGravity = false);
	aa::vec3 location = aa::vec3(0.0f,0.0f,0.0f);
	aa::vec3 locationBackup = aa::vec3(0.0f, 0.0f, 0.0f);
	unsigned int VAO, VBO, EBO;
	bool isCenterOfGravity = false;
};

class Axis
{
public:
	Axis();
	Axis(LockAxis _axis);
	void SetAxis(LockAxis _axis);
	void Draw(Shader& shader, aa::vec3 translationOrigin, char eye = 0);
private:
	LockAxis lockedAxis = NONE;
	unsigned int VAO = 0, VBO = 0;
	aa::mat4 modelX = aa::scale(aa::vec3(100.0f, 100.0f, 100.0f));
	aa::mat4 modelY = aa::scale(aa::rotate(aa::Axis::Z, aa::radians(90.0f)), aa::vec3(100.0f, 100.0f, 100.0f));
	aa::mat4 modelZ = aa::scale(aa::rotate(aa::Axis::Y, aa::radians(90.0f)), aa::vec3(100.0f, 100.0f, 100.0f));
	aa::vec3 colorX = aa::vec3(0.8f, 0.1f, 0.1f);
	aa::vec3 colorY = aa::vec3(0.1f, 0.8f, 0.1f);
	aa::vec3 colorZ = aa::vec3(0.1f, 0.1f, 0.8f);
};

class BoxSelect
{
public:
	static BoxSelect& getInstance();
	void Draw(aa::vec2 tl, aa::vec2 br);
private:
	BoxSelect();
	unsigned int VAO, VBO, EBO;
	Shader boxSelectShader = Shader("Shaders/BoxSelectVertexShader.glsl", "Shaders/BoxSelectFragmentShader.glsl");
};
#endif