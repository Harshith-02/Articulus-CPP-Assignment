#pragma once
#include <bitset>
#include <vector>

namespace geo {
const int side = 20, count = side * side;
typedef std::bitset<count> Grid;
struct Point { double x, y; };
struct Curve { Point center; double a, b, angle; };
struct Bounds { Grid grid; double inner, outer; };
struct Map {
    double step;
    Point origin;
    Map(double width, double height);
    Point screen(Point p) const;
    Point logical(Point p) const;
    int hit(Point pixel) const;
};
Point node(int i);
double distance(Point p, Point q);
Bounds raster(Point center, double radius);
bool ellipse(const std::vector<Point>& points, Curve& result);
bool circle(const std::vector<Point>& points, Curve& result);
}
