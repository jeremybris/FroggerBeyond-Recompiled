// Frogger Beyond: widescreen. The game only draws 4:3. With [graphics] widescreen on a wide display the host shows
// the frame at the screen's shape, which would stretch the picture sideways. RenderWare sets every camera's
// projection through SetTransform (its vertex programs are fed from it too), so the projection's x is narrowed by
// 4:3 over the frame's shape: the world keeps its proportions with more seen at the sides, and the HUD and the
// menus, drawn through the same cameras, keep their shape in the middle (the menus get bars at the sides).
// Read at every SetTransform, so the setting can be changed from the in-game menu while playing.
#include "app/app.h"
#include "gpu/vertex.h"

namespace {
// row major _11.._44: clip x = x _11 + y _21 + z _31 + _41
void Projection(float* m) {
    if (!app::Widescreen()) return;
    float n = (4.0f / 3.0f) / app::FrameAspect();
    m[0] *= n;
    m[4] *= n;
    m[8] *= n;
    m[12] *= n;
}
}  // namespace

void Frogger_WidescreenInit() { gpu::g_projection_hook = Projection; }
