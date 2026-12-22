# Shader walkthrough

[Source guide](../../01-Source-Code-Deep-Dive.md) · [C++ graphics reference](05-Graphics.md) · [All systems](README.md)

Each row below covers a GLSL file. The functions within that file are described together because vertex outputs, uniform packing and framebuffer attachments form a single contract. Program pairs are selected by [Renderer::init](../../src/render.cpp), [Renderer::initFauna](../../src/fauna_render.cpp), [Renderer::portrait](../../src/showcase.cpp), [HorrorRender::init](../../src/horror_render.cpp) and [UI::init](../../src/ui.cpp).

## World geometry

All four world mesh paths publish position `P`, normal `N`, color `C`, UV, irradiance, a flat material tag and roughness. They form camera coordinates with `t = (P − eye) × basis` in row-vector notation. With forward view distance `t.z`, clip coordinates are `(fx × t.x, fy × t.y, A × t.z + B, t.z)`. The depth convention follows from the supplied `A` and `B`. The portrait programs can reuse the geometry stages with a different projection.

| Stage | Function contract |
|---|---|
| [room.vert](../../shaders/room.vert) | `main` passes packed room attributes into the common surface interface. Lighting and material tags originate in the asset stream. The position is `invariant` so the depth pre-pass and surface programs agree exactly. |
| [beast.vert](../../shaders/beast.vert) | `main` decodes the coat, deforms a sphere into one of seven profiles, corrects the normal and constructs local UVs. Each basis contribution to the normal is divided by its squared axis length, the inverse-transpose result for orthogonal scaled axes. Zero axes will cause problems here. |
| [shards.vert](../../shaders/shards.vert) | `main` transforms cube instances for debris and attack effects. It supplies a zero normal and material ID 17 so the shared surface stage can recover a face normal and use the effect’s coat. |
| [fauna.vert](../../shaders/fauna.vert) | `spin` evaluates a quaternion rotation using two cross products. `main` loads adjacent pose pairs, aligns their signs, blends rotation and dual displacement, normalizes both by the real quaternion length, recovers translation and applies the species orientation and length. |

For wildlife, `q` and `−q` encode the same rotation. If two nearly opposite encodings are averaged directly, the interpolated quaternion can approach zero. The sign chosen from the real quaternion dot product also multiplies its paired dual part. With scalar-last quaternion storage, translation is `2 × (q.w × d.xyz − d.w × q.xyz + cross(q.xyz, d.xyz))`. The rotation is applied to both positions and normals. Only positions receive translation. Each vertex has one rigid part index, so interpolation is between animation samples of that part.

## Lighting and materials

[fast.frag](../../shaders/fast.frag) is the lower-cost apartment path. `saturate` bounds scalar weights. `pulse` computes squared radial distance, rejects energy outside the light and rolls off with distance. `main` shades the apartment from material tags, texture lookups, lighting modes and transient light sources. This path writes a scene color without the full material buffer. Performance mode bypasses the postprocessing logic that consumes that extra buffer.

[surface.frag](../../shaders/surface.frag) serves the richer apartment shader and the common character and debris surface path.

| Functions | Why they exist |
|---|---|
| `sq`, `sat`, `max3`, `pow5`, `safeUnit` | Express repeated algebra directly, bound angular factors and avoid unbounded inverse lengths on degenerate vectors. |
| `hash` and `lineDist` | Produce position-dependent pattern variation and the distance to a finite line segment. Clamping the projection to the segment keeps patterns from extending through their endpoints. |
| `encode` | Compress positive scene radiance with `sqrt(c / (1 + c))` to fit the color attachment. Postprocessing approximately recovers linear values using the inverse. |
| `spec` | Evaluate a GGX-style normal distribution, visibility approximation and fifth-power Fresnel term. Roughness includes a light-size term and the highlight is bounded. |
| `strip` and `reflections` | Approximate ceiling lights, shelves and other practical lights as softened angular rectangles. Reflection width increases with roughness. The lighting mode controls which reflected sources are active. |
| `perturb` | Use screen derivatives to reconstruct a surface gradient, then limit excessive slopes that can become unstable at shallow angles. |
| `pulse` | Accumulate a local cyan flash using the diffuse and specular response of the receiving material. |
| `main` | Resolve geometric normals and material tags, apply textures and relief, integrate room and actor lighting, and publish scene color and the auxiliary geometry buffer. The optional depth branch keeps older GL drivers on the same reversed depth convention. |

[depth.frag](../../shaders/depth.frag) has an empty `main` for the optional depth pre-pass. `HR_GLASS` fixes the material tag of `surface.frag` to glass so the compiler removes the others.

`Program::load` injects `HR_FRAGMENT_DEPTH` after the version line when zero-to-one clip control is unavailable. The material, fast and silk fragment paths then reconstruct `gl_FragDepth = A + B × gl_FragCoord.w`. Any additional depth-tested world shader must implement the matching convention. A forward-depth material in this pass can occlude much closer objects.

## Ground contact and silk

| Stage | Function contract |
|---|---|
| [fauna_contact.vert](../../shaders/fauna_contact.vert) | `main` generates a six-vertex footprint plane from `gl_VertexID`, scales it by body length and applies orientation. |
| [fauna_contact.frag](../../shaders/fauna_contact.frag) | `soft` is a Gaussian-like radial weight. `main` reconstructs the depth under the projected footprint, rejects a large gap and combines a broad body shadow with up to eight toe contacts. This prevents shadows floating over destroyed supports. |
| [fauna_silk.vert](../../shaders/fauna_silk.vert) | `main` crosses view-space tangent and position to expand each strand toward the camera. A minimum screen width keeps lines visible and a compensating coverage factor preserves their apparent area. |
| [fauna_silk.frag](../../shaders/fauna_silk.frag) | `main` combines the strand’s edge coordinate, fractional coverage, glint and room lighting. The optional fragment-depth path matches the apartment. Silk here is visual geometry. |

## Reconstruction and output

[fullscreen.vert](../../shaders/fullscreen.vert) uses `main` to synthesize an oversized triangle from vertex IDs. Its UVs cover the viewport without a diagonal seam and without uploading a quad. The following fragment stages use that vertex shader.

| Stage | Functions and design |
|---|---|
| [temporal.frag](../../shaders/temporal.frag) | `depth` inverts the projection. `main` removes jitter, reconstructs the camera-space point and reprojects it through the previous view. It clamps history to the current five-sample color envelope plus a margin, lowers trust on disagreement and stores logarithmic depth in alpha. |
| [glow.frag](../../shaders/glow.frag) | `main` evaluates a normalized 15-tap Gaussian-like kernel. Pass zero gates bright regions. The second pass filters the other axis. The CPU provides orthogonal offsets and two reduced-size targets. |
| [post.frag](../../shaders/post.frag) | `sq` handles repeated products. `inv` approximately decodes compressed radiance with a protected denominator. `zAt` and `pos` reconstruct view distance and position. `rand` decorrelates sample directions and grain, while `scintillation` hashes integer pixel and time coordinates for night vision. `aces` is a fitted tone curve. `readColor` selects aperture sampling or neighborhood sharpening. `main` coordinates the lens warp, quality-dependent occlusion, color bleeding, screen reflections, glow, grading, noise and intensifier output. |

Balanced and High begin temporal reuse at 0.74 and 0.84 respectively. These are maximum input weights. Occlusion and color changes reduce the final blend. There is no per-object velocity stream here. A fast-moving limb can therefore need history rejection even under a static camera. Test an animated foreground over bright trim before increasing the history weight.

Night vision warps sample coordinates before reconstructing the scene. With horizontal normalized coordinate `x`, the sampled X is `tan(1.041 × x) / tan(1.041)`. Its inverse uses `atan`. The warped Y factor is `0.824 + 0.17 × x²`. The [enemy meter projection](../../src/vitals.cpp) uses the inverse mapping to place overlays. Phosphor color is applied after signal gain and noise so changing white to green does not alter the projection.

## Portrait studios

| Stage | Function contract |
|---|---|
| [showcase.frag](../../shaders/showcase.frag) | `visibility` samples a three-by-three neighborhood in the key-light depth image. `lobe` shapes a directional highlight. `main` writes the light-pass depth representation or shades the subject for the camera pass. Paired with `beast.vert` or `fauna.vert`. |
| [studio.frag](../../shaders/studio.frag) | `grain` breaks up smooth studio gradients. `backdrop` creates the hero background and ground cues. `depth` reads the studio depth convention. `main` combines the portrait, backdrop and optional hitbox presentation. |
| [fauna_studio.frag](../../shaders/fauna_studio.frag) | `grain` adds subtle variation. `keyLight` averages 18 rotated depth comparisons. `backdrop` shades the floor relative to the specimen’s size. `depth` reconstructs studio distance. `main` composites the framed subject and its shadows. |

The hero portrait reuses framebuffer images between stages. Detach a texture from the current framebuffer before sampling it. The key-light pass and the final studio pass read different projections, so a matrix copied from the main world renderer will produce incorrect shadows even if the subject still appears.

## Scares and interface

| Stage | Function contract |
|---|---|
| [horror.vert](../../shaders/horror.vert) | `row` interpolates adjacent affine rows using a frame stride. `main` reads three rows per part, transforms the vertex, corrects its normal and applies an independent close-up lens. The 41 samples store affine matrices, unlike the dual-quaternion wildlife bank. |
| [horror.frag](../../shaders/horror.frag) | `hash` and `noise` supply deterministic spatial variation. `main` shades the isolated character using local coordinates, normals, pigment, time and ID. |
| [horror_fx.frag](../../shaders/horror_fx.frag) | `hash` seeds cells, `noise` smoothly blends four values, `streak` produces a soft narrow mark, and `sparks` distributes animated marks. `main` chooses ID- and phase-dependent screen effects and blends the stage over the output. |
| [ui.vert](../../shaders/ui.vert) | `main` maps top-left logical pixels to clip coordinates with inverted Y and passes ink and UV through unchanged. |
| [ui.frag](../../shaders/ui.frag) | `titleRoom` transforms and grades the cached background with a gentle drift. `main` branches on the encoded U range and uses screen derivatives to smooth coverage on glyphs, discs and circular portraits. |

The UI’s reserved material bands are a compact convention shared with CPU vertex builders. Negative U selects the floor plan, ordinary atlas coordinates select font alpha, 2–3 selects a portrait, 4–5 the title room, 6–8 a disc, 9–11 a halo and 12–13 a circular portrait. Keep every vertex in one triangle within the same band. Crossing a branch threshold by interpolation would sample the wrong texture partway across the shape.

For regressions, begin with [prints_test.cpp](../../tests/prints_test.cpp), [lighting_test.cpp](../../tests/lighting_test.cpp), [cycle_lighting_test.cpp](../../tests/cycle_lighting_test.cpp) and [minimap_test.cpp](../../tests/minimap_test.cpp). Compare both GPU clip-control paths when the driver permits it, then test a portrait followed by gameplay to expose a leaked framebuffer, viewport or depth setting.
