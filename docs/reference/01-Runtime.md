# Runtime, input and sessions

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[main.cpp](#maincpp) · [win32_gl.cpp](#win32_glcpp) · [platform.hpp](#platformhpp) · [gpu.hpp](#gpuhpp) · [gpu.cpp](#gpucpp) · [settings.hpp](#settingshpp) · [settings.cpp](#settingscpp) · [game.hpp](#gamehpp) · [game.cpp](#gamecpp) · [input.cpp](#inputcpp) · [clock.hpp](#clockhpp) · [session.hpp](#sessionhpp) · [session.cpp](#sessioncpp) · [traits.cpp](#traitscpp) · [lab.cpp](#labcpp)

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
| [`void Options::parse(int argc,char** argv)`](../../src/main.cpp#L41) | Consume arguments in order, validate ranges and enforce capture-only combinations. |
| [`void save(const string& name,int w,int h)`](../../src/main.cpp#L127) | Read RGBA pixels, discard alpha and reverse scanlines for binary PPM. |

**[`struct DisplayError`](../../src/main.cpp#L139)**

Separates display startup failures from later asset or simulation errors.

**[`struct Platform`](../../src/main.cpp#L140)**

Owns the SDL window, GL context and optional audio device.

| Definition | Role |
|---|---|
| [`void Platform::open(const Options& o,const GpuChoice& deviceChoice)`](../../src/main.cpp#L142) | Request the platform context, apply swap timing and verify the selected renderer. |
| [`void Platform::sound(Game& g)`](../../src/main.cpp#L169) | Install the stereo float callback against the live Game. Missing audio is recoverable. |
| [`Platform::~Platform()`](../../src/main.cpp#L181) | Close the callback before destroying the context, window and SDL. |
| [`static void tests(Game& g,UI& ui,int w,int h)`](../../src/main.cpp#L188) | Drive real input, read back images and invoke the integrated gameplay checks. |
| [`static bool run(const Options& o,const GpuChoice& deviceChoice)`](../../src/main.cpp#L228) | Construct state, pump events, simulate fixed steps, submit sound and paint until exit. |
| [`static void useAssetDirectory()`](../../src/main.cpp#L351) | Windows places asset lookups beside the executable using a wide path. |
| [`static void quote(std::wstring& line,const std::wstring& arg)`](../../src/main.cpp#L361) | Quote one Windows argument, preserving runs of backslashes before quotes. |
| [`static void reopen(GpuChoice& gpu,vector<char*> args)`](../../src/main.cpp#L374) | Relaunch with CreateProcessW and close the old process after successful startup. |
| [`static std::filesystem::path executablePath()`](../../src/main.cpp#L401) | Obtain and canonicalize the macOS executable path using the dynamic loader. |
| [`static void useAssetDirectory()`](../../src/main.cpp#L408) | Use bundle Resources when available, otherwise the executable’s directory on macOS. |
| [`static void reopen(GpuChoice& gpu,vector<char*> args)`](../../src/main.cpp#L414) | Replace the macOS process image after restoring driver preferences. |
| [`static void useAssetDirectory()`](../../src/main.cpp#L421) | Resolve the Linux executable through /proc/self/exe and switch to its directory. |
| [`static void reopen(GpuChoice& gpu,vector<char*> args)`](../../src/main.cpp#L430) | Restart Linux with execv to discard cached GL vendor and display state. |
| [`int main(int argc,char** argv)`](../../src/main.cpp#L440) | Dispatch headless trials early, overlay preferences and command flags, then handle startup errors. |

## win32_gl.cpp

[Read the file](../../src/win32_gl.cpp)

| Definition | Role |
|---|---|
| [`void missing(const char* name)`](../../src/win32_gl.cpp#L27) | Report an unavailable GL entry point and terminate before calling an invalid address. |
| [`void* resolve(const char* name)`](../../src/win32_gl.cpp#L37) | Resolve opengl32 exports or use SDL’s driver lookup, rejecting sentinel addresses. |

## platform.hpp

[Read the file](../../src/platform.hpp)

**[`struct Event`](../../src/platform.hpp#L9)**

SDL event payload with keyboard, window, text, mouse motion, wheel and button variants.

**[`struct SoundSpec`](../../src/platform.hpp#L22)**

Device format, callback and userdata shared with SDL.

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

**[`enum Action`](../../src/settings.hpp#L5)**

Stable action order for binding arrays and versioned profiles.

**[`struct Settings`](../../src/settings.hpp#L15)**

Persistent settings, records and key assignments. A cycle is copied into each new session.

| Definition | Role |
|---|---|
| [`int& Settings::slider(int i)`](../../src/settings.hpp#L21) | Expose a writable reference to sensitivity or one of three audio levels. |
| [`int Settings::slider(int i)const`](../../src/settings.hpp#L22) | Read a slider value through a const profile. |

## settings.cpp

[Read the file](../../src/settings.cpp)

**[`struct Binding`](../../src/settings.cpp#L25)**

Pair an action label with its factory scancode or mouse code.

| Definition | Role |
|---|---|
| [`bool bindable(int code)`](../../src/settings.cpp#L37) | Exclude reserved shortcuts and unavailable inputs. |
| [`bool valid(const Settings& s)`](../../src/settings.cpp#L46) | Verify the full profile including key uniqueness and the phase schedule. |
| [`std::wstring wide(const std::string& s)`](../../src/settings.cpp#L62) | Convert a UTF-8 path to UTF-16 before calling Windows file APIs. |
| [`std::string path()`](../../src/settings.cpp#L70) | Find the Windows profile under roaming AppData. |
| [`std::string path()`](../../src/settings.cpp#L82) | Use an absolute XDG configuration root or fall back to the user’s .config directory. |
| [`template<class State,class Field> bool visit(State& s,Field field,int version=configVersion)`](../../src/settings.cpp#L95) | Traverse the ordered schema for both serialization and version-specific decoding. |
| [`const char* actionName(int id)`](../../src/settings.cpp#L198) | Get a binding label with an invalid-index fallback. |
| [`std::string keyName(int code)`](../../src/settings.cpp#L202) | Shorten SDL key descriptions to fit HUD badges. |
| [`Settings::Settings()`](../../src/settings.cpp#L221) | Seed a new profile with valid controls. |
| [`void Settings::defaults()`](../../src/settings.cpp#L222) | Restore factory keys while leaving graphics, audio and records alone. |
| [`int Settings::action(int code) const`](../../src/settings.cpp#L226) | Scan for the action owning a physical code. |
| [`int Settings::assign(int id,int code)`](../../src/settings.cpp#L231) | Reject a reserved input or swap occupied keys, reporting the displaced action. |
| [`bool Settings::load()`](../../src/settings.cpp#L240) | Parse a bounded file into a candidate, migrate legacy profiles and commit on full validation. |
| [`bool Settings::save()`](../../src/settings.cpp#L270) | Serialize a validated profile to temporary storage and replace the old file after writing. |

## game.hpp

[Read the file](../../src/game.hpp)

**[`enum Page`](../../src/game.hpp#L19)**

Screen state shared by input dispatch, cursor capture, simulation and drawing.

| Definition | Role |
|---|---|
| [`inline constexpr float sliderStart(int i)`](../../src/game.hpp#L31) | Locate a controls slider in the logical menu coordinate system. |
| [`inline float sliderPosition(const Settings& prefs,int i)`](../../src/game.hpp#L33) | Invert the logarithmic sensitivity curve or normalize a volume to the unit interval. |
| [`inline U menuDelay(bool vsync,double elapsed)`](../../src/game.hpp#L41) | Give the milliseconds a menu frame may sleep, leaving pacing to the display when vsync is on. |
| [`inline int menuHit(float x,float y)`](../../src/game.hpp#L45) | Reject gaps outside the title menu and return the hovered row. |
| [`inline constexpr float cycleUI::knobY(int i)`](../../src/game.hpp#L54) | Compute a phase knob’s vertical hit position. |
| [`inline float cycleUI::position(int seconds)`](../../src/game.hpp#L56) | Map a valid duration into a normalized slider position. |
| [`inline bool cycleUI::reset(float x,float y)`](../../src/game.hpp#L59) | Test the schedule reset target. |
| [`inline int setupHit(float x,float y)`](../../src/game.hpp#L61) | Translate setup pointer coordinates to shared difficulty, phosphor or clock row indices. |

**[`struct Game`](../../src/game.hpp#L76)**

Composes the live simulation, UI state, previews and audio with an external renderer.

| Definition | Role |
|---|---|
| [`bool Game::activeTrait(int cls)const`](../../src/game.hpp#L92) | Check class membership and remaining effect time together. |
| [`int Game::pendingTier() const`](../../src/game.hpp#L101) | Keep the selected difficulty when focus moves into clock controls. |
| [`void Game::setupFocus(int next)`](../../src/game.hpp#L102) | Preserve the previous tier before assigning the next focus row. |
| [`bool Game::pendingGpu()const`](../../src/game.hpp#L127) | Compare requested and running adapter IDs. |
| [`std::string Game::key(int a)const`](../../src/game.hpp#L138) | Resolve the current binding to a HUD label. |
| [`explicit Game::Game(Renderer& r)`](../../src/game.hpp#L182) | Wire movement and damage to the same room, fauna to motion, and emitters to audio. |
| [`void Game::popup(std::string s)`](../../src/game.hpp#L183) | Replace the transient message and restart its two-second countdown. |

**[`struct UI`](../../src/game.hpp#L196)**

Accumulates colored textured vertices and owns the interface atlas and stream.

**[`struct UI::Point`](../../src/game.hpp#L204)**

One UI vertex with logical position, texture selectors and packed color.

## game.cpp

[Read the file](../../src/game.cpp)

| Definition | Role |
|---|---|
| [`void Game::output(string s)`](../../src/game.cpp#L5) | Bound console scrollback to twelve entries and trim each message. |
| [`void Game::guideClip(int id)`](../../src/game.cpp#L9) | Reset specimen playback and audition the sound corresponding to the selected clip. |
| [`void Game::change(Page p)`](../../src/game.cpp#L14) | Centralize cursor, text entry, preview cleanup, gesture resets and page cues. |
| [`void Game::travel(int i)`](../../src/game.cpp#L52) | Reposition in Exploration and clear transient movement and ability state. |
| [`void Game::repair()`](../../src/game.cpp#L59) | Restore destructible geometry and population, then return to the current travel point. |
| [`void Game::light(int i)`](../../src/game.cpp#L65) | Select manual lighting or defer to Survival’s clock and phosphor control. |
| [`void Game::quality(int i)`](../../src/game.cpp#L73) | Apply the detail preset, invalidate history and persist preferences. |
| [`void Game::fire(float radius,bool stomp)`](../../src/game.cpp#L76) | Invoke a diagnostic blast or stomp, then update impact lighting and feedback. |
| [`void Game::impacts(int count,int serial)`](../../src/game.cpp#L90) | Translate changed impact and break counters into breach lights and sound. |
| [`void Game::attack(bool secondary)`](../../src/game.cpp#L99) | Break concealment, notify wildlife, cast, arm the cooldown and credit immediate kills. |
| [`void Game::queuedAttacks()`](../../src/game.cpp#L113) | Start a held primary or fire a buffered secondary on the step its recovery ends. |
| [`void Game::tick(float dt,float walk,float strafe,bool sprint)`](../../src/game.cpp#L118) | Advance one gameplay step in dependency order, including dawn, motion, damage, AI and defeat. |
| [`void Game::animate(float dt)`](../../src/game.cpp#L175) | Use rear clearance and vertical speed to construct the live pose and muzzle light. |
| [`void Game::saveSettings()`](../../src/game.hpp#L146) | Mark preferences as changed and restart the half-second quiet period. |
| [`void Game::settleSettings(float dt)`](../../src/game.cpp#L183) | Write changed preferences after the quiet period, never during play. |
| [`bool Game::flushSettings()`](../../src/game.cpp#L188) | Copy mutable display and audio state into preferences and write them now unless persistence is disabled. |
| [`bool Game::equip(int who,int scale,int box,bool start)`](../../src/game.cpp#L196) | Check scale and collider clearance before committing hero state and resetting pose. |
| [`void Game::choose(int index)`](../../src/game.cpp#L215) | Replace only the browser candidate and clear stale preview animation. |
| [`void Game::sampleHero(int action)`](../../src/game.cpp#L220) | Pair an audition action with its pose and flight presentation. |
| [`void Game::togglePreviewFlight()`](../../src/game.cpp#L228) | Switch flight preview and start or stop the matching sample. |
| [`void Game::posePreview(float dt)`](../../src/game.cpp#L233) | Build a synthetic grounded or airborne pose and layer authored edits. |
| [`void Game::paint(UI& ui,float dt,int width,int height)`](../../src/game.cpp#L246) | Select world, title, guide or portrait passes and draw the UI last. |
| [`void Game::command(string s)`](../../src/game.cpp#L301) | Parse console text, constrain numeric edits and guard Survival-only restrictions. |

## input.cpp

[Read the file](../../src/input.cpp)

| Definition | Role |
|---|---|
| [`void Game::resetGesture()`](../../src/input.cpp#L5) | Clear tap, hover, queued impulse and fallback aiming state. |
| [`void Game::jumpKey(bool down,U now)`](../../src/input.cpp#L11) | Recognize a second press within 320 ms and retain two impulses batched in one frame. |
| [`void Game::selectMain(int item)`](../../src/input.cpp#L23) | Route title actions to a new run, a submenu or shutdown. |
| [`void Game::cycleHero(int delta)`](../../src/input.cpp#L28) | Wrap the title carousel and save the hero only after fitting it. |
| [`void Game::relaunch()`](../../src/input.cpp#L34) | Request restart once a pending GPU choice is saved. |
| [`bool Game::held(int action,const B* keys,U mouse)const`](../../src/input.cpp#L39) | Poll held key or mouse state, including the unbound right-Shift sprint alias. |
| [`void Game::resizeDisplay(Window* win)`](../../src/input.cpp#L44) | Set internal resolution and fit the window to available desktop space. |
| [`void Game::video(Window* win,int option,int delta)`](../../src/input.cpp#L57) | Dispatch display changes and report rejected driver operations. |
| [`void Game::slide(int i,float x)`](../../src/input.cpp#L93) | Quantize cycle durations or translate pointer distance to sensitivity and volume. |
| [`void Game::endSlide()`](../../src/input.cpp#L105) | Commit one settings write at the end of a drag. |
| [`void Game::click(Window* win,float x,float y)`](../../src/input.cpp#L110) | Route logical clicks to the active page and its controls. |
| [`bool Game::menuKey(Window* win,int k,int action)`](../../src/input.cpp#L169) | Consume keyboard shortcuts according to focus, page and binding. |
| [`void Game::input(Window* win,Event e)`](../../src/input.cpp#L306) | Compare resolved UI state around dispatch to select navigation and adjustment cues. |
| [`void Game::handleInput(Window* win,Event e)`](../../src/input.cpp#L321) | Decode SDL events, route modal input first, then translate gameplay press and release edges. |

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

**[`struct Abilities`](../../src/session.hpp#L15)**

Weapon timers and the finite thrust tank, expressed in integer simulation units.

| Definition | Role |
|---|---|
| [`void Abilities::refresh()`](../../src/session.hpp#L22) | Reset weapon timers and restore full fuel. |
| [`void Abilities::tick()`](../../src/session.hpp#L23) | Decrement each nonzero recovery counter once. |
| [`bool Abilities::power(bool request,bool sprint,bool hover)`](../../src/session.hpp#L28) | Spend thrust fuel or recharge. A dry tank latches until completely full. |

**[`struct ScareTrack`](../../src/session.hpp#L40)**

Independent random stream, last three delays, active creature and countdown.

| Definition | Role |
|---|---|
| [`int ScareTrack::draw(int lo,int hi)`](../../src/session.hpp#L48) | Sample an inclusive integer range from the scare engine with a mapping that is identical on every platform. |
| [`void ScareTrack::schedule()`](../../src/session.hpp#L57) | Bound the new gap using the previous three so four span at most 299 seconds. |
| [`void ScareTrack::reset(uint32_t seed)`](../../src/session.hpp#L64) | Seed the generator and schedule the first appearance. |
| [`float ScareTrack::phase()const`](../../src/session.hpp#L67) | Normalize elapsed scare animation time. |
| [`bool ScareTrack::tick()`](../../src/session.hpp#L68) | Expire the active scare and report a new start when its delay reaches zero. |

**[`struct Session`](../../src/session.hpp#L76)**

Owns run mode, schedule, difficulty, total ticks, skills and scare state.

| Definition | Role |
|---|---|
| [`int Session::afternoonAt()const`](../../src/session.hpp#L86) | Convert the first phase length to ticks. |
| [`int Session::nightAt()const`](../../src/session.hpp#L87) | Convert the first two phase lengths to ticks. |
| [`int Session::dayTicks()const`](../../src/session.hpp#L88) | Compute ticks per complete cycle. |
| [`int Session::cycle()const`](../../src/session.hpp#L89) | Reduce total ticks to the offset since dawn. |
| [`int Session::phase()const`](../../src/session.hpp#L90) | Use half-open intervals to select Day, Afternoon or Night. |
| [`int Session::days()const`](../../src/session.hpp#L94) | Count complete cycles survived. |
| [`float Session::dusk()const`](../../src/session.hpp#L95) | Compute the daylight interpolation factor, saturating at the end of Day. |
| [`int Session::phaseTicksLeft()const`](../../src/session.hpp#L96) | Subtract the current offset from the next boundary. |
| [`int Session::remaining()const`](../../src/session.hpp#L100) | Round remaining seconds upward for the countdown. |
| [`float Session::remainingFraction()const`](../../src/session.hpp#L101) | Normalize the time left to the active phase length. |
| [`void Session::start(bool live,int tier,uint32_t seed,CycleSettings schedule={})`](../../src/session.hpp#L102) | Snapshot a valid schedule and reset timers, skills and the scare stream. |

## session.cpp

[Read the file](../../src/session.cpp)

| Definition | Role |
|---|---|
| [`void Game::beginRun(bool live,int tier,uint32_t seed)`](../../src/session.cpp#L4) | Seed distinct gameplay and scare streams, restore the apartment and enter play. |
| [`void Game::returnToTitle()`](../../src/session.cpp#L21) | End effects and clear temporary render lists before returning to the carousel. |
| [`void Game::survivalLight()`](../../src/session.cpp#L31) | Synchronize threat pacing and lighting, invalidating history on phase changes. |
| [`void Game::toggleNVG()`](../../src/session.cpp#L38) | Toggle phosphor, discard previous frames and save. |
| [`void Game::refreshOnKill(int before)`](../../src/session.cpp#L44) | Apply per-kill healing and reset weapons, trait recovery and thrust after a kill increase. |
| [`void Game::ultimate()`](../../src/session.cpp#L52) | Cast the hero ultimate, trigger the pose and credit kills after arming recovery. |
| [`void Game::cycleStep(int phase,int delta)`](../../src/session.cpp#L66) | Edit a phase by discrete steps or reset the schedule. |
| [`void Game::setupClick(float x,float y)`](../../src/session.cpp#L76) | Start a difficulty, toggle phosphor or manipulate a duration track. |
| [`void Game::endClick(float x,float y)`](../../src/session.cpp#L91) | Select a fresh retry or the main menu from the defeat screen. |
| [`void UI::results(Game& g,float x,float y)`](../../src/session.cpp#L97) | Show the killer portrait, completed days, final day time and retry choices. |

## traits.cpp

[Read the file](../../src/traits.cpp)

| Definition | Role |
|---|---|
| [`void Game::endTrait()`](../../src/traits.cpp#L6) | Clear player modifiers, completing a safe phase exit when needed. |
| [`void Game::useTrait()`](../../src/traits.cpp#L16) | Apply the selected class’s shared effect and start its independent recovery clock. |
| [`void Game::tickTrait()`](../../src/traits.cpp#L64) | Count down timers and apply ongoing speed, recharge and immunity rules. |
| [`void Game::applyTraitArt()`](../../src/traits.cpp#L81) | Tint concealment and ghost forms and layer trait and ultimate actions onto the pose. |

## lab.cpp

[Read the file](../../src/lab.cpp)

**[`struct Experiment`](../../src/lab.cpp#L17)**

Trial configuration including seed sequence, profile, schedule, hero and time cap.

| Definition | Role |
|---|---|
| [`int integer(const std::string& s,int low,int high)`](../../src/lab.cpp#L23) | Require a complete integer within an explicit range. |
| [`Experiment parseLab(int argc,char** argv)`](../../src/lab.cpp#L31) | Validate headless options and seed arithmetic and derive default test duration. |
| [`std::string trial(Renderer& r,const Experiment& a,int index)`](../../src/lab.cpp#L68) | Run a bot to death or timeout, check the health identity and serialize one CSV row. |
| [`int survivalLab(int argc,char** argv)`](../../src/lab.cpp#L109) | Load the room once and collect trials in index order so worker scheduling cannot reorder results. |
