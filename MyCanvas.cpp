#include "MyCanvas.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
using namespace geo;

MyCanvas::MyCanvas() : selection(), shape(), dragging(false), visible(false) {}

const char* MyCanvas::title() {
#ifdef RASTER_APP
    return "Raster | Drag a circle";
#else
    return "Fit | Click points   G circle   E ellipse   C clear";
#endif
}
void MyCanvas::reset() {
    selection = Bounds();
    visible = dragging = false;
    glutSetWindowTitle(title());
}

void MyCanvas::outline(const Curve& curve, bool bound) {
    if (curve.a<=0 || curve.b<=0) return;
    Map map(_width,_height);
    Point c = map.screen(curve.center);
    double co=std::cos(curve.angle), si=std::sin(curve.angle);
    const double turn=2*std::acos(-1.0);
    // Keep polygon sagitta under roughly 0.25 pixels for ordinary radii.
    int segments = int(std::min(8192.0, std::max(96.0,5*std::sqrt(map.step*curve.a))));
    if (bound) glColor3ub(240,20,20);
    else glColor3ub(0,42,230);
    glLineWidth(bound ? 1.5f : 3.5f);
    glBegin(GL_LINE_LOOP);
    for (int i=0; i<segments; ++i) {
        double t = turn*i/segments;
        double x=curve.a*std::cos(t), y=curve.b*std::sin(t);
        glVertex2d(c.x+0.5+map.step*(co*x-si*y),_height-c.y-0.5-map.step*(si*x+co*y));
    }
    glEnd();
}

void MyCanvas::display() {
    clear();
    glPushAttrib(GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    Map map(_width,_height);
    glPointSize(float(std::max(1.0,std::min(12.0,map.step*0.4))));
    glBegin(GL_POINTS);
    for (int i=0; i<count; ++i) {
        Point p = map.screen(node(i));
        if (selection.grid[i]) glColor3ub(0,42,230);
        else glColor3ub(188,188,188);
        glVertex2d(p.x+0.5,_height-p.y-0.5);
    }
    glEnd();
    if (visible) outline(shape,false);
#ifdef RASTER_APP
    if (selection.grid.any()) {
        outline({shape.center,selection.inner,selection.inner,0},true);
        outline({shape.center,selection.outer,selection.outer,0},true);
    }
#endif
    glPopAttrib();
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y) {
    if (button!=GLUT_LEFT_BUTTON) return;
    Map map(_width,_height);
    Point cursor = {double(x),double(y)};
#ifdef RASTER_APP
    if (state==GLUT_DOWN) {
        reset();
        shape = {map.logical(cursor),0,0,0};
        dragging = true;
    } else if (dragging) {
        onMotion(x,y);
        dragging = false;
        selection = raster(shape.center,shape.a);
    }
#else
    if (state!=GLUT_DOWN) return;
    int i=map.hit(cursor);
    if (i<0) return;
    selection.grid.flip(i);
    visible=false;
    glutSetWindowTitle(title());
#endif
    refresh();
}
void MyCanvas::onMotion(int x, int y) {
    if (!dragging) return;
    Point p=Map(_width,_height).logical({double(x),double(y)});
    shape.a=shape.b=distance(p,shape.center);
    visible=shape.a>0;
    refresh();
}
void MyCanvas::onKeyboard(unsigned char key, int, int) {
    if (key==27) std::exit(0);
    if (key=='c' || key=='C') reset();
#ifdef FIT_APP
    bool fitEllipse = key=='e' || key=='E';
    if (fitEllipse || key=='g' || key=='G') {
        std::vector<Point> points;
        for (int i=0; i<count; ++i)
            if (selection.grid[i]) points.push_back(node(i));
        visible=fitEllipse ? ellipse(points,shape) : circle(points,shape);
        glutSetWindowTitle(visible ? title() : (fitEllipse ? "Ellipse needs 5+ points defining a valid ellipse" : "Circle needs 3+ noncollinear points with a stable fit"));
    }
#endif
    refresh();
}
