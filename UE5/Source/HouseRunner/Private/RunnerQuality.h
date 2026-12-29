#pragma once

namespace Runner
{
// Percent of each dimension of the selected 3D target. HUD stays at output size.
inline constexpr int RenderPercent[] = {55, 100, 125};
int ScenePercent(int Tier);
bool ReducedMemory(int Tier);
}
