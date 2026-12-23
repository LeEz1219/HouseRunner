# Heroes, rigs and animation

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[roster.hpp](#rosterhpp) · [rig.hpp](#righpp) · [beast.hpp](#beasthpp) · [beast.cpp](#beastcpp) · [mechs.cpp](#mechscpp) · [wilds.cpp](#wildscpp) · [arcane.cpp](#arcanecpp) · [forge.cpp](#forgecpp) · [visitors.cpp](#visitorscpp) · [flight.cpp](#flightcpp) · [insignia.hpp](#insigniahpp) · [insignia.cpp](#insigniacpp)

## roster.hpp

[Read the file](../../src/roster.hpp)

**[`struct CharacterInfo`](../../src/roster.hpp#L4)**

Hero identity, attack labels, accent, windup seconds, class membership and ultimate name.

**[`enum ClassIndex`](../../src/roster.hpp#L13)**

Eight stable indices used by behavior, presentation and audio.

**[`struct HeroClass`](../../src/roster.hpp#L15)**

A shared trait’s name, description, active duration and recovery duration.

| Definition | Role |
|---|---|
| [`inline constexpr int classSize(int cls)`](../../src/roster.hpp#L64) | Count roster members of one class at compile time. |
| [`inline constexpr int classMember(int cls,int at)`](../../src/roster.hpp#L67) | Resolve the class-relative row to the master roster index. |
| [`inline constexpr int classRow(int id)`](../../src/roster.hpp#L71) | Count earlier members to derive the displayed class-relative row. |

## rig.hpp

[Read the file](../../src/rig.hpp)

**[`struct Rig3`](../../src/rig.hpp#L7)**

Per-pose builder carrying animation envelopes, local basis, foot count and propulsion mount.

| Definition | Role |
|---|---|
| [`V Rig3::world(V a)const`](../../src/rig.hpp#L16) | Convert right, forward and up offsets from millimetres to metre vectors. |
| [`void Rig3::foot(V p)`](../../src/rig.hpp#L17) | Record up to six world-space contact points for projected shadows. |
| [`void Rig3::part(V p,V x,V y,V z,V color,float gloss,int profile)`](../../src/rig.hpp#L18) | Append one oriented instance, encoding the shape profile in the material channel. |
| [`void Rig3::oval(V center,V halfSize,V rgb,float gloss=.45f,int profile=0,float pitch=0,float yaw=0,float roll=0)`](../../src/rig.hpp#L21) | Rotate scaled basis vectors in pitch, roll and yaw order and skip negligible geometry. |
| [`void Rig3::rod(V a,V end,float width,float depth,V rgb,float gloss=.45f,int profile=0,V xAxis={1,0,0})`](../../src/rig.hpp#L31) | Span two endpoints with an oriented part, switching reference axes near parallelism. |

## beast.hpp

[Read the file](../../src/beast.hpp)

**[`struct Beast`](../../src/beast.hpp#L6)**

The generated hero instance stream, root transform, feet and animation state used by play and preview.

## beast.cpp

[Read the file](../../src/beast.cpp)

| Definition | Role |
|---|---|
| [`V vec(double x, double y, double z)`](../../src/beast.cpp#L13) | Narrow procedural double coordinates into the float vector stream. |
| [`double Clamp(double a, double lo, double hi)`](../../src/beast.cpp#L17) | Limit a double-valued pose parameter. |
| [`double Max(double a, double b)`](../../src/beast.cpp#L18) | Select the larger double-valued extent. |

**[`struct Rig`](../../src/beast.cpp#L22)**

Cindercrest’s dedicated pose builder includes a tail bend origin and radius.

| Definition | Role |
|---|---|
| [`V Rig::WorldVector(V local) const`](../../src/beast.cpp#L27) | Convert a local dimension to the current right, forward and up basis. |
| [`void Rig::Piece(V Center, V A, V B, V C, const V& Dye, double Finish, int Profile)`](../../src/beast.cpp#L31) | Apply the tail arc to center and axes, then append a packed material instance. |
| [`void Rig::Oval(V Center, double Width, double Depth, double Height, V Dye, double Finish = .48, double Pitch = 0., double Yaw = 0., int Profile = 0)`](../../src/beast.cpp#L59) | Construct an oriented ellipsoid from yaw, pitch and radii. |
| [`void Rig::Form(V A, V B, double Width, double Depth, V Dye, int Profile = 0, double Finish = .47, V Bow = vec(0., 1., 0.))`](../../src/beast.cpp#L67) | Build an elongated link between two anatomical endpoints. |
| [`void Rig::Pose(double Time, double Phase, double Run, double Leap, double Climb, double Air, double Speed, double Charge, double Attack, double Stomp, double Clearance, Rig3& Flight)`](../../src/beast.cpp#L83) | Pose the crested titan, including stomp transfer, jaw, tail and flight mount. |
| [`void Beast::update(Pose pose, float dt, float clearance, float verticalVelocity)`](../../src/beast.cpp#L374) | Derive common motion envelopes and axes, dispatch the rig and scale the final body. |

## mechs.cpp

[Read the file](../../src/mechs.cpp)

| Definition | Role |
|---|---|
| [`V p(float x,float y,float z)`](../../src/mechs.cpp#L9) | Construct a local float point for mechanical parts. |
| [`float wave(float k)`](../../src/mechs.cpp#L10) | Map normalized progress to a half-sine envelope. |
| [`float pulse(const Rig3& r)`](../../src/mechs.cpp#L11) | Combine idle, charge and action intensity into emitter brightness. |
| [`void pivot(Rig3& r,V a,V axis,float size,V rim)`](../../src/mechs.cpp#L16) | Stack a joint housing, rim and bearing on the supplied hinge axis. |
| [`void relay(Rig3& r)`](../../src/mechs.cpp#L22) | Animate Relay’s rails through burst recoil, scatter opening and thrust. |
| [`void kestrel(Rig3& r)`](../../src/mechs.cpp#L131) | Build Kestrel’s mask, weapon and articulated hunting stance. |
| [`void quarry(Rig3& r)`](../../src/mechs.cpp#L243) | Pose Quarry’s excavation arms, rotating drill teeth and heavy chassis. |
| [`void mechs(Rig3& r,int model)`](../../src/mechs.cpp#L361) | Route model IDs 1, 3 and 5 to their mechanical builders. |

## wilds.cpp

[Read the file](../../src/wilds.cpp)

| Definition | Role |
|---|---|
| [`constexpr V p(double x,double y,double z)`](../../src/wilds.cpp#L7) | Express local points and palette constants as float triples. |

**[`struct Frame`](../../src/wilds.cpp#L10)**

Parent head attachments to one pitch and yaw frame.

| Definition | Role |
|---|---|
| [`V Frame::operator()(float x,float y,float z) const`](../../src/wilds.cpp#L13) | Rotate a child offset with the parent and add its origin. |
| [`float positive(float x)`](../../src/wilds.cpp#L17) | Keep the positive half of a movement cycle. |
| [`float square(float x)`](../../src/wilds.cpp#L18) | Square a pose weight. |
| [`void mireglass(Rig3& g)`](../../src/wilds.cpp#L22) | Animate Mireglass’s diagonal support gait separately from the cutting forelimbs. |
| [`void solwing(Rig3& g)`](../../src/wilds.cpp#L165) | Pose Solwing’s wings, drake head and opening fire-lit jaw. |
| [`void wilds(Rig3& r,int model)`](../../src/wilds.cpp#L292) | Select the mantis or sunfire drake rig. |

## arcane.cpp

[Read the file](../../src/arcane.cpp)

| Definition | Role |
|---|---|
| [`constexpr V p(double x, double y, double z)`](../../src/arcane.cpp#L5) | Convert local dimension and color literals to float triples. |
| [`float pos(float x)`](../../src/arcane.cpp#L10) | Clip a signed animation factor at zero. |
| [`float sq(float x)`](../../src/arcane.cpp#L11) | Shape an envelope by squaring. |
| [`void bell(Rig3& r,V top,float s,float angle,float pulse)`](../../src/arcane.cpp#L15) | Animate a bell lip and a clapper with distinct swing amplitudes. |
| [`void vesper(Rig3& r)`](../../src/arcane.cpp#L25) | Build Vesper’s hovering cowl, movable face and casting accessories. |
| [`void barnacle(Rig3& r,V base,V normal,float size)`](../../src/arcane.cpp#L135) | Add a reef-shell ornament to Tidelock’s armor. |
| [`void tidelock(Rig3& r)`](../../src/arcane.cpp#L141) | Pose the reef guardian’s shell, walking limbs and pincer strike. |
| [`void wing(Rig3& r,V joint,float s,bool upper,float stroke,float bank,float pulse)`](../../src/arcane.cpp#L248) | Build one articulated moth wing from its attachment frame. |
| [`void volta(Rig3& r)`](../../src/arcane.cpp#L288) | Animate Volta’s wing motion, luminous accents and six leg chains. |
| [`void arcane(Rig3& r,int model)`](../../src/arcane.cpp#L377) | Select Vesper, Tidelock or Volta. |

## forge.cpp

[Read the file](../../src/forge.cpp)

| Definition | Role |
|---|---|
| [`V v(float x,float y,float z)`](../../src/forge.cpp#L11) | Construct local points and dimensions. |
| [`V circle(float a)`](../../src/forge.cpp#L12) | Sample a unit XY circle. |
| [`float snap(float f)`](../../src/forge.cpp#L13) | Ease a normalized movement toward its endpoint with a quadratic. |
| [`float wave(float f)`](../../src/forge.cpp#L14) | Generate a half-sine action pulse. |
| [`float power(const Rig3& r)`](../../src/forge.cpp#L15) | Combine the rig clock, charge and attack envelopes into a luminous finish. |
| [`float thrust(const Rig3& r)`](../../src/forge.cpp#L16) | Reduce propulsion amplitude during hover. |
| [`void jet(Rig3& r,V p,V dir,float radius,V heat,float impulse)`](../../src/forge.cpp#L20) | Build a nozzle with nested retracting exhaust tongues. |
| [`void lens(Rig3& r,V p,float radius,V iris,float shut=0)`](../../src/forge.cpp#L29) | Place an iris, pupil and highlight with a variable lid height. |
| [`void bearing(Rig3& r,V p,float s,float radius,V paint)`](../../src/forge.cpp#L36) | Assemble a mirrored hub and inset axle. |
| [`void wheelBot(Rig3& r)`](../../src/forge.cpp#L42) | Pose Axle’s wheel, hub weapon and moving chassis. |
| [`void magnetic(Rig3& r)`](../../src/forge.cpp#L97) | Construct Flux’s magnetic drone arms and rail assembly. |
| [`void surgeon(Rig3& r)`](../../src/forge.cpp#L141) | Animate Suture’s surgical automaton and precision tools. |
| [`void pinion(Rig3& r,V root,float s,float span,float angle,float extend,V feather,V edge,V tips)`](../../src/forge.cpp#L206) | Lay out the feather span and tips of one articulated wing. |
| [`void phoenix(Rig3& r)`](../../src/forge.cpp#L227) | Pose Ashplume’s phoenix body with fanned feathers. |
| [`void hound(Rig3& r)`](../../src/forge.cpp#L278) | Coordinate Trice’s three heads and quadruped gait. |
| [`void pegasus(Rig3& r)`](../../src/forge.cpp#L347) | Build Zephyr’s horse gait and wing motion. |
| [`void tank(Rig3& r)`](../../src/forge.cpp#L402) | Animate Bastion’s tracks, turret and siege weapon. |
| [`void rotor(Rig3& r,V hub,V axis,float radius,float spin,int count,V tips)`](../../src/forge.cpp#L472) | Arrange rotating blades around a caller-supplied axis. |
| [`void hovercraft(Rig3& r)`](../../src/forge.cpp#L486) | Pose Skimmer’s hovercraft, propulsion and missile hardware. |
| [`void tiltrotor(Rig3& r)`](../../src/forge.cpp#L532) | Build Osprey’s moving nacelles, rotors and weapon mounts. |
| [`void squid(Rig3& r)`](../../src/forge.cpp#L587) | Pose Orryx’s mantle and articulated tentacles. |
| [`void nautilus(Rig3& r)`](../../src/forge.cpp#L642) | Generate Helix’s curled shell and moving appendages. |
| [`void oracle(Rig3& r)`](../../src/forge.cpp#L698) | Animate Argus’s eye array and surrounding limbs. |
| [`void forgeHero(Rig3& r,int id)`](../../src/forge.cpp#L745) | Dispatch Axle and roster entries 10 through 20 by stable model ID. |

## visitors.cpp

[Read the file](../../src/visitors.cpp)

| Definition | Role |
|---|---|
| [`constexpr V p(double x,double y,double z)`](../../src/visitors.cpp#L7) | Build local float triples from model coordinates. |
| [`float sq(float x)`](../../src/visitors.cpp#L12) | Square a gait or action weight. |
| [`float pos(float x)`](../../src/visitors.cpp#L13) | Retain the positive part of an envelope. |

**[`struct Frame`](../../src/visitors.cpp#L14)**

A shared local attachment origin, pitch and yaw.

| Definition | Role |
|---|---|
| [`V Frame::operator()(float x,float y,float z)const`](../../src/visitors.cpp#L17) | Rotate a child point and translate it to the attachment. |
| [`V polar(float angle)`](../../src/visitors.cpp#L21) | Convert a planar angle to a unit radial offset. |
| [`void bead(Rig3& r,V a,float size,V c,float gloss=.3f)`](../../src/visitors.cpp#L22) | Append a spherical detail with configurable gloss. |
| [`void quills(Rig3& r)`](../../src/visitors.cpp#L27) | Animate Spindle’s luminous plates as flight vanes. |
| [`void manta(Rig3& r)`](../../src/visitors.cpp#L91) | Pose Auralis’s manta wings and tail. |
| [`void prism(Rig3& r)`](../../src/visitors.cpp#L142) | Build Prism’s crystalline three-legged stance and beam pose. |
| [`void riftjaw(Rig3& r)`](../../src/visitors.cpp#L189) | Coordinate Riftjaw’s segmented wyrm and jaws. |
| [`void shroud(Rig3& r,V waist,V outer,V inner,V hem,float radius,int count)`](../../src/visitors.cpp#L244) | Arrange trailing fabric segments around a ghost’s waist. |
| [`void flame(Rig3& r,V base,float s,V c,float phase)`](../../src/visitors.cpp#L258) | Generate five flickering elements around a flame base. |
| [`void reaper(Rig3& r)`](../../src/visitors.cpp#L268) | Pose Pall’s hooded silhouette and sweeping weapon. |
| [`void lantern(Rig3& r)`](../../src/visitors.cpp#L315) | Animate Lucerna’s spirit and lantern rig. |
| [`void hollow(Rig3& r)`](../../src/visitors.cpp#L358) | Build Hollow’s headless armor, shield and lance. |
| [`void jinx(Rig3& r)`](../../src/visitors.cpp#L416) | Pose Jinx’s jester costume and attack motion. |
| [`void petFlight(Rig3& r,V back,int id)`](../../src/visitors.cpp#L473) | Attach flight equipment to the shared pet body. |
| [`void pet(Rig3& r,int id)`](../../src/visitors.cpp#L520) | Specialize one quadruped rig for Biscuit, Domino, Taiga and Mochi. |
| [`void visitorHero(Rig3& r,int id)`](../../src/visitors.cpp#L639) | Map IDs 21 through 32 to alien, ghost and pet builders. |

## flight.cpp

[Read the file](../../src/flight.cpp)

| Definition | Role |
|---|---|
| [`V p(float x,float y,float z)`](../../src/flight.cpp#L7) | Construct a local propulsion offset. |
| [`float fract(float x)`](../../src/flight.cpp#L8) | Extract the fractional part for looping spark travel. |
| [`void plume(Rig3& r,V start,V axis,float width,float reach,V color,float side)`](../../src/flight.cpp#L12) | Build two animated exhaust tongues, a hot center and moving sparks. |
| [`void dorsal(Rig3& r)`](../../src/flight.cpp#L36) | Deploy Cindercrest’s hinged dorsal fans. |
| [`void twinJet(Rig3& r)`](../../src/flight.cpp#L66) | Mount paired jets on Relay’s torso. |
| [`void tiltFans(Rig3& r)`](../../src/flight.cpp#L96) | Animate Quarry’s tilting fan lift. |
| [`void seal(Rig3& r)`](../../src/flight.cpp#L132) | Attach Vesper’s spectral lift effect. |
| [`void siphons(Rig3& r)`](../../src/flight.cpp#L161) | Create Tidelock’s water propulsion assemblies. |
| [`void propulsion(Rig3& r,int model)`](../../src/flight.cpp#L195) | Add the selected flight hardware and ease its size around the mount without changing physics. |

## insignia.hpp

[Read the file](../../src/insignia.hpp)

Declares the bank reader and the pose-layer entry point. Implementations and internal formats follow below.

## insignia.cpp

[Read the file](../../src/insignia.cpp)

**[`struct Edit`](../../src/insignia.cpp#L11)**

A persistent part override with profile guard, offset, scale and optional tint.

**[`struct Delta`](../../src/insignia.cpp#L15)**

One relative translation and multiplicative scale key.

**[`struct Gesture`](../../src/insignia.cpp#L16)**

A fixed-length action track targeting a part and profile pair.

**[`struct Motif`](../../src/insignia.cpp#L20)**

All persistent edits, ornament samples and action tracks for one hero.

| Definition | Role |
|---|---|
| [`void check(bool ok)`](../../src/insignia.cpp#L29) | Reject malformed or incompatible workshop data with a re-export hint. |
| [`bool bounded(V v,float limit)`](../../src/insignia.cpp#L32) | Enforce component magnitude limits on imported vectors. |
| [`bool color(V v)`](../../src/insignia.cpp#L35) | Check nonnegative color bounds. |
| [`bool axis(V v)`](../../src/insignia.cpp#L36) | Reject extreme and near-zero basis vectors. |
| [`void Insignia::load(const char* path)`](../../src/insignia.cpp#L39) | Validate the bank against the roster, parse optional tagged sections and commit the completed bank. |
| [`void Insignia::apply(Beast& hero,float age,float ultimateAge)`](../../src/insignia.cpp#L92) | Apply persistent edits, one-shot ultimate, looping gesture and interpolated ornaments in order. |
