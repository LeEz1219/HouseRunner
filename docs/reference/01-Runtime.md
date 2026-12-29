# Runtime, input and sessions

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[main.cpp](#maincpp) · [win32_gl.cpp](#win32_glcpp) · [sdl.hpp](#sdlhpp) · [platform.hpp](#platformhpp) · [gpu.hpp](#gpuhpp) · [gpu.cpp](#gpucpp) · [settings.hpp](#settingshpp) · [settings.cpp](#settingscpp) · [world.hpp](#worldhpp) · [world.cpp](#worldcpp) · [game.hpp](#gamehpp) · [game.cpp](#gamecpp) · [input.cpp](#inputcpp) · [clock.hpp](#clockhpp) · [session.hpp](#sessionhpp) · [session.cpp](#sessioncpp) · [traits.cpp](#traitscpp) · [lab.cpp](#labcpp)

## main.cpp

[Read the file](../../src/main.cpp)

| Definition | Role |
|---|---|
| [`static double now()`](../../src/main.cpp#L24) | Read monotonic wall time for the frame loop and benchmark. |
| [`static void require(bool ok,string message)`](../../src/main.cpp#L27) | Turn a failed precondition into a startup or test exception. |

**[`struct Options`](../../src/main.cpp#L33)**

Extends saved preferences with ephemeral launch, capture, seed and diagnostic choices.

| Definition | Role |
|---|---|
| [`void Options::parse(int argc,char** argv)`](../../src/main.cpp#L42) | Consume arguments in order, validate ranges and enforce capture-only combinations. |
| [`void save(const string& name,int w,int h)`](../../src/main.cpp#L128) | Read RGBA pixels, discard alpha and reverse scanlines for binary PPM. |

**[`struct DisplayError`](../../src/main.cpp#L140)**

Separates display startup failures from later asset or simulation errors.

**[`struct Platform`](../../src/main.cpp#L141)**

Owns the SDL window, GL context and optional audio device.

| Definition | Role |
|---|---|
| [`void Platform::open(const Options& o,const GpuChoice& deviceChoice)`](../../src/main.cpp#L143) | Request the platform context, apply swap timing and verify the selected renderer. |
| [`void Platform::sound(Game& g)`](../../src/main.cpp#L173) | Install the stereo float callback against the live Game. Missing audio is recoverable. |
| [`Platform::~Platform()`](../../src/main.cpp#L185) | Close the callback before destroying the context, window and SDL. |
| [`static void tests(Game& g,UI& ui,int w,int h)`](../../src/main.cpp#L192) | Drive real input, read back images and invoke the integrated gameplay checks. |
| [`static bool run(const Options& o,const GpuChoice& deviceChoice)`](../../src/main.cpp#L232) | Construct state, pump events, simulate fixed steps, submit sound and paint until exit. |
| [`static void useAssetDirectory()`](../../src/main.cpp#L359) | Windows places asset lookups beside the executable using a wide path. |
| [`static void quote(std::wstring& line,const std::wstring& arg)`](../../src/main.cpp#L369) | Quote one Windows argument, preserving runs of backslashes before quotes. |
| [`static void reopen(GpuChoice& gpu,vector<char*> args)`](../../src/main.cpp#L382) | Relaunch with CreateProcessW and close the old process after successful startup. |
| [`static std::filesystem::path executablePath()`](../../src/main.cpp#L409) | Obtain and canonicalize the macOS executable path using the dynamic loader. |
| [`static void useAssetDirectory()`](../../src/main.cpp#L416) | Use bundle Resources when available, otherwise the executable’s directory on macOS. |
| [`static void reopen(GpuChoice& gpu,vector<char*> args)`](../../src/main.cpp#L422) | Replace the macOS process image after restoring driver preferences. |
| [`static void useAssetDirectory()`](../../src/main.cpp#L429) | Resolve the Linux executable through /proc/self/exe and switch to its directory. |
| [`static void reopen(GpuChoice& gpu,vector<char*> args)`](../../src/main.cpp#L438) | Restart Linux with execv to discard cached GL vendor and display state. |
| [`int main(int argc,char** argv)`](../../src/main.cpp#L448) | Dispatch headless trials early, overlay preferences and command flags, then handle startup errors. |

## win32_gl.cpp

[Read the file](../../src/win32_gl.cpp)

| Definition | Role |
|---|---|
| [`void missing(const char* name)`](../../src/win32_gl.cpp#L27) | Report an unavailable GL entry point and terminate before calling an invalid address. |
| [`void* resolve(const char* name)`](../../src/win32_gl.cpp#L37) | Resolve opengl32 exports or use SDL’s driver lookup, rejecting sentinel addresses. |

## sdl.hpp

[Read the file](../../src/sdl.hpp)

**[`struct Event`](../../src/sdl.hpp#L13)**

SDL event payload with keyboard, window, text, mouse motion, wheel and button variants.

**[`struct SoundSpec`](../../src/sdl.hpp#L26)**

Device format, callback and userdata shared with SDL.

| Definition | Role |
|---|---|
| [`inline constexpr bool Key::arrow(int k)`](../../src/sdl.hpp#L46) | Recognize the four arrow scancodes. |
| [`inline constexpr bool Key::confirm(int k)`](../../src/sdl.hpp#L47) | Accept Enter or Space. |
| [`inline constexpr int Key::across(int k)`](../../src/sdl.hpp#L49) | Turn the horizontal arrows into a signed step, or zero for any other key. |
| [`inline constexpr int Key::along(int k)`](../../src/sdl.hpp#L50) | Turn the vertical arrows into a signed step, or zero for any other key. |
| [`inline constexpr U Mouse::bit(int code)`](../../src/sdl.hpp#L55) | Convert a button code to its place in SDL’s held-button mask. |

## platform.hpp

[Read the file](../../src/platform.hpp)

Prototypes for the SDL2 and OpenGL functions, with the GL constants. It has no definitions of its own.

## gpu.hpp

[Read the file](../../src/gpu.hpp)

**[`class GpuChoice`](../../src/gpu.hpp#L9)**

Encapsulates adapter selection and the environment captured before driver startup.

| Definition | Role |
|---|---|
| [`bool GpuChoice::requestedNvidia() const`](../../src/gpu.hpp#L17) | Report whether selection actually requested NVIDIA, including automatic offload. |

## gpu.cpp

[Read the file](../../src/gpu.cpp)

| Definition | Role |
|---|---|
| [`string lower(string value)`](../../src/gpu.cpp#L21) | Normalize device names and CLI tokens for case-insensitive comparison. |
| [`string env(const char* name)`](../../src/gpu.cpp#L26) | Read an environment variable with an empty fallback. |
| [`void set(const char* key, const char* value)`](../../src/gpu.cpp#L30) | Write or unset a driver hint, reporting failures. |
| [`bool userOverride()`](../../src/gpu.cpp#L34) | Detect inherited software, Mesa, EGL or PRIME overrides before attempting automatic selection. |
| [`template<class Visitor> bool anyFile(const string& path, Visitor visit)`](../../src/gpu.cpp#L43) | Visit directory entries until a hardware probe succeeds. |
| [`bool hasNvidiaDriver(const string& root)`](../../src/gpu.cpp#L56) | Look for a bound driver or device node before requesting NVIDIA offload. |
| [`string field(const string& path)`](../../src/gpu.cpp#L68) | Read the first line of a short sysfs property. |
| [`string intelSlot(const string& root)`](../../src/gpu.cpp#L78) | Rank Intel display adapters and return a Mesa PCI identifier. |
| [`GpuChoice::GpuChoice(const std::string& filesystemRoot)`](../../src/gpu.cpp#L102) | Snapshot inherited variables. The optional filesystem root supports synthetic hardware tests. |
| [`const char* GpuChoice::label(int id)`](../../src/gpu.cpp#L111) | Resolve the human-facing adapter choice. |
| [`const char* GpuChoice::token(int id)`](../../src/gpu.cpp#L112) | Resolve the machine-facing adapter token. |
| [`int GpuChoice::parse(std::string value)`](../../src/gpu.cpp#L113) | Turn an option into an adapter ID, returning −1 for unknown values. |
| [`void GpuChoice::restore()`](../../src/gpu.cpp#L118) | Undo environment mutations and return to system selection. |
| [`void GpuChoice::select(int id)`](../../src/gpu.cpp#L129) | Validate the choice and apply supported adapter hints before opening the context. |
| [`bool GpuChoice::matches(const std::string& vendor, const std::string& renderer) const`](../../src/gpu.cpp#L157) | Check vendor and renderer strings against the explicit selection, including software fallbacks. |

## settings.hpp

[Read the file](../../src/settings.hpp)

**[`enum Action`](../../src/settings.hpp#L8)**

Stable action order for binding arrays and versioned profiles.

**[`struct ProfileValues`](../../src/settings.hpp#L18)**

Persistent settings, records and key assignments. A cycle is copied into each new session.

| Definition | Role |
|---|---|
| [`int& ProfileValues::slider(int i)`](../../src/settings.hpp#L24) | Expose a writable reference to sensitivity or one of three audio levels. |
| [`int ProfileValues::slider(int i)const`](../../src/settings.hpp#L25) | Read a slider value through a const profile. |
| [`void Settings::sessionOnly()`](../../src/settings.hpp#L52) | Keep launch options out of the profile by treating them as already saved. |

**[`struct Settings`](../../src/settings.hpp#L38)**

Extends the active preferences with the last successful profile snapshot and a flag for preserving rejected files.

| Definition | Role |
|---|---|
| [`bool Settings::pendingRecord(int tier)const`](../../src/settings.hpp#L53) | Check whether the active best is higher than the last saved value. |

## settings.cpp

[Read the file](../../src/settings.cpp)

**[`struct Binding`](../../src/settings.cpp#L27)**

Pair an action label with its factory scancode or mouse code.

| Definition | Role |
|---|---|
| [`bool bindable(int code)`](../../src/settings.cpp#L39) | Exclude reserved shortcuts and unavailable inputs. |
| [`bool valid(const Settings& s)`](../../src/settings.cpp#L48) | Verify the full profile including key uniqueness and the phase schedule. |
| [`std::wstring wide(const std::string& s)`](../../src/settings.cpp#L64) | Convert a UTF-8 path to UTF-16 before calling Windows file APIs. |
| [`std::string path()`](../../src/settings.cpp#L72) | Find the Windows profile under roaming AppData. |
| [`std::string path()`](../../src/settings.cpp#L84) | Use an absolute XDG configuration root or fall back to the user’s .config directory. |
| [`template<class State,class Field> bool visit(State& s,Field field,int version=configVersion)`](../../src/settings.cpp#L97) | Traverse the ordered schema for both serialization and version-specific decoding. |
| [`bool parse(std::string_view data,Settings& next)`](../../src/settings.cpp#L120) | Decode the ordered fields, migrate older versions and validate the candidate. |
| [`void salvage(std::string_view data,int (&records)[3])`](../../src/settings.cpp#L168) | Recover complete personal best values from a rejected profile. |
| [`DWORD move(const std::wstring& from,const std::wstring& to)`](../../src/settings.cpp#L187) | Retry a Windows file replacement on temporary sharing errors. |
| [`const char* actionName(int id)`](../../src/settings.cpp#L200) | Get a binding label with an invalid-index fallback. |
| [`std::string keyName(int code)`](../../src/settings.cpp#L204) | Shorten SDL key descriptions to fit HUD badges. |
| [`ProfileValues::ProfileValues()`](../../src/settings.cpp#L223) | Seed a new profile with valid controls. |
| [`void ProfileValues::defaults()`](../../src/settings.cpp#L224) | Restore factory keys while leaving graphics, audio and records alone. |
| [`int ProfileValues::action(int code) const`](../../src/settings.cpp#L228) | Scan for the action owning a physical code. |
| [`int ProfileValues::assign(int id,int code)`](../../src/settings.cpp#L233) | Reject a reserved input or swap occupied keys, reporting the displaced action. |
| [`bool Settings::load()`](../../src/settings.cpp#L242) | Parse a bounded file into a candidate, migrate earlier profile formats and commit on full validation. |
| [`bool Settings::saveChanges(int (&priorRecords)[3])`](../../src/settings.cpp#L272) | Merge local edits and the best time per tier over a newly read profile. |
| [`bool Settings::save()`](../../src/settings.cpp#L306) | Serialize a validated profile to temporary storage and replace the old file after writing. |

## world.hpp

[Read the file](../../src/world.hpp)

**[`struct Signal`](../../src/world.hpp#L14)**

One event the simulation reports, with an optional value or step length.

**[`enum Signal::Kind`](../../src/world.hpp#L15)**

Everything a presenter may want to show or play, from a step and a shot to a dawn and a defeat.

**[`struct World`](../../src/world.hpp#L41)**

The playable simulation: movement, wildlife, damage, run rules, combat controls and class traits over a borrowed room.

| Definition | Role |
|---|---|
| [`explicit World::World(Room& room)`](../../src/world.hpp#L42) | Wire movement and damage to one room and fauna to motion. |
| [`bool World::standardBody()const`](../../src/world.hpp#L59) | Check body size and hitbox against the 100% record preset. |
| [`bool World::activeTrait(int cls)const`](../../src/world.hpp#L96) | Check class membership and remaining effect time together. |
| [`virtual void World::on(const Signal&)`](../../src/world.hpp#L105) | Receive each signal as it happens. A bare world ignores them. |

## world.cpp

[Read the file](../../src/world.cpp)

| Definition | Role |
|---|---|
| [`bool World::equip(int who,int scale,int box,bool start)`](../../src/world.cpp#L3) | Check scale and collider clearance before committing the hero and body. |
| [`void World::start(bool live,int tier,uint32_t seed,const CycleSettings& clock)`](../../src/world.cpp#L19) | Seed distinct gameplay and scare streams, repair the room and place the player and wildlife. |
| [`void World::stop()`](../../src/world.cpp#L29) | End effects and the run, then restore the room and starting point. |
| [`void World::moveTo(int spot)`](../../src/world.cpp#L35) | Relocate the player and clear transient movement and ability state. |
| [`void World::survivalLight()`](../../src/world.cpp#L40) | Set the light and threat pacing from the clock and report a phase change. |
| [`void World::releaseControls()`](../../src/world.cpp#L48) | Forget held and queued jumps, hover and shots. |
| [`void World::jumpKey(bool down,unsigned now)`](../../src/world.cpp#L53) | Recognize a second press within 320 ms and retain two impulses batched in one frame. |
| [`void World::toggleGrip()`](../../src/world.cpp#L65) | Switch wall grip on foot and report it. |
| [`void World::primary(int button,bool down)`](../../src/world.cpp#L69) | Start, queue or release a primary that two buttons can hold. |
| [`void World::secondary()`](../../src/world.cpp#L80) | Fire the secondary or buffer a press made just before it recovers. |
| [`void World::qualify()`](../../src/world.cpp#L85) | Check record eligibility when a step or ability takes effect. |
| [`void World::checkReach()`](../../src/world.cpp#L88) | Count stranded rooftop ticks and end eligibility at ten seconds. |
| [`void World::impacts(int count,int serial)`](../../src/world.cpp#L99) | Report changed impact and break counters once. |
| [`void World::refreshOnKill(int before)`](../../src/world.cpp#L102) | Apply per-kill healing and reset weapons, trait recovery and thrust after a kill increase. |
| [`void World::attack(bool secondary)`](../../src/world.cpp#L108) | Break concealment, notify wildlife, cast, arm the cooldown and credit immediate kills. |
| [`void World::ultimate()`](../../src/world.cpp#L124) | Cast the hero ultimate, trigger the pose and credit kills after arming recovery. |
| [`void World::queuedAttacks()`](../../src/world.cpp#L138) | Start a held primary or fire a buffered secondary on the step its recovery ends. |
| [`bool World::step(float dt,float walk,float strafe,bool sprint)`](../../src/world.cpp#L143) | Advance one gameplay step in dependency order, including dawn, motion, damage, AI and defeat. |

## game.hpp

[Read the file](../../src/game.hpp)

| Definition | Role |
|---|---|
| [`inline U menuDelay(bool vsync,double elapsed)`](../../src/game.hpp#L23) | Give the milliseconds a menu frame may sleep, leaving pacing to the display when vsync is on. |

**[`struct Game`](../../src/game.hpp#L29)**

A `World` with a player in front of it: screens, picture, sound and saved preferences.

| Definition | Role |
|---|---|
| [`void Game::useTrait()`](../../src/game.hpp#L38) | Start the class trait, but only in play. |
| [`void Game::slide(int i,float x)`](../../src/game.hpp#L44) | Forward a slider drag to the open screen. |
| [`bool Game::pendingGpu()const`](../../src/game.hpp#L54) | Compare requested and running adapter IDs. |
| [`std::string Game::key(int a)const`](../../src/game.hpp#L59) | Resolve the current binding to a HUD label. |
| [`Screen& Game::screen()`](../../src/game.hpp#L115) | Look up the open page in the table of screens. |
| [`explicit Game::Game(Renderer& r)`](../../src/game.hpp#L118) | Simulate the renderer’s room and send wildlife sounds to the mixer. |
| [`void Game::popup(std::string s)`](../../src/game.hpp#L119) | Replace the transient message and restart its two-second countdown. |
| [`void Game::output(std::string s)`](../../src/game.hpp#L120) | Print a line in the developer console. |

**[`struct UI`](../../src/game.hpp#L135)**

Accumulates colored textured vertices and owns the interface atlas and stream.

**[`struct UI::Point`](../../src/game.hpp#L141)**

One UI vertex with logical position, texture selectors and packed color.

| Definition | Role |
|---|---|
| [`void UI::fill(float x,float y,Box b,U c)`](../../src/game.hpp#L151) | Paint the same rectangle that a control uses for its hit test. |

## game.cpp

[Read the file](../../src/game.cpp)

| Definition | Role |
|---|---|
| [`void Game::change(Page p)`](../../src/game.cpp#L5) | Leave the old screen, enter the new one, and centralize gesture resets, cursor capture and page cues. |
| [`void Game::travel(int i)`](../../src/game.cpp#L25) | Reposition in Exploration, or explain that Survival forbids it. |
| [`void Game::repair()`](../../src/game.cpp#L30) | Restore destructible geometry and population, then return to the current travel point. |
| [`void Game::light(int i)`](../../src/game.cpp#L36) | Select manual lighting or defer to Survival’s clock and phosphor control. |
| [`void Game::quality(int i)`](../../src/game.cpp#L44) | Apply the detail preset, invalidate history and persist preferences. |
| [`void Game::breach(V point,float radius)`](../../src/game.cpp#L48) | Light the edges of a new hole, keeping the last eight. |
| [`void Game::fire(float radius,bool stomp)`](../../src/game.cpp#L52) | Invoke a diagnostic blast or stomp, then update impact lighting and feedback. |
| [`void Game::tick(float dt,float walk,float strafe,bool sprint)`](../../src/game.cpp#L63) | Step the world while in play, then update the danger music and fade the impact light. |
| [`void Game::animate(float dt)`](../../src/game.cpp#L68) | Use rear clearance and vertical speed to construct the live pose and muzzle light. |
| [`void Game::applyTraitArt()`](../../src/game.cpp#L76) | Tint concealment and ghost forms and layer trait and ultimate actions onto the pose. |
| [`void Game::saveSettings()`](../../src/game.hpp#L67) | Mark preferences as changed and restart the half-second quiet period. |
| [`void Game::settleSettings(float dt)`](../../src/game.cpp#L87) | Flush changes in menus after a quiet period and retry failures every two seconds. |
| [`bool Game::flushSettings(bool quiet)`](../../src/game.cpp#L92) | Merge and write preferences, keep failures pending and reconcile the record badge. |
| [`bool Game::equip(int who,int scale,int box,bool start)`](../../src/game.cpp#L106) | Fit the hero in the world, then update its model, the preferences and the page. |
| [`void Game::choose(int index)`](../../src/game.cpp#L116) | Replace only the browser candidate and clear stale preview animation. |
| [`void Game::sampleHero(int action)`](../../src/game.cpp#L121) | Pair an audition action with its pose and flight presentation. |
| [`void Game::togglePreviewFlight()`](../../src/game.cpp#L129) | Switch flight preview and start or stop the matching sample. |
| [`void Game::posePreview(float dt)`](../../src/game.cpp#L134) | Build a synthetic grounded or airborne pose and layer authored edits. |
| [`void Game::apartment(float dt,int width,int height)`](../../src/game.cpp#L147) | Pose the hero, collect visible wildlife and render the room. |
| [`void Screen::scene(Game& g,float,int width,int height)`](../../src/game.cpp#L171) | Show the apartment standing still, the backdrop of any screen without its own. |
| [`void Game::paint(UI& ui,float dt,int width,int height)`](../../src/game.cpp#L172) | Render the open screen’s scene, age menu notices and draw the UI last. |
| [`void Game::command(string s)`](../../src/game.cpp#L178) | Parse console text, constrain numeric edits and guard Survival-only restrictions. |

## input.cpp

[Read the file](../../src/input.cpp)

| Definition | Role |
|---|---|
| [`void Game::resetGesture()`](../../src/input.cpp#L5) | Stop fallback aiming and release every held control. |
| [`void Game::relaunch()`](../../src/input.cpp#L7) | Request restart once a pending GPU choice is saved. |
| [`bool Game::held(int action,const B* keys,U mouse)const`](../../src/input.cpp#L12) | Poll held key or mouse state, including the unbound right-Shift sprint alias. |
| [`void Game::resizeDisplay(Window* win)`](../../src/input.cpp#L17) | Set internal resolution and fit the window to available desktop space. |
| [`void Game::video(Window* win,int option,int delta)`](../../src/input.cpp#L30) | Dispatch display changes and report rejected driver operations. |
| [`void Game::endSlide()`](../../src/input.cpp#L66) | Commit one settings write at the end of a drag. |
| [`bool Game::pointer(Window* win,int px,int py,float& x,float& y)const`](../../src/input.cpp#L72) | Convert window pixels to logical coordinates from the centre. |
| [`void Game::click(Window* win,float x,float y)`](../../src/input.cpp#L80) | End any slider drag and pass a logical click to the open screen. |
| [`bool Game::menuKey(int k)`](../../src/input.cpp#L81) | Handle Esc and backquote for the menu pages. |
| [`bool Game::hotkey(Window* win,int action)`](../../src/input.cpp#L87) | Run the bound actions shared by play and the pause menu. |
| [`void Game::input(Window* win,Event e)`](../../src/input.cpp#L105) | Compare resolved UI state around dispatch to select navigation and adjustment cues. |
| [`void Game::handleInput(Window* win,Event e)`](../../src/input.cpp#L120) | Decode SDL events, give the open screen first refusal, then pass it clicks and key presses. |

## clock.hpp

[Read the file](../../src/clock.hpp)

**[`struct CycleSettings`](../../src/clock.hpp#L6)**

Three phase lengths in seconds, with common bounds and step size.

| Definition | Role |
|---|---|
| [`constexpr int CycleSettings::total() const`](../../src/clock.hpp#L10) | Sum the full day in seconds. |
| [`constexpr bool CycleSettings::standard() const`](../../src/clock.hpp#L11) | Compare all three fields to the record-eligible preset. |
| [`constexpr bool CycleSettings::valid() const`](../../src/clock.hpp#L14) | Reject out-of-range and off-step durations. |

## session.hpp

[Read the file](../../src/session.hpp)

**[`struct Abilities`](../../src/session.hpp#L17)**

Weapon timers and the finite thrust tank, expressed in integer simulation units.

| Definition | Role |
|---|---|
| [`void Abilities::refresh()`](../../src/session.hpp#L24) | Reset weapon timers and restore full fuel. |
| [`void Abilities::tick()`](../../src/session.hpp#L25) | Decrement each nonzero recovery counter once. |
| [`bool Abilities::power(bool request,bool sprint,bool hover)`](../../src/session.hpp#L30) | Spend thrust fuel or recharge. A dry tank latches until completely full. |

**[`struct ScareTrack`](../../src/session.hpp#L42)**

Independent random stream, last three delays, active creature and countdown.

| Definition | Role |
|---|---|
| [`int ScareTrack::draw(int lo,int hi)`](../../src/session.hpp#L50) | Sample an inclusive integer range from the scare engine with a mapping that is identical on every platform. |
| [`void ScareTrack::schedule()`](../../src/session.hpp#L59) | Bound the new gap using the previous three so four span at most 299 seconds. |
| [`void ScareTrack::reset(uint32_t seed)`](../../src/session.hpp#L66) | Seed the generator and schedule the first appearance. |
| [`float ScareTrack::phase()const`](../../src/session.hpp#L69) | Normalize elapsed scare animation time. |
| [`bool ScareTrack::tick()`](../../src/session.hpp#L70) | Expire the active scare and report a new start when its delay reaches zero. |

**[`struct Session`](../../src/session.hpp#L78)**

Owns run mode, schedule, difficulty, total ticks, skills and scare state.

| Definition | Role |
|---|---|
| [`int Session::afternoonAt()const`](../../src/session.hpp#L90) | Convert the first phase length to ticks. |
| [`int Session::nightAt()const`](../../src/session.hpp#L91) | Convert the first two phase lengths to ticks. |
| [`int Session::dayTicks()const`](../../src/session.hpp#L92) | Compute ticks per complete cycle. |
| [`int Session::cycle()const`](../../src/session.hpp#L93) | Reduce total ticks to the offset since dawn. |
| [`int Session::phase()const`](../../src/session.hpp#L94) | Use half-open intervals to select Day, Afternoon or Night. |
| [`int Session::days()const`](../../src/session.hpp#L98) | Count complete cycles survived. |
| [`float Session::dusk()const`](../../src/session.hpp#L99) | Compute the daylight interpolation factor, saturating at the end of Day. |
| [`int Session::phaseTicksLeft()const`](../../src/session.hpp#L100) | Subtract the current offset from the next boundary. |
| [`int Session::remaining()const`](../../src/session.hpp#L104) | Round remaining seconds upward for the countdown. |
| [`float Session::remainingFraction()const`](../../src/session.hpp#L105) | Normalize the time left to the active phase length. |
| [`void Session::start(bool live,int tier,uint32_t seed,CycleSettings schedule={})`](../../src/session.hpp#L106) | Snapshot a valid schedule and reset timers, skills and the scare stream. |

## session.cpp

[Read the file](../../src/session.cpp)

| Definition | Role |
|---|---|
| [`void Game::beginRun(bool live,int tier,uint32_t seed)`](../../src/session.cpp#L4) | Start the world with the chosen clock, reset the presentation and enter play. |
| [`void Game::returnToTitle()`](../../src/session.cpp#L18) | Stop the world and clear temporary render lists before returning to the carousel. |
| [`void Game::on(const Signal& s)`](../../src/session.cpp#L26) | Turn each report from the simulation into sound, notices, light effects, records and page changes. |
| [`void Game::toggleNVG()`](../../src/session.cpp#L66) | Toggle phosphor, discard previous frames and save. |

## traits.cpp

[Read the file](../../src/traits.cpp)

| Definition | Role |
|---|---|
| [`void World::endTrait()`](../../src/traits.cpp#L5) | Clear player modifiers, completing a safe phase exit when needed. |
| [`void World::useTrait()`](../../src/traits.cpp#L12) | Apply the selected class’s shared effect and start its independent recovery clock. |
| [`void World::tickTrait()`](../../src/traits.cpp#L62) | Count down timers and apply ongoing speed, recharge and immunity rules. |

## lab.cpp

[Read the file](../../src/lab.cpp)

**[`struct Experiment`](../../src/lab.cpp#L20)**

Trial configuration including seed sequence, profile, schedule, hero and time cap.

| Definition | Role |
|---|---|
| [`int integer(const std::string& s,int low,int high)`](../../src/lab.cpp#L26) | Require a complete integer within an explicit range. |
| [`Experiment parseLab(int argc,char** argv)`](../../src/lab.cpp#L34) | Validate headless options and seed arithmetic and derive default test duration. |
| [`std::string trial(Room& room,const Experiment& a,int index)`](../../src/lab.cpp#L71) | Run a bot to death or timeout, check the health identity and serialize one CSV row. |
| [`int survivalLab(int argc,char** argv)`](../../src/lab.cpp#L111) | Load the room once and collect trials in index order so worker scheduling cannot reorder results. |
