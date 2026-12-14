#include "Geometry.h"
#include <cmath>
#include <iostream>
#include <limits>
using namespace geo;
static int failures=0;
static void check(bool ok, const char* name) {
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
    if (!ok) ++failures;
}
static bool near(double a,double b) { return std::abs(a-b)<1e-8; }
int main() {
    Map map(800,420);
    bool valid=count==400 && near(map.step,20) && near(map.origin.x,210);
    for (int i=0;i<count;++i) {
        Point p=map.screen(node(i));
        valid=valid && map.hit(p)==i && near(distance(map.logical(p),node(i)),0);
    }
    check(valid,"400 mapped points and inverse");
    check(map.hit({220,20})<0 && map.hit({0,0})<0,"reject misses");
    check(near(distance({1,2},{4,6}),5),"distance");
    Bounds b=raster({10,10},1);
    check(b.grid.count()==8 && !b.grid[210] && near(b.inner,1) && near(b.outer,std::sqrt(2.0)),"unit ring");
    check(raster({0,0},1).grid.count()==3,"clipping");
    check(raster({1.5,1.5},0.1).grid.count()==4,"off-grid center");
    check(raster({0,0},0).grid.none() && raster({0,0},100).grid.none(),"empty rings");
    Curve c;
    std::vector<Point> p={{4,4},{2,6},{0,4},{2,2}};
    check(circle(p,c) && near(c.a,2) && near(distance(c.center,{2,4}),0),"exact circle");
    p[0].x+=0.1;
    check(circle(p,c) && std::abs(c.a-2)<0.05 && distance(c.center,{2,4})<0.08,"noisy circle");
    check(!circle({{0,0},{1,1},{2,2}},c) && !circle({{0,0},{1,1}},c),"degenerate circles");
    check(!circle({{0,0},{1,1},{2,std::numeric_limits<double>::infinity()}},c),"nonfinite input");
    auto exactEllipse = [&](double a, double b, double t) {
        std::vector<Point> sample;
        for (int i=0; i<12; ++i) {
            double x=a*std::cos(i*0.52), y=b*std::sin(i*0.52);
            sample.push_back({8+x*std::cos(t)-y*std::sin(t),7+y*std::cos(t)+x*std::sin(t)});
        }
        return ellipse(sample,c) && near(c.a,a) && near(c.b,b) &&
            near(distance(c.center,{8,7}),0) && near(std::sin(c.angle-t),0);
    };
    check(exactEllipse(6,3,0),"horizontal ellipse");
    check(exactEllipse(6,3,1.5707963267948966),"vertical ellipse");
    check(exactEllipse(6,3,0.74),"rotated ellipse");
    check(exactEllipse(5,4.999,0.1),"near circle");
    check(exactEllipse(7,0.1,0.42),"elongated ellipse");
    check(!ellipse(p,c),"too few ellipse points");
    check(!ellipse({{0,0},{1,1},{2,2},{3,3},{4,4}},c),"collinear ellipse input");
    check(!ellipse({{0,0},{0,0},{0,0},{0,0},{0,0}},c),"coincident input");
    check(!ellipse({{-2,4},{-1,1},{0,0},{1,1},{2,4}},c),"reject parabola");
    check(circle({{0,0},{4,0},{0,3}},c) && near(c.a,2.5) &&
          near(distance(c.center,{2,1.5}),0),"three-point circumcircle");
    check(ellipse({{5,0},{-5,0},{0,5},{0,-5},{3,4}},c) &&
          near(c.a,5) && near(c.b,5),"five-point conic solve");
    return failures ? 1 : 0;
}
