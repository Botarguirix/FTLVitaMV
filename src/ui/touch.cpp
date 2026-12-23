#include "ui/touch.h"

namespace ui::touch {

namespace {
struct Zone {
    int16_t x, y, w, h;
    int* sel;
    int idx;
    uint32_t button;
};
constexpr int kMax = 64;
Zone g_zones[kMax];
int g_count = 0;

struct Gesture {
    bool rear = false, moved = false, two = false;
    int x = 0, y = 0, frames = 0;
    bool edge = false;
    int stickDir = 0, stickFrames = 0;
} g;

void press(plat::InputState& in, uint32_t b) {
    in.pressed |= b;
    in.held |= b;
}
}  // namespace

void gestures(plat::InputState& in) {
    using namespace plat;
    if (in.rearFingers) {
        if (!g.rear) {
            g.rear = true;
            g.moved = g.two = false;
            g.frames = 0;
            g.x = in.bx;
            g.y = in.by;
        }
        ++g.frames;
        if (in.rearFingers >= 2) g.two = true;
        const int dx = in.bx - g.x, dy = in.by - g.y;
        const int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (!g.two && (ax >= kRearStep || ay >= kRearStep)) {
            press(in, ax > ay ? (dx > 0 ? BTN_RIGHT : BTN_LEFT) : (dy > 0 ? BTN_DOWN : BTN_UP));
            g.x = in.bx;
            g.y = in.by;
            g.moved = true;
        }
    } else if (g.rear) {
        g.rear = false;
        if (g.two && !g.moved && g.frames < 20) press(in, BTN_START);
    }
    // Left-edge swipe: the press is held back so it does not also click what is under it.
    if (in.touchPressed && in.tx < 14) {
        g.edge = true;
        in.touchPressed = false;
    }
    if (g.edge && !in.touchHeld) g.edge = false;
    if (g.edge && in.tx > 80) {
        g.edge = false;
        press(in, BTN_CIRCLE);
    }
    const int ax = in.rx < 0 ? -in.rx : in.rx, ay = in.ry < 0 ? -in.ry : in.ry;
    const int dir = (ax < 64 && ay < 64) ? 0 : ax > ay ? (in.rx > 0 ? BTN_RIGHT : BTN_LEFT) : (in.ry > 0 ? BTN_DOWN : BTN_UP);
    if (dir != g.stickDir) g.stickDir = dir, g.stickFrames = 0;
    if (dir) {
        if (g.stickFrames == 0 || (g.stickFrames >= 24 && g.stickFrames % 8 == 0)) press(in, uint32_t(dir));
        ++g.stickFrames;
    }
}

void clear() { g_count = 0; }

void add(int x, int y, int w, int h, int* sel, int idx, uint32_t button) {
    if (g_count < kMax && w > 0 && h > 0) g_zones[g_count++] = Zone{int16_t(x), int16_t(y), int16_t(w), int16_t(h), sel, idx, button};
}

bool apply(plat::InputState& in) {
    if (!in.touchPressed) return false;
    for (int i = g_count - 1; i >= 0; --i) {  // drawn last = on top
        const Zone& z = g_zones[i];
        if (in.tx < z.x || in.ty < z.y || in.tx >= z.x + z.w || in.ty >= z.y + z.h) continue;
        if (z.sel) *z.sel = z.idx;
        in.pressed |= z.button;
        in.held |= z.button;
        in.touchPressed = false;
        plat::log("touch: zone %d at %d,%d (sel %d, button %03x)", i, in.tx, in.ty, z.idx, unsigned(z.button));
        return true;
    }
    return false;
}

}  // namespace ui::touch
