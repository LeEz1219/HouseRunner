# Wildlife, Director and navigation

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[fauna.hpp](#faunahpp) · [pacing.hpp](#pacinghpp) · [fauna.cpp](#faunacpp) · [director.cpp](#directorcpp) · [climb.hpp](#climbhpp) · [climb.cpp](#climbcpp) · [navigation.hpp](#navigationhpp) · [navgrid.hpp](#navgridhpp) · [navigation.cpp](#navigationcpp)

## fauna.hpp

[Read the file](../../src/fauna.hpp)

**[`struct Species`](../../src/fauna.hpp#L12)**

Immutable species parameters, attack descriptions, sensory ranges, home and timings indexed with art and sound.

| Definition | Role |
|---|---|
| [`inline bool airborne(int i)`](../../src/fauna.hpp#L102) | Classify the two contiguous groups of flyers. |

**[`struct Critter`](../../src/fauna.hpp#L104)**

One runtime slot per species, including perception, animation, tactics, path, climb and hit memory.

**[`enum Critter::State`](../../src/fauna.hpp#L105)**

The ten discrete behavior states used by decision logic and diagnostics.

**[`struct Critter::Contact`](../../src/fauna.hpp#L125)**

Record applied power for one volley in a 16-entry circular history.

**[`struct Fauna`](../../src/fauna.hpp#L129)**

Owns all actors, player health, perception and pacing state, the route planner and optional sound output.

| Definition | Role |
|---|---|
| [`static constexpr int Fauna::tierHP(int tier)`](../../src/fauna.hpp#L137) | Compute starting enemy health as 120 + 40 per zero-based tier. |
| [`static constexpr int Fauna::tierCount(int tier)`](../../src/fauna.hpp#L138) | Compute starting population as 10 + 15 per tier. |

**[`struct Fauna::Director`](../../src/fauna.hpp#L150)**

Shared movement estimates, hint and scent history, encounter pressure and assignment limits.

**[`struct Fauna::Director::Trail`](../../src/fauna.hpp#L151)**

A location and timestamp in the Director’s 28-entry trail.

| Definition | Role |
|---|---|
| [`explicit Fauna::Fauna(Motion& motion)`](../../src/fauna.hpp#L166) | Attach movement and initialize population state. |

## pacing.hpp

[Read the file](../../src/pacing.hpp)

**[`struct balance::Profile`](../../src/pacing.hpp#L8)**

Difficulty-specific healing, threat multipliers, join probability, search intervals and group size.

| Definition | Role |
|---|---|
| [`inline int balance::hp(int base,int day)`](../../src/pacing.hpp#L14) | Increase HP by 5% compounded every three days, capped at 32 increases. |

**[`struct balance::Pacing`](../../src/pacing.hpp#L18)**

Daily multipliers, healing allowance, relief gates and long-running measurements.

**[`struct balance::Pacing::Stats`](../../src/pacing.hpp#L28)**

Counts decisions, movement, damage, effective healing, peak threat and elapsed states.

| Definition | Role |
|---|---|
| [`void balance::Pacing::morning(int day,int tier,int daylight)`](../../src/pacing.hpp#L36) | Scale first contact and ramp to the selected daylight length and reset daily budgets. |

## fauna.cpp

[Read the file](../../src/fauna.cpp)

| Definition | Role |
|---|---|
| [`V flat(V v)`](../../src/fauna.cpp#L17) | Project a vector to the horizontal plane. |
| [`V bearing(float a)`](../../src/fauna.cpp#L18) | Construct a unit heading from yaw. |
| [`bool ambush(int i)`](../../src/fauna.cpp#L19) | Classify species using longer waits and tighter patrol regions. |
| [`bool lunges(int i)`](../../src/fauna.cpp#L20) | Identify species that move into the strike. |
| [`float turn(float a,float dest,float max)`](../../src/fauna.cpp#L21) | Clamp angular travel along the shortest wrapped arc. |
| [`float height(int i)`](../../src/fauna.cpp#L24) | Estimate body height from each species’ length. |
| [`float Fauna::random()`](../../src/fauna.cpp#L33) | Draw a deterministic xorshift sample from the wildlife stream. |
| [`V Fauna::center(int i)const`](../../src/fauna.cpp#L37) | Move from feet to body center, compensating for hop and wall tilt. |
| [`float Fauna::size(int i)const`](../../src/fauna.cpp#L42) | Approximate body radius as 32% of authored length. |
| [`float Fauna::reach(int i)const`](../../src/fauna.cpp#L43) | Combine body length, player radius and species-specific strike extension. |
| [`void Fauna::start(int tier,uint32_t randomSeed)`](../../src/fauna.cpp#L70) | Choose a seeded roster for the requested difficulty. |
| [`void Fauna::spawn(int i)`](../../src/fauna.cpp#L77) | Initialize one slot at its authored home. |
| [`void Fauna::reset()`](../../src/fauna.cpp#L97) | Restore wildlife and shared state to their starting values. |
| [`void Fauna::morning(int daylight)`](../../src/fauna.cpp#L125) | Initialize daily pacing and prepare Survival navigation. |
| [`void Fauna::heal(int points,bool trait)`](../../src/fauna.cpp#L136) | Clamp restored HP, charge actual trait recovery and update telemetry. |
| [`void Fauna::updatePacing(int phase,float seconds)`](../../src/fauna.cpp#L147) | Advance phase-dependent threat parameters using the current time of day. |
| [`int Fauna::biteDamage(int i)const`](../../src/fauna.cpp#L157) | Scale the species’ contact damage with the active encounter multipliers. |
| [`void Fauna::dawn()`](../../src/fauna.cpp#L160) | Recover player HP, raise enemy maximums and restore defeated roster members. |
| [`void Fauna::onTravel()`](../../src/fauna.cpp#L178) | Clear stale contact and pursuit state after player relocation. |
| [`void Fauna::emit(int i,int kind,float gain)`](../../src/fauna.cpp#L189) | Send a species cue with position relative to the listener. |
| [`void Fauna::enter(int i,C::State state)`](../../src/fauna.cpp#L194) | Initialize state-specific delays, movement goals, attack locks and sounds. |
| [`bool Fauna::blocked(V a,V b)`](../../src/fauna.cpp#L258) | Check line of sight using the current intact triangle mask. |
| [`void Fauna::alarm(V source)`](../../src/fauna.cpp#L262) | Publish a brief noise at the weapon source. |
| [`Hit Fauna::trace(V origin,V dir,float limit)`](../../src/fauna.cpp#L267) | Compare three body spheres per live enemy with the closest intact room intersection. |
| [`void Fauna::blast(V p,float radius,int direct,int power,uint64_t volley)`](../../src/fauna.cpp#L286) | Resolve splash and direct hits, including volley credit, hurt state, kills and hit markers. |
| [`float Fauna::sightFactor(int light)const`](../../src/fauna.cpp#L337) | Apply lighting-dependent visual range. |
| [`float Fauna::hearingFactor(int light)const`](../../src/fauna.cpp#L342) | Apply complementary lighting-dependent acoustic range. |
| [`void Fauna::dispatch(V hint,int sender,int count,float radius)`](../../src/fauna.cpp#L351) | Allocate a local alert to eligible neighbors. |
| [`void Fauna::followScent(int i)`](../../src/fauna.cpp#L392) | Read recent scent samples subject to age, distance and obstruction tests. |
| [`void Fauna::sense(int i,int light)`](../../src/fauna.cpp#L411) | Combine facing, range, noise and visibility into personal evidence. |
| [`void Fauna::steer(int i,V target,float speed,float dt,bool commit)`](../../src/fauna.cpp#L462) | Steer toward a target with local collision and support checks. |
| [`void Fauna::strike(int i)`](../../src/fauna.cpp#L503) | Validate the committed attack and apply damage or species effects when it lands. |
| [`bool Fauna::crossRoom(int i,float dt)`](../../src/fauna.cpp#L528) | Advance the segmented long-distance flight patrol. |
| [`void Fauna::think(int i,float dt,int light)`](../../src/fauna.cpp#L571) | Run the actor state machine and species-specific tactical choices. |
| [`void Fauna::step(float dt,int light)`](../../src/fauna.cpp#L787) | Update the listener, global planning, actor time banks, decisions and encounter bookkeeping. |

## director.cpp

[Read the file](../../src/director.cpp)

| Definition | Role |
|---|---|
| [`V bearing(float angle)`](../../src/director.cpp#L9) | Convert a strategic angle into an XY direction. |
| [`V flat(V a)`](../../src/director.cpp#L10) | Ignore altitude when measuring planar heading. |
| [`bool fixedHunter(int i)`](../../src/director.cpp#L11) | Exclude web-bound or highly localized hunters from remote duty. |
| [`V quantize(V p,int tier)`](../../src/director.cpp#L12) | Round a player observation to a coarse difficulty-dependent sector. |
| [`void Fauna::release(int i,bool failed)`](../../src/director.cpp#L19) | End an assignment and distinguish a failed investigation from a pressure recall. |
| [`void Fauna::assess(float dt,int engaged,bool contact)`](../../src/director.cpp#L34) | Measure contact, smooth menace and govern withdrawal and re-entry thresholds. |
| [`void Fauna::broadcast(V area,int requested,bool sweep)`](../../src/director.cpp#L82) | Rank eligible remote responders and assign separate approaches to one approximate sector. |
| [`void Fauna::pressureWave(float dt,int engaged,bool contact)`](../../src/director.cpp#L170) | React to scheduled or prolonged quiet intervals and eligible vacant roster slots. |
| [`void Fauna::direct(float dt)`](../../src/director.cpp#L204) | Sample displacement, movement habits and trail timing to schedule reports. |
| [`void Fauna::stalled(int i)`](../../src/director.cpp#L256) | Escalate repeated lack of progress through replanning and eventual reassignment. |
| [`void Fauna::investigate(int i,float dt)`](../../src/director.cpp#L270) | Follow a clue with direct movement or route planning, checking real traversal and progress. |

## climb.hpp

[Read the file](../../src/climb.hpp)

| Definition | Role |
|---|---|
| [`inline constexpr bool wallCrawler(int i)`](../../src/climb.hpp#L6) | Identify species with extended wall reach. |
| [`inline constexpr bool spring(int i)`](../../src/climb.hpp#L10) | Select species whose fallback is a ballistic hop. |
| [`inline constexpr float climbLimit(int i)`](../../src/climb.hpp#L13) | Return the permitted support-height transition in metres. |

**[`struct Climb`](../../src/climb.hpp#L23)**

Timed traversal with at most 20 segments and a room revision for revalidation.

| Definition | Role |
|---|---|
| [`Climb::Climb()`](../../src/climb.hpp#L24) | Initialize an inactive traversal using member defaults. An explicit constructor keeps resets of nested point arrays compatible with GCC 13. |

## climb.cpp

[Read the file](../../src/climb.cpp)

| Definition | Role |
|---|---|
| [`V horizontal(V v)`](../../src/climb.cpp#L8) | Discard altitude when measuring horizontal reach. |
| [`bool supported(Motion& m,V& p)`](../../src/climb.cpp#L13) | Probe downward for a walkable normal and adjust the foot plant. |
| [`bool ramp(Motion& m,Climb& c,V lo,V hi)`](../../src/climb.cpp#L20) | Sample a supported slope and recursively refine segments that cut through convex edges. |
| [`bool wall(Motion& m,Climb& c,V lo,V hi)`](../../src/climb.cpp#L48) | Require a continuous near-vertical grip band before constructing a three-leg climb. |
| [`void launch(Climb& c,V lo,V hi,float lift)`](../../src/climb.cpp#L73) | Sample a parabolic hop over the line between supports. |
| [`bool clearPath(Motion& m,const Climb& c,int i)`](../../src/climb.cpp#L82) | Test clearance above each point and trace feet and both shoulders along each segment. |
| [`bool Fauna::beginClimb(int i,V dest)`](../../src/climb.cpp#L103) | Validate capability, rise and landing, then commit a ramp, climb or jump. |
| [`void Fauna::advanceClimb(int i,float dt)`](../../src/climb.cpp#L145) | Revalidate after geometry changes, interpolate the traversal and preserve the lip pose. |

## navigation.hpp

[Read the file](../../src/navigation.hpp)

**[`struct PathPlan`](../../src/navigation.hpp#L7)**

Investigation waypoints, destination, revision and recovery metadata for one hunter.

| Definition | Role |
|---|---|
| [`void PathPlan::clear()`](../../src/navigation.hpp#L15) | Drop the current route and progress state while retaining failure and avoidance history. |

**[`class Navigation`](../../src/navigation.hpp#L19)**

Wrap the private grid and expose clue-based routing independent of target acquisition.

| Definition | Role |
|---|---|
| [`bool Navigation::ready()const`](../../src/navigation.hpp#L26) | Report whether the baked grid has been initialized. |

## navgrid.hpp

[Read the file](../../src/navgrid.hpp)

| Definition | Role |
|---|---|
| [`inline constexpr int navgrid::index(int i,int j,int k)`](../../src/navgrid.hpp#L14) | Flatten XYZ indices with X varying fastest. |
| [`inline constexpr bool navgrid::valid(int i,int j,int k)`](../../src/navgrid.hpp#L15) | Reject out-of-range coordinates, including negative inputs. |
| [`inline constexpr int navgrid::x(int id)`](../../src/navgrid.hpp#L18) | Recover the X column from a flat ID. |
| [`inline constexpr int navgrid::y(int id)`](../../src/navgrid.hpp#L19) | Recover the Y row from a flat ID. |
| [`inline constexpr int navgrid::z(int id)`](../../src/navgrid.hpp#L20) | Recover the height layer from a flat ID. |
| [`inline constexpr V navgrid::center(int id)`](../../src/navgrid.hpp#L21) | Convert a cell to its world-space midpoint. |
| [`inline int navgrid::axis(float p,float start,int extent)`](../../src/navgrid.hpp#L26) | Map a coordinate to a half-open interval and correct face-rounding errors. |
| [`inline int navgrid::cell(V p)`](../../src/navgrid.hpp#L33) | Project a world point to a flat index or return −1. |

**[`struct navgrid::Record`](../../src/navgrid.hpp#L38)**

A 12-byte piece contribution with cell, flags and optional support height.

**[`struct navgrid::Header`](../../src/navgrid.hpp#L43)**

A 48-byte grid identity, dimensions, origin, room tag, count and checksum.

| Definition | Role |
|---|---|
| [`inline uint32_t navgrid::hash(uint32_t h,const void* ptr,size_t n)`](../../src/navgrid.hpp#L50) | Accumulate an FNV-style byte hash for compatibility checks. |
| [`inline uint32_t navgrid::roomTag(const Room& room)`](../../src/navgrid.hpp#L55) | Fingerprint shared piece layout and bounds across the offline and live readers. |
| [`inline uint32_t navgrid::checksum(const std::vector<Record>& records)`](../../src/navgrid.hpp#L66) | Hash the serialized contribution array. |
| [`inline std::vector<Record> navgrid::load(const Room& room,const char* path="assets/apartment.nav")`](../../src/navgrid.hpp#L69) | Validate header, file length, checksum, record ordering, indices and supported heights. |

## navigation.cpp

[Read the file](../../src/navigation.cpp)

| Definition | Role |
|---|---|
| [`int block(int id)`](../../src/navigation.cpp#L12) | Address the enclosing four-by-four-by-four block. |
| [`bool inside(int id)`](../../src/navigation.cpp#L13) | Restrict the search to the stepped apartment footprint and active height range. |
| [`uint64_t bit(int id)`](../../src/navigation.cpp#L19) | Select the occupancy bit for a layer. |

**[`struct Edge`](../../src/navigation.cpp#L20)**

A candidate vertex with accumulated cost and queue rank.

| Definition | Role |
|---|---|
| [`bool Edge::operator<(const Edge& b)const`](../../src/navigation.cpp#L22) | Prioritize lower rank, then larger accumulated cost, then smaller cell ID. |

**[`struct Navigation::Grid`](../../src/navigation.cpp#L30)**

Reverse piece mapping, per-column masks, support heights and reusable search storage.

| Definition | Role |
|---|---|
| [`explicit Navigation::Grid::Grid(const Room& room)`](../../src/navigation.cpp#L41) | Load contributions and build cell offsets, reverse mappings and occupancy masks. |
| [`void Navigation::Grid::update(int id)`](../../src/navigation.cpp#L54) | Recompute one cell from all surviving contributors and update coarse occupancy. |
| [`void Navigation::Grid::sync(const Room& room)`](../../src/navigation.cpp#L68) | Compare masks after a revision change and refresh cells affected by changed pieces. |
| [`bool Navigation::Grid::open(int id)const`](../../src/navigation.cpp#L78) | Accept only an interior unoccupied flight cell. |
| [`V Navigation::Grid::point(int id,bool air)const`](../../src/navigation.cpp#L81) | Return a flight midpoint or foot position just above a support. |
| [`bool Navigation::Grid::standing(int id)const`](../../src/navigation.cpp#L86) | Require a usable support and empty cell overhead. |
| [`int Navigation::Grid::snap(V p,bool air,bool start)const`](../../src/navigation.cpp#L89) | Locate a nearby legal start or destination using different air and ground projections. |
| [`bool Navigation::Grid::solve(V from,V goal,bool air,float climb,PathPlan& out,bool hops)`](../../src/navigation.cpp#L121) | Search the weighted graph under an expansion budget and reconstruct travel points. |
| [`Navigation::Navigation()`](../../src/navigation.cpp#L212) | Construct an initially unloaded planner. |
| [`Navigation::~Navigation()`](../../src/navigation.cpp#L213) | Release the private grid after its definition is complete. |
| [`void Navigation::prepare(const Room& room)`](../../src/navigation.cpp#L214) | Lazily load the production apartment grid and synchronize the live mask. |
| [`bool Navigation::plan(const Room& room,V from,V clue,bool fly,float climb,PathPlan& track,bool hops)`](../../src/navigation.cpp#L220) | Try a kitchen portal split when crossing zones, then a direct graph search. |
| [`bool Navigation::passable(const Room& room,V position)`](../../src/navigation.cpp#L238) | Test whether the world-space position maps to an open cell. |
