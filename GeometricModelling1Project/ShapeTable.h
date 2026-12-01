#ifndef SHAPETABLE_H
#define SHAPETABLE_H

#include <vector>

class Shape;
class Point; // defined in Shapes.h
class Line;
class IDependentOnOtherShapes;

class ShapeTable
{
public:
	ShapeTable(const ShapeTable&) = delete;
	static int AddShape(Shape* shape);
	static int GetShapeID(Shape* shape);
	static int GetShapeID(int someId); // This function gets the first stored ID, in case the shape has multiple IDs
	static Shape* GetShapeByID(int id);
	static Point* GetPointByID(int id);
	static Line* GetLineByID(int id);
	static IDependentOnOtherShapes* GetShapeWithVirtualPointsByID(int id);
	static void RemoveShape(int id);
	static void MergeShapes(std::vector<int> _shapes); // All of the shapes will be merged to the first one
	// any attribute edition or object transformations should be done beforehand
	Shape* operator[](int id) { return GetShapeByID(id); };
private:
	ShapeTable();
	static std::vector<Shape*> shapePointers;
};

#endif
