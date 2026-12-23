# Physics and combat

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[common.hpp](#commonhpp) · [motion.hpp](#motionhpp) · [motion.cpp](#motioncpp) · [damage.hpp](#damagehpp) · [damage.cpp](#damagecpp)

## common.hpp

[Read the file](../../src/common.hpp)

**[`struct V`](../../src/common.hpp#L6)**

Three floats used for positions, directions, axis vectors and RGB. Units depend on the caller.

| Definition | Role |
|---|---|
| [Line 8](../../src/common.hpp#L8) `float& V::operator[] (int i)` | Return a component reference. Out-of-range indices alias Z. |
| [Line 9](../../src/common.hpp#L9) `float V::operator[] (int i)const` | Read X, Y or Z by value. |
| [`V V::operator+(V b)const`](../../src/common.hpp#L10) | Add vectors componentwise. |
| [`V V::operator-(V b)const`](../../src/common.hpp#L11) | Subtract positions to get a displacement. |
| [`V V::operator-()const`](../../src/common.hpp#L12) | Reverse all three signs. |
| [`V V::operator*(float f)const`](../../src/common.hpp#L13) | Scale the vector by a scalar. |
| [`V V::operator/(float f)const`](../../src/common.hpp#L14) | Multiply by a reciprocal. Callers guard zero denominators. |
| [`V& V::operator+=(V b)`](../../src/common.hpp#L15) | Accumulate displacement in place. |
| [`V& V::operator-=(V b)`](../../src/common.hpp#L16) | Remove a displacement in place. |
| [`V& V::operator*=(float f)`](../../src/common.hpp#L17) | Rescale in place. |
| [`inline V operator*(float f,V v)`](../../src/common.hpp#L19) | Support scalar-first expressions with the same multiplication. |
| [`inline float dot(V a,V b)`](../../src/common.hpp#L20) | Project onto an axis or obtain squared length with equal arguments. |
| [`inline V cross(V a,V b)`](../../src/common.hpp#L21) | Build an oriented perpendicular from two vectors. |
| [`inline float len(V a)`](../../src/common.hpp#L22) | Compute Euclidean magnitude. |
| [`inline V unit(V a,V fallback={1,0,0})`](../../src/common.hpp#L23) | Normalize with a fallback for lengths at or below 1e−11. |
| [`inline V mix(V a,V b,float f)`](../../src/common.hpp#L24) | Interpolate or extrapolate linearly. The caller decides whether to clamp. |
| [`inline float clamp(float f,float a,float b)`](../../src/common.hpp#L25) | Bound a scalar to a closed interval. |
| [`inline V rotate(V a,V u,float b)`](../../src/common.hpp#L26) | Rotate by radians about a unit axis using Rodrigues’ formula. |

**[`struct Instance`](../../src/common.hpp#L27)**

A draw instance packs center, three oriented half-axes, RGB and a material parameter.

**[`struct Piece`](../../src/common.hpp#L28)**

A persistent room section has bounds, assembly membership, flags, index range and a removal bit.

**[`struct Room`](../../src/common.hpp#L29)**

Owns positions, collision indices, pieces and a revision used to synchronize navigation.

**[`struct Camera`](../../src/common.hpp#L30)**

World eye, view basis and a flag controlling third-person body visibility.

**[`struct Pose`](../../src/common.hpp#L31)**

Live center, facing, local up, speed, charge, attack envelope and support state.

**[`struct Hit`](../../src/common.hpp#L32)**

Closest contact with independent piece and animal IDs. Both default to −1.

## motion.hpp

[Read the file](../../src/motion.hpp)

| Definition | Role |
|---|---|
| [`inline constexpr float apartmentBounds::south(float x)`](../../src/motion.hpp#L10) | Return the southern edge, including the kitchen step. |
| [`inline constexpr float apartmentBounds::north(float x)`](../../src/motion.hpp#L11) | Return the northern edge at this position. |
| [`inline constexpr bool apartmentBounds::contains(V p)`](../../src/motion.hpp#L12) | Test the shared apartment footprint for steering and navigation. |

**[`struct Motion`](../../src/motion.hpp#L19)**

Owns the collision index and keeps the player pose, view, collider size and movement flags together.

| Definition | Role |
|---|---|
| [`bool Motion::canJump()const`](../../src/motion.hpp#L48) | Allow a support jump or the single remaining airborne impulse. |

## motion.cpp

[Read the file](../../src/motion.cpp)

**[`struct Spot`](../../src/motion.cpp#L10)**

Travel pad floor point and starting view angles.

| Definition | Role |
|---|---|
| [`V flat(V v, V n)`](../../src/motion.cpp#L22) | Remove the component normal to a surface. |
| [`float size2(V v)`](../../src/motion.cpp#L23) | Measure squared length without a square root. |
| [`V carry(V v,V n,V m)`](../../src/motion.cpp#L25) | Transport a tangent through a change in support normal, with a near-antipodal fallback. |
| [`V vmin(V a,V b)`](../../src/motion.cpp#L31) | Combine lower bounds componentwise. |
| [`V vmax(V a,V b)`](../../src/motion.cpp#L32) | Combine upper bounds componentwise. |

**[`struct Bounds`](../../src/motion.cpp#L33)**

Axis-aligned broad-phase box initially empty within the room’s scale.

| Definition | Role |
|---|---|
| [`void Bounds::add(Bounds b)`](../../src/motion.cpp#L35) | Enlarge the box to include another. |
| [`bool Bounds::overlaps(Bounds b)const`](../../src/motion.cpp#L36) | Include touching faces in box overlap. |
| [`float Bounds::center2(int axis)const`](../../src/motion.cpp#L39) | Compare doubled center coordinates during partitioning. |

**[`struct Ray`](../../src/motion.cpp#L41)**

A ray segment whose upper distance shrinks on closer hits.

| Definition | Role |
|---|---|
| [`bool Ray::overlaps(Bounds b)const`](../../src/motion.cpp#L44) | Intersect per-axis slab intervals, explicitly handling near-parallel rays. |

**[`struct Corridor`](../../src/motion.cpp#L62)**

A center segment with radius padding for safe reappearance.

| Definition | Role |
|---|---|
| [`bool Corridor::overlaps(Bounds b)const`](../../src/motion.cpp#L65) | Expand candidate boxes before testing the swept path. |

**[`struct Tree`](../../src/motion.cpp#L69)**

Contiguous depth-first bounding volume hierarchy with an indirection array.

**[`struct Tree::Node`](../../src/motion.cpp#L70)**

Stores bounds, leaf range and index following the subtree.

| Definition | Role |
|---|---|
| [`void Tree::split(const std::vector<Bounds>& boxes,int begin,int end)`](../../src/motion.cpp#L73) | Median-split the longest dimension until leaves hold at most ten entries. |
| [`void Tree::init(const std::vector<Bounds>& boxes)`](../../src/motion.cpp#L89) | Initialize stable IDs and build the hierarchy. |
| [`template <typename Probe, typename F> void Tree::visit(const Probe& probe,F f)const`](../../src/motion.cpp#L94) | Traverse iteratively, skipping rejected subtrees via the next index. |

**[`struct Contact`](../../src/motion.cpp#L104)**

One closest-point contact, stored as a direction and distance.

| Definition | Role |
|---|---|
| [`V onEdge(V p,V a,V b)`](../../src/motion.cpp#L105) | Project to a finite segment, protecting degenerate edges. |
| [`V separation(V p,V a,V b,V c,V n)`](../../src/motion.cpp#L111) | Use signed edge tests for face projection and otherwise choose the closest edge. |

**[`struct Motion::Collision`](../../src/motion.cpp#L120)**

Owns immutable spatial indices, the small-probe cache and temporary contacts for one Motion.

| Definition | Role |
|---|---|
| [`float Motion::Collision::floorAt(V p)const`](../../src/motion.cpp#L129) | Find the highest permanent floor slab under an XY position. |

**[`struct Motion::Collision::Cell`](../../src/motion.cpp#L140)**

A direct-mapped cache entry stores integer coordinates and candidate piece IDs.

| Definition | Role |
|---|---|
| [`template<class F> void Motion::Collision::nearby(V p,F f)`](../../src/motion.cpp#L142) | Cache broad-phase candidates in 6.25 cm tiles padded for short queries. |
| [`static bool Motion::Collision::local(V p)`](../../src/motion.cpp#L160) | Restrict cache addressing to a bounded neighborhood around the room. |
| [`template<class F> void Motion::Collision::pieces(Bounds b,F f)`](../../src/motion.cpp#L161) | Dispatch small boxes to the tile cache and larger ones to the hierarchy. |
| [`template<class F> void Motion::Collision::pieces(const Ray& ray,F f)`](../../src/motion.cpp#L166) | Reuse tiles for short rays beginning inside the local region. |
| [`template<class F> void Motion::Collision::pieces(const Corridor& c,F f)`](../../src/motion.cpp#L170) | Always traverse the hierarchy for padded corridors. |
| [`explicit Motion::Collision::Collision(Room& data)`](../../src/motion.cpp#L171) | Collect protected floor slabs and construct the top-level piece tree. |
| [`V Motion::Collision::vertex(int i)const`](../../src/motion.cpp#L181) | Resolve a collision index to its world position. |
| [`template <typename Probe, typename F> void Motion::Collision::query(const Probe& probe,F f)`](../../src/motion.cpp#L182) | Recheck live piece flags, build triangle trees on demand and invoke the probe callback. |
| [`bool Motion::Collision::corridor(V p,V q,float r)`](../../src/motion.cpp#L207) | Check a swept sphere against triangle endpoints, face crossings and edges. |
| [`bool Motion::Collision::phaseExit(V p,float radius)`](../../src/motion.cpp#L236) | Try the saved entry or a route to a pad, optionally via a raised clearance plane. |
| [`void Motion::Collision::contacts(V p,float reach,bool phase=false)`](../../src/motion.cpp#L252) | Gather and sort nearby surface contacts, merging flat protected slab seams. |
| [`Hit Motion::ray(V origin,V dir,float maxDistance)`](../../src/motion.cpp#L278) | Return the closest triangle crossing or the requested endpoint on a miss. |
| [`Motion::Motion(Room& r)`](../../src/motion.cpp#L302) | Build collision data and place the player at the second travel pad. |
| [`Motion::~Motion()`](../../src/motion.cpp#L303) | Destroy the private collision implementation where its type is complete. |
| [`bool Motion::fits(float newSize,float newRadius,V center)`](../../src/motion.cpp#L304) | Test a body size at a given center without changing any state. |
| [`bool Motion::resize(float newSize,float newRadius)`](../../src/motion.cpp#L316) | Anchor the feet, test final fit and adjust jump, pivot and camera only on success. |
| [`void Motion::travel(int index)`](../../src/motion.cpp#L330) | Load a travel pad’s view and place the collider slightly above it. |
| [`void Motion::teleport(V p)`](../../src/motion.cpp#L338) | Clear velocity, jump, grip and flight state and rebuild the camera. |
| [`void Motion::look(float rightRad,float upRad)`](../../src/motion.cpp#L345) | Rotate horizontal and local headings and clamp pitch. |
| [`void Motion::orient(V n)`](../../src/motion.cpp#L350) | Transport heading and facing onto the new surface. |
| [`void Motion::detach(bool jump)`](../../src/motion.cpp#L356) | Leave support, optionally applying a floor jump or wall impulse. |
| [`void Motion::toggleGrip()`](../../src/motion.cpp#L365) | Toggle adhesion unless flying or phasing, detaching from steep walls on release. |
| [`void Motion::advance(float dt)`](../../src/motion.cpp#L373) | Resolve one short displacement, choose support, handle wedges and enforce room bounds. |
| [`void Motion::step(float dt,float forward,float strafe,bool sprint,bool jump,bool boost,bool hover)`](../../src/motion.cpp#L506) | Integrate locomotion, subdivide travel, smooth pose speed and update the camera anchor. |
| [`void Motion::aim(float dt)`](../../src/motion.cpp#L594) | Probe the camera boom at five offsets, shorten immediately and lengthen gradually. |
| [`void Motion::beginPhase()`](../../src/motion.cpp#L620) | Remember the first entry point across recasts and disable adhesion. |
| [`bool Motion::canMaterialize()`](../../src/motion.cpp#L626) | Reject surface penetration and test each enclosing box for odd mesh crossing parity. |
| [`V Motion::phaseReturn()`](../../src/motion.cpp#L654) | Choose where ending Phase walk now would leave the player. |
| [`bool Motion::endPhase()`](../../src/motion.cpp#L660) | Choose a reachable exit or return to the saved entry, reporting relocation. |

## damage.hpp

[Read the file](../../src/damage.hpp)

**[`struct Damage`](../../src/damage.hpp#L11)**

Owns room integrity, queued attacks, hit feedback and transient fragment rendering.

**[`struct Damage::StructureHit`](../../src/damage.hpp#L28)**

HUD reference to a damaged section, its remaining HP and display time.

**[`struct Damage::Assembly`](../../src/damage.hpp#L37)**

Groups pieces, support dependencies and whole-object damage policy.

**[`struct Damage::Integrity`](../../src/damage.hpp#L43)**

One HP pool with the IDs already charged against it.

**[`struct Damage::Body`](../../src/damage.hpp#L49)**

A cosmetic rigid chip with linear and angular state and cached floor probes.

**[`struct Damage::Particle`](../../src/damage.hpp#L54)**

A short-lived spark with launch state, size and trail length.

**[`enum Damage::Shape`](../../src/damage.hpp#L58)**

Effect geometry vocabulary shared by attacks and class cues.

**[`struct Damage::Effect`](../../src/damage.hpp#L59)**

A timed shape with endpoints, axis, tint, radius and lifetime.

**[`struct Damage::Strike`](../../src/damage.hpp#L64)**

An impact snapshot with delay, optional ray retrace, cast ID, power and buff state.

## damage.cpp

[Read the file](../../src/damage.cpp)

| Definition | Role |
|---|---|
| [`float distSq(V p,V lo,V hi)`](../../src/damage.cpp#L17) | Compute squared distance from a point to the nearest point of a box. |
| [`float span(V v)`](../../src/damage.cpp#L21) | Return the longest component of a size vector. |
| [`template<class T> void trim(std::vector<T>& list,int cap)`](../../src/damage.cpp#L22) | Discard the oldest entries above the chosen capacity. |
| [`void streak(std::vector<Instance>& out,V a,V b,float w,V rgb,float coat)`](../../src/damage.cpp#L26) | Convert a luminous segment into an oriented box, skipping degenerate spans. |
| [`Damage::Damage(Room& r)`](../../src/damage.cpp#L34) | Reserve transient buffers and index the intact apartment. |
| [`float Damage::random()`](../../src/damage.cpp#L41) | Generate a deterministic cosmetic xorshift sample. |
| [`V Damage::direction()`](../../src/damage.cpp#L45) | Sample a spherical direction using uniform azimuth and vertical component. |
| [`void Damage::indexRoom()`](../../src/damage.cpp#L50) | Classify assemblies and order support dependencies from low to high. |
| [`int Damage::durability(int piece)const`](../../src/damage.cpp#L97) | Read the shared or local HP pool, distinguishing gone from protected or invalid. |
| [`void Damage::fracture(float radius,int directPiece,uint64_t volley,int power)`](../../src/damage.cpp#L106) | Apply area damage once per cast and pool, propagate lost supports and emit bounded chips. |
| [`void Damage::spray(float radius,V tint,V energy,int count)`](../../src/damage.cpp#L214) | Emit short trails in the impact hemisphere and enforce the spark cap. |
| [`Hit Damage::targetRay(V origin,V direction,float range)`](../../src/damage.cpp#L228) | Choose the closest wildlife or geometry contact when a fauna system is attached. |
| [`void Damage::fire(Hit hit,float radius,bool stomp)`](../../src/damage.cpp#L231) | Resolve a developer blast immediately with full structural power. |
| [`void Damage::landing(Body& b)`](../../src/damage.cpp#L250) | Refresh the reachable floor for a falling fragment. |
| [`void Damage::step(float dt)`](../../src/damage.cpp#L262) | Age impacts, advance loose debris and process queued attacks. |
| [`void Damage::drawParts()`](../../src/damage.cpp#L300) | Rebuild transient instances from cosmetic and attack state. |
| [`void Damage::repair()`](../../src/damage.cpp#L332) | Restore removed pieces, reset pools and clear pending damage and effects. |

**[`struct Damage::Cast`](../../src/damage.cpp#L351)**

Short-lived attack builder for hero patterns using the current camera and one volley ID.

| Definition | Role |
|---|---|
| [`Damage::Cast::Cast(Damage& owner,int model,const Camera& cam,const Pose& p,float size, float radius,uint64_t id,int power)`](../../src/damage.cpp#L361) | Build a support-relative aim basis, muzzle, accent, charge and square-root reach scale. |
| [`V Damage::Cast::radial(float fraction)const`](../../src/damage.cpp#L373) | Rotate forward about local up by a fraction of one revolution. |
| [`V Damage::Cast::ground(float ahead,float across=0,float lift=0)const`](../../src/damage.cpp#L374) | Map scaled forward, sideways and vertical offsets to world space. |
| [`static bool Damage::Cast::contact(Hit h)`](../../src/damage.cpp#L377) | Recognize a hit on either a surface or a creature. |
| [`void Damage::Cast::fx(Shape shape,V a,V b,float r,float life,float delay=0,float white=0)`](../../src/damage.cpp#L378) | Schedule a colored trace using negative initial age for delay. |
| [`void Damage::Cast::seal(Shape shape,V pos,V axis,float r,float delay=0,float life=.26f)`](../../src/damage.cpp#L381) | Place an oriented mark just above its supporting surface. |
| [`void Damage::Cast::apply(Hit h,float r,float time,bool area=false)`](../../src/damage.cpp#L384) | Resolve an immediate strike or append a by-value delayed snapshot. |
| [`void Damage::Cast::patch(V source,V dest,float r,float delay)`](../../src/damage.cpp#L393) | Trace from the parent anchor so a generated impact stops at intervening geometry. |
| [`void Damage::Cast::zone(V pos,float r,float time)`](../../src/damage.cpp#L400) | Place a scaled area patch from the caster center. |
| [`Hit Damage::Cast::ray(float x,float y,float range)`](../../src/damage.cpp#L401) | Offset the camera ray in screen-space basis directions. |
| [`void Damage::Cast::bolt(V origin,Hit h,Shape shape,float width,float r,float start,float travel)`](../../src/damage.cpp#L404) | Pair a visible projectile with a strike due after start delay plus travel. |
| [`void Damage::Cast::release(bool secondary)`](../../src/damage.cpp#L408) | Dispatch the selected weapon branch. |
| [`void Damage::Cast::primary()`](../../src/damage.cpp#L409) | Generate hero-specific primary patterns including charge-dependent spread and retraces. |
| [`void Damage::Cast::alternate()`](../../src/damage.cpp#L626) | Construct secondary footprints and staggered area or projectile actions. |
| [`void Damage::attack(int model,bool secondary,const Camera& c,const Pose& p,float size,float radius)`](../../src/damage.cpp#L826) | Select base power and cast implementation, cap queues and regenerate visual instances. |
| [`void Damage::ultimate(int model,const Camera& c,const Pose& p,float size,float radius)`](../../src/damage.cpp#L1071) | Emit an immediate common pulse and any additional hero footprint under one volley budget. |

**[`enum Path`](../../src/damage.cpp#L1089)**

Local ultimate distribution choices such as lanes, paired rails and rings.

**[`struct Form`](../../src/damage.cpp#L1090)**

Per-hero footprint, timing and effect parameters for ultimate placement.

| Definition | Role |
|---|---|
| [`void Damage::traitEffect(int classIndex,V center,float scale,V color)`](../../src/damage.cpp#L1209) | Emit the selected class’s visual signature without scheduling damage. |
| [`bool Damage::nextLink(Strike& s)`](../../src/damage.cpp#L1268) | Select and strike the nearest visible, unvisited assembly at the next Chain bolt hop. |
| [`void Damage::strike(const Strike& s)`](../../src/damage.cpp#L1294) | Optionally retrace, resolve targets, apply separate creature and section budgets and emit sparks. |
| [`void Damage::simulateAttacks(float dt)`](../../src/damage.cpp#L1326) | Age effects, dispatch due strikes and compact both lists. |
| [`void Damage::drawAttacks()`](../../src/damage.cpp#L1341) | Tessellate live shapes into colored streaks according to age and lifetime. |
