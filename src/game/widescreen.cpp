// Frogger Beyond: widescreen. The game only draws 4:3. With [graphics] widescreen on a wide display the host shows
// the frame at the screen's shape, which would stretch the picture sideways. RenderWare sets every camera's
// projection through SetTransform (its vertex programs are fed from it too), so the projection's x is narrowed by
// 4:3 over the frame's shape: the world keeps its proportions with more seen at the sides, and the HUD and the
// menus, drawn through the same cameras, keep their shape in the middle (the menus get bars at the sides).
// Read at every SetTransform, so the setting can be changed from the in-game menu while playing.
//
// The HUD of a level (lives at the top left, coins at the top right) is drawn through the level's own perspective
// camera as flat quads a fixed 2 units in front of it. Left in the middle 4:3 they sit well inside a wide picture,
// so each is moved sideways, at its own shape, by the width of one side bar: what the 4:3 layout has in its left
// third goes out to the left edge, its right third to the right edge, and the middle third stays (the pause menu and
// the question boxes are drawn the same way, centred). A sheet over the whole 4:3 picture on that plane (the pause
// menu's dimming) is widened to cover the sides too.
#include <cmath>

#include "app/app.h"
#include "gpu/vertex.h"

namespace {
float Narrow() { return (4.0f / 3.0f) / app::FrameAspect(); }

// row major _11.._44: clip x = x _11 + y _21 + z _31 + _41
void Projection(float* m) {
    if (!app::Widescreen()) return;
    float n = Narrow();
    m[0] *= n;
    m[4] *= n;
    m[8] *= n;
    m[12] *= n;
}

// a fixed function draw through a perspective camera: its box on screen (-1 to 1, already narrowed) and its depths
bool HudPlace(const gpu::State&, float x0, float x1, float y0, float y1, float w0, float w1, float& a, float& b) {
    if (!app::Widescreen()) return false;
    float n = Narrow();
    if (n >= 0.999f) return false;
    // the HUD's plane: every vertex at one depth, close to the camera (the world starts tens of units away)
    if (w1 - w0 > 0.01f || w0 > 4.0f) return false;
    float l = x0 / n, r = x1 / n;
    // a sheet over the whole 4:3 picture (the pause menu's dimming): widened to the whole frame
    if (l <= -0.98f && r >= 0.98f && y0 <= -0.98f && y1 >= 0.98f) {
        a = 1.0f / n;
        b = 0.0f;
        return true;
    }
    // a small piece, in the layout's top band, wholly within its left or right third
    if (r - l > 0.5f || y0 < 0.4f || y1 - y0 > 0.6f) return false;
    a = 1.0f;
    if (r < -1.0f / 3.0f) b = -(1.0f - n);
    else if (l > 1.0f / 3.0f) b = 1.0f - n;
    else return false;
    return true;
}
}  // namespace

void Frogger_WidescreenInit() {
    gpu::g_projection_hook = Projection;
    gpu::g_fixed_place = HudPlace;
}
