#pragma once
#include "Canvas.h"
#include "Geometry.h"

class MyCanvas : public Canvas {
public:
    MyCanvas();
    static const char* title();
    void display() override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMotion(int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;
private:
    geo::Bounds selection;
    geo::Curve shape;
    bool dragging, visible;
    void reset();
    void outline(const geo::Curve& curve, bool bound);
};
