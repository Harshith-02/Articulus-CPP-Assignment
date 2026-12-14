#include "Geometry.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace geo {
static double sq(double x) { return x*x; }
double distance(Point p, Point q) {
    return std::sqrt(sq(p.x-q.x) + sq(p.y-q.y));
}
Point node(int i) { return {double(i%side), double(i/side)}; }

Map::Map(double w, double h) {
    step = std::max(1.0, std::min(w,h)) / (side+1);
    double extent = step*(side-1);
    origin = {(w-extent)/2, (h-extent)/2};
}
Point Map::screen(Point p) const {
    return {origin.x+p.x*step, origin.y+p.y*step};
}
Point Map::logical(Point p) const {
    return {(p.x-origin.x)/step, (p.y-origin.y)/step};
}
int Map::hit(Point pixel) const {
    Point p = logical(pixel);
    int x = int(std::floor(p.x+0.5)), y = int(std::floor(p.y+0.5));
    if (x<0 || y<0 || x>=side || y>=side) return -1;
    int i = y*side+x;
    return distance(p,node(i)) <= 0.32 ? i : -1;
}

Bounds raster(Point center, double radius) {
    Bounds result = {};
    if (!(radius>0) || !std::isfinite(radius)) return result;
    double r2 = sq(radius);
    const double tolerance = 1e-12 * std::max(1.0,r2);
    for (int i=0; i<count; ++i) {
        Point p = node(i);
        double x = std::abs(p.x-center.x), y = std::abs(p.y-center.y);
        // The curve meets this nearest-point cell iff its distance range contains r.
        double low = sq(std::max(x-0.5,0.0)) + sq(std::max(y-0.5,0.0));
        double high = sq(x+0.5) + sq(y+0.5);
        if (low>r2+tolerance || high<r2-tolerance) continue;
        double d = distance(p,center);
        if (result.grid.none() || d<result.inner) result.inner = d;
        result.outer = std::max(result.outer,d);
        result.grid.set(i);
    }
    return result;
}

// Normalize by RMS distance to make rank checks independent of units.
static bool normalize(const std::vector<Point>& input, std::vector<Point>& points,
                      Point& mean, double& scale) {
    mean = {0,0};
    double n = double(input.size());
    for (Point p : input) { mean.x += p.x/n; mean.y += p.y/n; }
    double sum = 0;
    for (Point p : input) sum += sq(p.x-mean.x)+sq(p.y-mean.y);
    scale = std::sqrt(sum/n);
    if (!(scale>0) || !std::isfinite(scale)) return false;
    for (Point p : input) points.push_back({(p.x-mean.x)/scale,(p.y-mean.y)/scale});
    return true;
}

bool circle(const std::vector<Point>& input, Curve& result) {
    Point mean;
    double scale;
    std::vector<Point> points;
    if (input.size()<3 || !normalize(input,points,mean,scale)) return false;
    double xx=0, xy=0, yy=0, u=0, v=0;
    for (Point p : points) {
        double z = (sq(p.x)+sq(p.y))/2;
        xx+=sq(p.x); xy+=p.x*p.y; yy+=sq(p.y);
        u+=p.x*z; v+=p.y*z;
    }
    double det = xx*yy-xy*xy;
    if (det <= 1e-10*sq(xx+yy)) return false;
    Point c = {(yy*u-xy*v)/det,(xx*v-xy*u)/det};
    // Eliminate radius analytically. Minimize variance of radial distances.
    double n = double(points.size());
    auto error = [&](Point q, double& radius) {
        radius = 0;
        for (Point p : points) radius += distance(q,p)/n;
        double cost = 0;
        for (Point p : points) cost += sq(distance(q,p)-radius);
        return cost;
    };
    double radius, cost = error(c,radius), damping = 1e-5;
    for (int k=0; k<48 && cost>1e-24; ++k) {
        double sx=0, sy=0;
        xx=xy=yy=u=v=0;
        for (Point p : points) {
            double d = distance(c,p);
            if (d<1e-14) continue;
            double x=(c.x-p.x)/d, y=(c.y-p.y)/d;
            sx+=x; sy+=y;
            xx+=x*x; xy+=x*y; yy+=y*y;
            u+=x*(radius-d); v+=y*(radius-d);
        }
        // Center the Jacobian because the mean distance also varies with c.
        xx+=damping-sx*sx/n; xy-=sx*sy/n; yy+=damping-sy*sy/n;
        det=xx*yy-xy*xy;
        if (!(det>0)) break;
        Point next = {c.x+(yy*u-xy*v)/det,c.y+(xx*v-xy*u)/det};
        double r, candidate = error(next,r);
        if (candidate>=cost) { damping*=10; continue; }
        double gain=cost-candidate;
        c=next; radius=r; cost=candidate;
        damping=std::max(1e-12,damping/3);
        if (gain<1e-14) break;
    }
    radius*=scale;
    Point center = {mean.x+c.x*scale,mean.y+c.y*scale};
    if (!std::isfinite(center.x) || !std::isfinite(center.y) ||
        !std::isfinite(radius) || !(radius>0) || radius>1000*scale) return false;
    result = {center,radius,radius,0};
    return true;
}
}

#include <array>
namespace geo {
typedef std::array<double,6> Row;

// Apply Householder reflections to the design matrix and RHS together.
// A small diagonal indicates that the five parameters are not identifiable.
static bool solveConic(std::vector<Row>& rows, double (&z)[5]) {
    const double threshold=1e-10*std::sqrt(double(rows.size()));
    for (int k=0; k<5; ++k) {
        double norm2=0;
        for (size_t i=k; i<rows.size(); ++i) norm2+=sq(rows[i][k]);
        double norm=std::sqrt(norm2);
        if (!(norm>threshold)) return false;
        double diagonal=rows[k][k]>=0 ? -norm : norm;
        rows[k][k]-=diagonal;
        double halfLength2=-diagonal*rows[k][k];
        for (int j=k+1; j<=5; ++j) {
            double dot=0;
            for (size_t i=k; i<rows.size(); ++i) dot+=rows[i][k]*rows[i][j];
            for (size_t i=k; i<rows.size(); ++i) rows[i][j]-=rows[i][k]*dot/halfLength2;
        }
        rows[k][k]=diagonal;
    }
    for (int i=4; i>=0; --i) {
        double rhs=rows[i][5];
        for (int j=i+1; j<5; ++j) rhs-=rows[i][j]*z[j];
        z[i]=rhs/rows[i][i];
        if (!std::isfinite(z[i])) return false;
    }
    return true;
}

bool ellipse(const std::vector<Point>& input, Curve& result) {
    std::vector<Point> points;
    double scale;
    Point mean;
    if (input.size()<5 || !normalize(input,points,mean,scale)) return false;
    // Fix the quadratic trace at 2, leaving five unknown coefficients.
    std::vector<Row> rows;
    for (Point p : points) {
        double x=p.x, y=p.y;
        Row row={{x*x-y*y,2*x*y,2*x,2*y,1,-x*x-y*y}};
        rows.push_back(row);
    }
    double z[5];
    if (!solveConic(rows,z)) return false;
    double gap=std::sqrt(sq(z[0])+sq(z[1]));
    if (!(gap<1-1e-8)) return false;
    double det=(1-gap)*(1+gap);
    Point c={((z[0]-1)*z[2]+z[1]*z[3])/det,
             (z[1]*z[2]-(1+z[0])*z[3])/det};
    double level=-z[4]-z[2]*c.x-z[3]*c.y;
    if (!(level>0)) return false;
    double a=scale*std::sqrt(level/(1-gap)), b=scale*std::sqrt(level/(1+gap));
    double angle=gap<1e-14 ? 0 : 0.5*std::atan2(-z[1],-z[0]);
    Point center={mean.x+scale*c.x,mean.y+scale*c.y};
    if (!std::isfinite(a) || !std::isfinite(b) || !(b>0) || a>1000*scale ||
        !std::isfinite(center.x) || !std::isfinite(center.y)) return false;
    result={center,a,b,angle};
    return true;
}
}
