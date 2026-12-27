# Wildlife, Director and navigation

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[fauna.hpp](#faunahpp) · [pacing.hpp](#pacinghpp) · [fauna.cpp](#faunacpp) · [director.cpp](#directorcpp) · [climb.hpp](#climbhpp) · [climb.cpp](#climbcpp) · [navigation.hpp](#navigationhpp) · [navgrid.hpp](#navgridhpp) · [navigation.cpp](#navigationcpp)

## fauna.hpp

[Read the file](../../src/fauna.hpp)

**[`struct Species`](../../src/fauna.hpp#L11)**

Immutable species parameters, attack descriptions, sensory ranges, home and timings indexed with art and sound.

| Definition | Role |
|---|---|
| [`inline bool airborne(int i)`](../../src/fauna.hpp#L101) | Classify the two contiguous groups of flyers. |

**[`struct Critter`](../../src/fauna.hpp#L103)**

One runtime slot per species, including perception, animation, tactics, path, climb and hit memory.

**[`enum Critter::State`](../../src/fauna.hpp#L104)**

The ten discrete behavior states used by decision logic and diagnostics.

**[`struct Critter::Contact`](../../src/fauna.hpp#L131)**

Record applied power for one volley in a 16-entry circular history.

**[`struct Fauna`](../../src/fauna.hpp#L135)**

Owns all actors, player health, perception and pacing state, the route planner and optional sound output.

| Definition | Role |
|---|---|
| [`static constexpr int Fauna::tierHP(int tier)`](../../src/fauna.hpp#L143) | Compute starting enemy health as 120 + 40 per zero-based tier. |
| [`static constexpr int Fauna::tierCount(int tier)`](../../src/fauna.hpp#L144) | Compute starting population as 10 + 15 per tier. |

**[`struct Fauna::Director`](../../src/fauna.hpp#L156)**

Shared movement estimates, hint and scent history, encounter pressure and assignment limits.

**[`struct Fauna::Director::Trail`](../../src/fauna.hpp#L157)**

A location and timestamp in the Director’s 28-entry trail.

| Definition | Role |
|---|---|
| [`explicit Fauna::Fauna(Motion& motion)`](../../src/fauna.hpp#L172) | Attach movement and initialize population state. |
| [`bool Fauna::follows(V at)`](../../src/fauna.hpp#L187) | Require a complete roof approach and a clear final sight line. |
| [`void Fauna::spawn(int i)`](../../src/fauna.hpp#L198) | Resolve a nest for routine population resets. |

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
| [`V flat(V v)`](../../src/fauna.cpp#L16) | Project a vector to the horizontal plane. |
| [`V bearing(float a)`](../../src/fauna.cpp#L17) | Construct a unit heading from yaw. |
| [`bool ambush(int i)`](../../src/fauna.cpp#L18) | Classify species using longer waits and tighter patrol regions. |
| [`bool lunges(int i)`](../../src/fauna.cpp#L19) | Identify species that move into the strike. |
| [`float turn(float a,float dest,float max)`](../../src/fauna.cpp#L20) | Clamp angular travel along the shortest wrapped arc. |
| [`float height(int i)`](../../src/fauna.cpp#L23) | Estimate body height from each species’ length. |
| [`float Fauna::random()`](../../src/fauna.cpp#L32) | Draw a deterministic xorshift sample from the wildlife stream. |
| [`V Fauna::center(int i)const`](../../src/fauna.cpp#L36) | Move from feet to body center, compensating for hop and wall tilt. |
| [`float Fauna::size(int i)const`](../../src/fauna.cpp#L41) | Approximate body radius as 32% of authored length. |
| [`float Fauna::reach(int i)const`](../../src/fauna.cpp#L42) | Combine body length, player radius and species-specific strike extension. |
| [`void Fauna::start(int tier,uint32_t randomSeed)`](../../src/fauna.cpp#L69) | Choose a seeded roster for the requested difficulty. |
| [`V Fauna::nest(int i)`](../../src/fauna.cpp#L76) | Find the current support under the authored nest. |
| [`bool Fauna::secluded(int i,V at)`](../../src/fauna.cpp#L85) | Check distance and visibility of the feet and body before a wave refill. |
| [`bool Fauna::refill(int i)`](../../src/fauna.cpp#L108) | Return one defeated animal to its nest once the delay is over and the nest is out of sight. |
| [`void Fauna::returnFallen()`](../../src/fauna.cpp#L116) | Retry the animals still waiting to return after dawn, ten times a second. |
| [`void Fauna::spawn(int i,V at)`](../../src/fauna.cpp#L95) | Initialize the slot at the resolved location. |
| [`void Fauna::reset()`](../../src/fauna.cpp#L122) | Restore wildlife and shared state to their starting values. |
| [`void Fauna::morning(int daylight)`](../../src/fauna.cpp#L150) | Initialize daily pacing and prepare Survival navigation. |
| [`void Fauna::heal(int points,bool trait)`](../../src/fauna.cpp#L161) | Clamp restored HP, charge actual trait recovery and update telemetry. |
| [`void Fauna::updatePacing(int phase,float seconds)`](../../src/fauna.cpp#L172) | Advance phase-dependent threat parameters using the current time of day. |
| [`int Fauna::biteDamage(int i)const`](../../src/fauna.cpp#L182) | Scale the species’ contact damage with the active encounter multipliers. |
| [`void Fauna::dawn()`](../../src/fauna.cpp#L185) | Recover player HP, raise enemy maximums and restore defeated roster members. |
| [`void Fauna::onTravel()`](../../src/fauna.cpp#L203) | Clear stale contact and pursuit state after player relocation. |
| [`void Fauna::emit(int i,int kind,float gain)`](../../src/fauna.cpp#L214) | Send a species cue with position relative to the listener. |
| [`void Fauna::enter(int i,C::State state)`](../../src/fauna.cpp#L219) | Initialize state-specific delays, movement goals, attack locks and sounds. |
| [`bool Fauna::blocked(V a,V b)`](../../src/fauna.cpp#L283) | Check line of sight using the current intact triangle mask. |
| [`void Fauna::alarm(V source)`](../../src/fauna.cpp#L287) | Publish a brief noise at the weapon source. |
| [`Hit Fauna::trace(V origin,V dir,float limit)`](../../src/fauna.cpp#L292) | Compare three body spheres per live enemy with the closest intact room intersection. |
| [`void Fauna::blast(V p,float radius,int direct,int power,uint64_t volley)`](../../src/fauna.cpp#L311) | Resolve splash and direct hits, including volley credit, hurt state, kills and hit markers. |
| [`float Fauna::sightFactor(int light)const`](../../src/fauna.cpp#L365) | Apply lighting-dependent visual range. |
| [`float Fauna::hearingFactor(int light)const`](../../src/fauna.cpp#L370) | Apply complementary lighting-dependent acoustic range. |
| [`void Fauna::dispatch(V hint,int sender,int count,float radius)`](../../src/fauna.cpp#L379) | Allocate a local alert to eligible neighbors. |
| [`void Fauna::followScent(int i)`](../../src/fauna.cpp#L420) | Read recent scent samples subject to age, distance and obstruction tests. |
| [`void Fauna::sense(int i,int light)`](../../src/fauna.cpp#L439) | Combine facing, range, noise and visibility into personal evidence. |
| [`void Fauna::steer(int i,V target,float speed,float dt,bool commit)`](../../src/fauna.cpp#L493) | Steer toward a target with local collision and support checks. |
| [`void Fauna::strike(int i)`](../../src/fauna.cpp#L534) | Validate the committed attack and apply damage or species effects when it lands. |
| [`bool Fauna::crossRoom(int i,float dt)`](../../src/fauna.cpp#L559) | Advance the segmented long-distance flight patrol. |
| [`void Fauna::think(int i,float dt,int light)`](../../src/fauna.cpp#L602) | Run the actor state machine and species-specific tactical choices. |
| [`void Fauna::step(float dt,int light)`](../../src/fauna.cpp#L819) | Update the listener, global planning, actor time banks, decisions and encounter bookkeeping. |

## director.cpp

[Read the file](../../src/director.cpp)

| Definition | Role |
|---|---|
| [`V bearing(float angle)`](../../src/director.cpp#L10) | Convert a strategic angle into an XY direction. |
| [`V flat(V a)`](../../src/director.cpp#L11) | Ignore altitude when measuring planar heading. |
| [`bool fixedHunter(int i)`](../../src/director.cpp#L12) | Exclude web-bound or highly localized hunters from remote duty. |
| [`V quantize(V p,int tier)`](../../src/director.cpp#L13) | Round a player observation to a coarse difficulty-dependent sector. |
| [`void Fauna::release(int i,bool failed)`](../../src/director.cpp#L20) | End an assignment and distinguish a failed investigation from a pressure recall. |
| [`void Fauna::assess(float dt,int engaged,bool contact)`](../../src/director.cpp#L35) | Measure contact, smooth menace and govern withdrawal and re-entry thresholds. |
| [`void Fauna::broadcast(V area,int requested,bool sweep)`](../../src/director.cpp#L83) | Rank eligible remote responders and assign separate approaches to one approximate sector. |
| [`void Fauna::pressureWave(float dt,int engaged,bool contact)`](../../src/director.cpp#L172) | React to scheduled or prolonged quiet intervals and eligible vacant roster slots. |
| [`void Fauna::direct(float dt)`](../../src/director.cpp#L200) | Sample displacement, movement habits and trail timing to schedule reports. |
| [`void Fauna::stalled(int i)`](../../src/director.cpp#L252) | Escalate repeated lack of progress through replanning and eventual reassignment. |
| [`bool Fauna::pursue(int i,float gap,float dt)`](../../src/director.cpp#L271) | Detect stalled chases, try a route and hand off a blocked target. |
| [`void Fauna::investigate(int i,float dt)`](../../src/director.cpp#L294) | Follow a clue with direct movement or route planning, checking real traversal and progress. |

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
| [`bool Navigation::ready()const`](../../src/navigation.hpp#L27) | Report whether the baked grid has been initialized. |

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
| [`int block(int id)`](../../src/navigation.cpp#L19) | Address the enclosing four-by-four-by-four block. |
| [`bool inside(int id)`](../../src/navigation.cpp#L20) | Restrict the search to the stepped apartment footprint and active height range. |
| [`uint64_t bit(int id)`](../../src/navigation.cpp#L25) | Select the occupancy bit for a layer. |

**[`struct Edge`](../../src/navigation.cpp#L26)**

A candidate vertex with accumulated cost and queue rank.

| Definition | Role |
|---|---|
| [`bool Edge::operator<(const Edge& b)const`](../../src/navigation.cpp#L28) | Prioritize lower rank, then larger accumulated cost, then smaller cell ID. |

**[`struct Navigation::Grid`](../../src/navigation.cpp#L36)**

Reverse piece mapping, per-column masks, support heights and reusable search storage.

| Definition | Role |
|---|---|
| [`explicit Navigation::Grid::Grid(const Room& room)`](../../src/navigation.cpp#L47) | Load contributions and build cell offsets, reverse mappings and occupancy masks. |
| [`void Navigation::Grid::update(int id)`](../../src/navigation.cpp#L61) | Recompute one cell from all surviving contributors and update coarse occupancy. |
| [`void Navigation::Grid::sync(const Room& room)`](../../src/navigation.cpp#L75) | Compare masks after a revision change and refresh cells affected by changed pieces. |
| [`void Navigation::Grid::findBreaches()`](../../src/navigation.cpp#L86) | Index clear vertical columns through the roof at load and after edits. |
| [`bool Navigation::Grid::open(int id)const`](../../src/navigation.cpp#L90) | Accept only an interior unoccupied flight cell. |
| [`V Navigation::Grid::point(int id,bool air)const`](../../src/navigation.cpp#L93) | Return a flight midpoint or foot position just above a support. |
| [`bool Navigation::Grid::standing(int id)const`](../../src/navigation.cpp#L98) | Require a usable support and empty cell overhead. |
| [`int Navigation::Grid::snap(V p,bool air,bool start,int top)const`](../../src/navigation.cpp#L101) | Locate a nearby legal start or destination using different air and ground projections. |
| [`bool Navigation::Grid::solve(V from,V goal,bool air,float climb,PathPlan& out,bool hops)`](../../src/navigation.cpp#L133) | Search the weighted graph under an expansion budget and reconstruct travel points. |
| [`Navigation::Navigation()`](../../src/navigation.cpp#L227) | Construct an initially unloaded planner. |
| [`Navigation::~Navigation()`](../../src/navigation.cpp#L228) | Release the private grid after its definition is complete. |
| [`void Navigation::prepare(const Room& room)`](../../src/navigation.cpp#L229) | Lazily load the production apartment grid and synchronize the live mask. |
| [`bool Navigation::plan(const Room& room,V from,V clue,bool fly,float climb,PathPlan& track,bool hops)`](../../src/navigation.cpp#L235) | Choose a roof crossing, kitchen doorway or ordinary grid route. |
| [`bool Navigation::cross(const Room& room,V from,V clue,float climb,PathPlan& track)`](../../src/navigation.cpp#L257) | Try up to three distinct openings and connect the indoor and outdoor flight legs. |
| [`bool Navigation::overhead(const Room& room,V at)`](../../src/navigation.cpp#L284) | Decide whether a reported sector can be investigated from above the slab. |
| [`bool Navigation::follows(const Room& room,V at,V* approach)`](../../src/navigation.cpp#L296) | Check for a complete route to a nearby roof cell and return the endpoint. |
| [`bool Navigation::passable(const Room& room,V position)`](../../src/navigation.cpp#L312) | Test whether the world-space position maps to an open cell. |
