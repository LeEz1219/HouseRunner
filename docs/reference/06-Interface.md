# Interface and menus

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[screen.hpp](#screenhpp) · [screens.hpp](#screenshpp) · [ui.cpp](#uicpp) · [play.cpp](#playcpp) · [map.cpp](#mapcpp) · [console.cpp](#consolecpp) · [title_accent.hpp](#title_accenthpp) · [title.cpp](#titlecpp) · [panel.cpp](#panelcpp) · [selection.cpp](#selectioncpp) · [guide.cpp](#guidecpp) · [results.cpp](#resultscpp) · [instruments.hpp](#instrumentshpp) · [vitals.cpp](#vitalscpp) · [attack_hints.hpp](#attack_hintshpp) · [skill_icons.hpp](#skill_iconshpp)

## screen.hpp

[Read the file](../../src/screen.hpp)

**[`enum Page`](../../src/screen.hpp#L8)**

Names every screen, in the order of `Game::screens`.

**[`struct Box`](../../src/screen.hpp#L12)**

A rectangle in logical pixels from the centre of the window, shared by a control’s drawing and its hit test.

| Definition | Role |
|---|---|
| [`constexpr bool Box::holds(float px,float py)const`](../../src/screen.hpp#L14) | Test a point, counting all four edges as inside. |

**[`struct Rows`](../../src/screen.hpp#L18)**

Evenly spaced rows of one width.

| Definition | Role |
|---|---|
| [`constexpr float Rows::top(int row)const`](../../src/screen.hpp#L21) | Give the upper edge of a row. |
| [`constexpr int Rows::at(float px,float py)const`](../../src/screen.hpp#L22) | Return the row under a point, or -1. The gap below a row belongs to it. |

**[`struct Press`](../../src/screen.hpp#L28)**

A key or button edge with its code, its bound action and SDL’s timestamp.

**[`struct Screen`](../../src/screen.hpp#L38)**

The interface between `Game` and one page: entry and exit, input, scene and drawing.

| Definition | Role |
|---|---|
| [`virtual Screen::~Screen()`](../../src/screen.hpp#L39) | Allow destruction through the interface. |
| [`virtual void Screen::enter(Game&,Page)`](../../src/screen.hpp#L40) | Do nothing unless a screen overrides it. Called before the page opens. |
| [`virtual void Screen::leave(Game&)`](../../src/screen.hpp#L41) | Do nothing unless a screen overrides it. Called before the next page opens. |
| [`virtual bool Screen::capture(Game&,Window*,const Press&)`](../../src/screen.hpp#L43) | Decline a press or release, so that it goes on to `click` and `key`. |
| [`virtual void Screen::key(Game&,Window*,int,int)`](../../src/screen.hpp#L44) | Do nothing unless a screen overrides it. Receives key presses with the bound action. |
| [`virtual void Screen::click(Game&,Window*,float,float)`](../../src/screen.hpp#L45) | Do nothing unless a screen overrides it. Receives left clicks in logical coordinates. |
| [`virtual void Screen::motion(Game&,Window*,const Event&)`](../../src/screen.hpp#L46) | Do nothing unless a screen overrides it. Receives pointer movement outside a slider drag. |
| [`virtual void Screen::wheel(Game&,int)`](../../src/screen.hpp#L47) | Do nothing unless a screen overrides it. Receives wheel steps, corrected for a flipped direction. |
| [`virtual void Screen::slide(Game&,int,float)`](../../src/screen.hpp#L48) | Do nothing unless a screen overrides it. Receives the pointer position during a slider drag. |
| [`virtual void Screen::type(const char*)`](../../src/screen.hpp#L49) | Do nothing unless a screen overrides it. Receives composed text. |
| [`virtual bool Screen::repeats(const Game&,int)const`](../../src/screen.hpp#L51) | Ignore keyboard autorepeat by default. |
| [`virtual bool Screen::cues()const`](../../src/screen.hpp#L53) | Use the shared menu sounds by default. |

## screens.hpp

[Read the file](../../src/screens.hpp)

**[`struct PlayScreen`](../../src/screens.hpp#L11)**

The live run: combat input, the HUD and a scheduled jump scare.

| Definition | Role |
|---|---|
| [`bool PlayScreen::cues()const`](../../src/screens.hpp#L16) | Turn off menu sounds during play. |

**[`struct MapScreen`](../../src/screens.hpp#L22)**

The travel map and its selected destination.

**[`struct ConsoleScreen`](../../src/screens.hpp#L31)**

The developer console’s input line, scrollback and history.

| Definition | Role |
|---|---|
| [`bool ConsoleScreen::repeats(const Game&,int)const`](../../src/screens.hpp#L40) | Let every key repeat while typing. |
| [`bool ConsoleScreen::cues()const`](../../src/screens.hpp#L41) | Turn off menu sounds while typing. |

**[`struct PanelScreen`](../../src/screens.hpp#L47)**

The frame, tabs and notice line shared by Pause, Characters, Controls and Graphics.

**[`struct PauseScreen`](../../src/screens.hpp#L54)**

The pause menu of the current run.

**[`struct BindingsScreen`](../../src/screens.hpp#L61)**

Controls and audio, with the action that is waiting for a key.

| Definition | Role |
|---|---|
| [`void BindingsScreen::leave(Game&)`](../../src/screens.hpp#L64) | Abandon an unfinished rebind. |

**[`struct GraphicsScreen`](../../src/screens.hpp#L73)**

Display, detail and adapter settings.

**[`struct CastScreen`](../../src/screens.hpp#L81)**

The character browser, with the size and hitbox on offer.

**[`struct TitleScreen`](../../src/screens.hpp#L98)**

The main menu and hero carousel.

**[`struct SetupScreen`](../../src/screens.hpp#L108)**

The Survival setup, with the tier to return to from the clock sliders.

**[`struct GuideScreen`](../../src/screens.hpp#L125)**

The wildlife guide, with the current specimen and clip.

| Definition | Role |
|---|---|
| [`bool GuideScreen::cues()const`](../../src/screens.hpp#L135) | Leave the guide’s sound to its creature samples. |

**[`struct ScareScreen`](../../src/screens.hpp#L139)**

The jump scare gallery and the age of its preview.

| Definition | Role |
|---|---|
| [`bool ScareScreen::cues()const`](../../src/screens.hpp#L146) | Leave the gallery’s sound to its stingers. |

**[`struct ResultsScreen`](../../src/screens.hpp#L152)**

The defeat card and the short guard against confirming it by accident.

| Definition | Role |
|---|---|
| [`bool ResultsScreen::ready()const`](../../src/screens.hpp#L158) | Accept a choice once the card has been up for the guard time. |
| [`inline constexpr float sliderStart(int i)`](../../src/screens.hpp#L170) | Locate a controls slider in the logical menu coordinate system. |
| [`inline constexpr float cycleUI::knobY(int i)`](../../src/screens.hpp#L178) | Compute a phase knob’s vertical hit position. |
| [`inline float cycleUI::position(int seconds)`](../../src/screens.hpp#L180) | Map a valid duration into a normalized slider position. |

## ui.cpp

[Read the file](../../src/ui.cpp)

| Definition | Role |
|---|---|
| [`void UI::disc(V p,float radius,U color,float pixelScale)`](../../src/ui.cpp#L8) | Draw a circular marker at the current display scale. |
| [`void UI::init()`](../../src/ui.cpp#L28) | Load atlas metrics, shaders and vertex buffers. |
| [`void UI::quad(Point a,Point b,Point c,Point d)`](../../src/ui.cpp#L33) | Append two triangles from four UI vertices. |
| [`void UI::rect(float x,float y,float X,float Y,U c)`](../../src/ui.cpp#L34) | Place a solid axis-aligned rectangle. |
| [`void UI::line(float x,float y,float X,float Y,float t,U c)`](../../src/ui.cpp#L37) | Expand a line into a strip of the specified width. |
| [`void UI::ring(float x,float y,float r,float t,U c,float part)`](../../src/ui.cpp#L41) | Tessellate a circular progress stroke. |
| [`float UI::length(const string& s,float size,int face)`](../../src/ui.cpp#L49) | Measure text using the atlas advance table. |
| [`float UI::text(const string& s,float x,float y,float size,U c,int face,int align,bool shadow)`](../../src/ui.cpp#L53) | Lay out glyphs with font, alignment and optional shadow. |
| [`void UI::badge(string key,float x,float y,bool on)`](../../src/ui.cpp#L68) | Draw a key hint with active or inactive styling. |
| [`void UI::draw(Game& g,int width,int height)`](../../src/ui.cpp#L71) | Choose the accent, let the open screen fill the batch and issue the interface draw. |

## play.cpp

[Read the file](../../src/play.cpp)

| Definition | Role |
|---|---|
| [`void PlayScreen::enter(Game& g,Page)`](../../src/play.cpp#L3) | Start a run’s first frame with clean history and the flight hint. |
| [`bool PlayScreen::capture(Game& g,Window* win,const Press& p)`](../../src/play.cpp#L7) | Translate every press and release into menus, shortcuts, movement and attacks. |
| [`void PlayScreen::motion(Game& g,Window*,const Event& e)`](../../src/play.cpp#L35) | Aim with the captured pointer, or with a middle drag where capture is unavailable. |
| [`void PlayScreen::wheel(Game& g,int turn)`](../../src/play.cpp#L41) | Adjust the camera distance. |
| [`void PlayScreen::scene(Game& g,float dt,int width,int height)`](../../src/play.cpp#L42) | Advance and render the apartment at the current time scale, then any live scare. |
| [`void PlayScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/play.cpp#L46) | Lay out edge gradients, vitals, abilities, the minimap and timing statistics. |

## map.cpp

[Read the file](../../src/map.cpp)

| Definition | Role |
|---|---|
| [`string zone(V p)`](../../src/map.cpp#L8) | Classify the player’s world position, including the distinction between a tabletop and its underside. |

**[`struct FloorPlan`](../../src/map.cpp#L24)**

A shared north-up floor survey for the full map and the Exploration HUD.

| Definition | Role |
|---|---|
| [`float FloorPlan::height()const`](../../src/map.cpp#L26) | Keep the survey’s 16 to 9 aspect ratio. |
| [`float FloorPlan::metres(float distance)const`](../../src/map.cpp#L27) | Scale distances to a map width spanning 8.5 metres. |
| [`V FloorPlan::project(V p)const`](../../src/map.cpp#L28) | Center the survey and invert world Y for screen coordinates. |
| [`void FloorPlan::draw(UI& ui,U tint)const`](../../src/map.cpp#L31) | Select the floor-plan texture with negative horizontal UVs. |
| [`constexpr Box destination(int i)`](../../src/map.cpp#L42) | Place a row in the list of destinations. |
| [`string areaName(V p)`](../../src/map.cpp#L44) | Name the area around a point in capitals. |
| [`void UI::minimap(const Motion& motion)`](../../src/map.cpp#L49) | Project destinations and the camera heading, hiding pins that overlap the player. |
| [`void MapScreen::enter(Game& g,Page)`](../../src/map.cpp#L106) | Select the last travel point. |
| [`void MapScreen::key(Game& g,Window*,int k,int action)`](../../src/map.cpp#L107) | Move the selection, or travel with Enter and the number keys. |
| [`void MapScreen::click(Game& g,Window*,float x,float y)`](../../src/map.cpp#L113) | Travel to a clicked pin or row, or close the map from its heading. |
| [`void MapScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/map.cpp#L124) | Draw the survey, its numbered pins, the destination list and the player. |

## console.cpp

[Read the file](../../src/console.cpp)

| Definition | Role |
|---|---|
| [`void ConsoleScreen::print(string text)`](../../src/console.cpp#L4) | Bound console scrollback to twelve entries and trim each message. |
| [`void ConsoleScreen::enter(Game& g,Page)`](../../src/console.cpp#L8) | Clear the line, greet an empty log and start text input. |
| [`void ConsoleScreen::leave(Game&)`](../../src/console.cpp#L13) | Stop text input. |
| [`void ConsoleScreen::type(const char* text)`](../../src/console.cpp#L14) | Append printable ASCII except the keys that toggle the console. |
| [`bool ConsoleScreen::capture(Game& g,Window*,const Press& p)`](../../src/console.cpp#L19) | Edit the line, browse history, run a command or close the console. |
| [`void ConsoleScreen::draw(UI& ui,Game&,float x,float y)`](../../src/console.cpp#L37) | Draw the scrollback and the input line. |

## title_accent.hpp

[Read the file](../../src/title_accent.hpp)

**[`class TitleAccent`](../../src/title_accent.hpp#L9)**

Keeps one readable material color stable across frames of the same carousel hero.

| Definition | Role |
|---|---|
| [`static bool TitleAccent::readable(V c)`](../../src/title_accent.hpp#L13) | Reject muted colors or insufficient luminance against the dark background. |
| [`explicit TitleAccent::TitleAccent(unsigned seed=unsigned(std::chrono::steady_clock::now().time_since_epoch().count()))`](../../src/title_accent.hpp#L21) | Seed the color sampler independently of gameplay. |
| [`uint32_t TitleAccent::color(const Beast& rig)`](../../src/title_accent.hpp#L23) | Use a weighted reservoir over eligible body colors and cache the choice until the model changes. |

## title.cpp

[Read the file](../../src/title.cpp)

| Definition | Role |
|---|---|
| [`void Game::titleScene(float dt,int width,int height)`](../../src/title.cpp#L5) | Pair a cached apartment backdrop with the active carousel rig. |
| [`int setupRow(float x,float y)`](../../src/title.cpp#L41) | Translate setup pointer coordinates to shared difficulty, phosphor or clock row indices. |
| [`std::string durationText(int seconds)`](../../src/title.cpp#L52) | Format a phase duration for display. |
| [`void cyclePanel(UI& u,Game& g,float x,float y)`](../../src/title.cpp#L57) | Draw the three schedule tracks and reset affordance. |
| [`string uc(string s)`](../../src/title.cpp#L107) | Uppercase the hero and class names. |
| [`void arrow(UI& ui,float x,float y,int sign,U color)`](../../src/title.cpp#L108) | Draw a horizontal arrow from two strokes. |
| [`void backdrop(UI& ui,Game& g,float x,float y,float centre,float top,float side)`](../../src/title.cpp#L114) | Draw the cropped room, drifting motes, hero portrait and flight crest behind both pages. |
| [`void footerRule(UI& ui,float x,float y)`](../../src/title.cpp#L140) | Rule off the hint line. |
| [`void TitleScreen::select(Game& g,int item)`](../../src/title.cpp#L143) | Route title actions to a new run, a submenu or shutdown. |
| [`void TitleScreen::cycleHero(Game& g,int delta)`](../../src/title.cpp#L148) | Wrap the title carousel and save the hero only after fitting it. |
| [`void TitleScreen::enter(Game& g,Page from)`](../../src/title.cpp#L154) | Mark the front menu, show the equipped hero and place the music in its title section. |
| [`void TitleScreen::key(Game& g,Window*,int k,int action)`](../../src/title.cpp#L158) | Move through the menu, step the carousel or open the guide. |
| [`void TitleScreen::click(Game& g,Window*,float x,float y)`](../../src/title.cpp#L166) | Route clicks to the carousel or the menu. |
| [`void TitleScreen::motion(Game& g,Window* win,const Event& e)`](../../src/title.cpp#L172) | Move the cursor to the row under the pointer. |
| [`void TitleScreen::scene(Game& g,float dt,int width,int height)`](../../src/title.cpp#L178) | Render the shared title backdrop. |
| [`void TitleScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/title.cpp#L179) | Draw the wordmark, menu, carousel and context line. |
| [`int SetupScreen::pendingTier(const Game& g)const`](../../src/title.cpp#L227) | Keep the selected difficulty when focus moves into clock controls. |
| [`void SetupScreen::focus(Game& g,int row)`](../../src/title.cpp#L228) | Preserve the previous tier before assigning the next focus row. |
| [`void SetupScreen::step(Game& g,int phase,int delta)`](../../src/title.cpp#L229) | Edit a phase by discrete steps or reset the schedule. |
| [`void SetupScreen::enter(Game& g,Page)`](../../src/title.cpp#L239) | Focus the last difficulty and restore the equipped hero. |
| [`void SetupScreen::key(Game& g,Window*,int k,int)`](../../src/title.cpp#L243) | Move between difficulty, phosphor and clock, adjust a value or start. |
| [`void SetupScreen::click(Game& g,Window*,float x,float y)`](../../src/title.cpp#L260) | Start a difficulty, toggle phosphor or manipulate a duration track. |
| [`void SetupScreen::motion(Game& g,Window* win,const Event& e)`](../../src/title.cpp#L275) | Focus the row under the pointer. |
| [`void SetupScreen::wheel(Game& g,int turn)`](../../src/title.cpp#L281) | Adjust the focused phase. |
| [`void SetupScreen::slide(Game& g,int phase,float x)`](../../src/title.cpp#L285) | Quantize a dragged phase length to whole steps. |
| [`bool SetupScreen::repeats(const Game& g,int k)const`](../../src/title.cpp#L290) | Repeat the horizontal arrows on a clock row. |
| [`void SetupScreen::scene(Game& g,float dt,int width,int height)`](../../src/title.cpp#L291) | Render the shared title backdrop. |
| [`void SetupScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/title.cpp#L292) | Draw the difficulties, phosphor choice, light cycle and personal best. |

## panel.cpp

[Read the file](../../src/panel.cpp)

| Definition | Role |
|---|---|
| [`constexpr Rows sliderCard(int i)`](../../src/panel.cpp#L24) | Place one of the four slider cards. |
| [`constexpr Rows bindColumn(int i)`](../../src/panel.cpp#L25) | Place a column of bindings. |
| [`float sliderPosition(const Settings& prefs,int i)`](../../src/panel.cpp#L29) | Invert the logarithmic sensitivity curve or normalize a volume to the unit interval. |
| [`void chevron(UI& u,float x,float y,float size,int direction,U c)`](../../src/panel.cpp#L40) | Draw a directional arrow from two strokes. |
| [`void pauseIcon(UI& u,int id,float x,float y,U c)`](../../src/panel.cpp#L45) | Select a pause-menu pictogram by row. |
| [`float keycap(UI& u,const string& key,float x,float y,U fill=keyFill,U fg=white)`](../../src/panel.cpp#L79) | Fit a label inside a measured key rectangle and return its width. |
| [`void paragraph(UI& u,string words,float x,float y,float maxWidth,int lines,float size,U c,int face=0)`](../../src/panel.cpp#L88) | Wrap text within a measured width and line limit. |

**[`struct Hints`](../../src/panel.cpp#L108)**

A left-to-right cursor for the key hints along the bottom.

| Definition | Role |
|---|---|
| [`void Hints::operator()(const string& key,const string& label)`](../../src/panel.cpp#L111) | Append a keycap and its label. |
| [`bool PanelScreen::clickTab(Game& g,float x,float y)`](../../src/panel.cpp#L118) | Open the clicked tab, with front-menu substitutes for Resume and Map. |
| [`void PanelScreen::heading(UI& ui,Game& g,float x,float y)`](../../src/panel.cpp#L127) | Draw the tab strip. |
| [`void PanelScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/panel.cpp#L140) | Frame a page’s heading and content, with any notice below. |
| [`void PauseScreen::key(Game& g,Window* win,int k,int action)`](../../src/panel.cpp#L153) | Navigate the pause menu and pass on shared shortcuts. |
| [`void PauseScreen::click(Game& g,Window*,float x,float y)`](../../src/panel.cpp#L164) | Route clicks to the menu, field guide or title. |
| [`void PauseScreen::heading(UI& ui,Game& g,float x,float y)`](../../src/panel.cpp#L171) | Show the player’s area and the version in place of tabs. |
| [`void PauseScreen::content(UI& ui,Game& g,float x,float y)`](../../src/panel.cpp#L177) | Lay out resume, settings and navigation choices for the paused run. |
| [`void BindingsScreen::enter(Game& g,Page)`](../../src/panel.cpp#L228) | Focus the first slider. |
| [`bool BindingsScreen::repeats(const Game& g,int k)const`](../../src/panel.cpp#L229) | Repeat the horizontal arrows on a slider. |
| [`bool BindingsScreen::capture(Game& g,Window*,const Press& p)`](../../src/panel.cpp#L230) | Take the next key or button as the new binding. |
| [`void BindingsScreen::key(Game& g,Window*,int k,int)`](../../src/panel.cpp#L240) | Move across sliders and bindings, adjust a value or begin a rebind. |
| [`void BindingsScreen::click(Game& g,Window*,float x,float y)`](../../src/panel.cpp#L269) | Route clicks to tabs, sliders, bindings, reset or the clock shortcut. |
| [`void BindingsScreen::slide(Game& g,int i,float x)`](../../src/panel.cpp#L286) | Translate pointer distance to sensitivity and volume. |
| [`void BindingsScreen::content(UI& ui,Game& g,float x,float y)`](../../src/panel.cpp#L292) | Render four sliders and the control remapping grid. |
| [`void GraphicsScreen::key(Game& g,Window* win,int k,int)`](../../src/panel.cpp#L362) | Select and change a display option, or restart for a new adapter. |
| [`void GraphicsScreen::click(Game& g,Window* win,float x,float y)`](../../src/panel.cpp#L369) | Step an option from either half of its row. |
| [`void GraphicsScreen::content(UI& ui,Game& g,float x,float y)`](../../src/panel.cpp#L377) | Display render, monitor, audio and adapter settings with their current values. |

## selection.cpp

[Read the file](../../src/selection.cpp)

| Definition | Role |
|---|---|
| [`int firstMember(int id)`](../../src/selection.cpp#L19) | Clamp a five-row viewport about the candidate within the selected class. |
| [`U tint(V c)`](../../src/selection.cpp#L24) | Pack a float RGB accent into the UI color format. |
| [`void CastScreen::selectClass(Game& g,int index)`](../../src/selection.cpp#L27) | Select the equipped member of the requested class or its first member. |
| [`void CastScreen::selectMember(Game& g,int delta)`](../../src/selection.cpp#L31) | Wrap within the candidate’s class and update the preview. |
| [`void CastScreen::enter(Game& g,Page)`](../../src/selection.cpp#L35) | Start from the equipped hero, size and hitbox. |
| [`void CastScreen::leave(Game& g)`](../../src/selection.cpp#L39) | Stop the preview sound. |
| [`void CastScreen::key(Game& g,Window*,int k,int action)`](../../src/selection.cpp#L41) | Browse classes and members, audition actions, resize or equip. |
| [`void CastScreen::click(Game& g,Window*,float x,float y)`](../../src/selection.cpp#L57) | Route character-list, model, action, scale and equipment clicks. |
| [`void CastScreen::motion(Game& g,Window*,const Event& e)`](../../src/selection.cpp#L78) | Turn the model while dragging. |
| [`void CastScreen::wheel(Game& g,int turn)`](../../src/selection.cpp#L79) | Step through the class. |
| [`void CastScreen::scene(Game& g,float dt,int width,int height)`](../../src/selection.cpp#L80) | Render the posed hero and optional hitbox to the portrait. |
| [`void CastScreen::content(UI& ui,Game& g,float x,float y)`](../../src/selection.cpp#L86) | Draw the class browser, preview, loadout, audition controls and equipment panel. |

## guide.cpp

[Read the file](../../src/guide.cpp)

| Definition | Role |
|---|---|
| [`bool onBack(float x,float y)`](../../src/guide.cpp#L23) | Test the return button shared by both galleries. |
| [`string caps(string s)`](../../src/guide.cpp#L30) | Uppercase headings for the field guide. |
| [`string indexLabel(int i)`](../../src/guide.cpp#L34) | Display a zero-padded, one-based entry number. |
| [`const char* groupLabel(int i)`](../../src/guide.cpp#L35) | Choose the guide’s creature grouping from the stable wildlife ID. |
| [`void description(UI& u,const string& copy,float x,float y)`](../../src/guide.cpp#L49) | Wrap tactics or counterplay within the detail column. |
| [`void beetle(UI& u,float x,float y)`](../../src/guide.cpp#L62) | Draw the guide emblem with mirrored strokes. |
| [`void GuideScreen::play(Game& g,int id)`](../../src/guide.cpp#L78) | Reset specimen playback and audition the sound corresponding to the selected clip. |
| [`void GuideScreen::step(Game& g,int delta)`](../../src/guide.cpp#L83) | Move the wildlife selection and restart the selected animation. |
| [`void GuideScreen::enter(Game& g,Page)`](../../src/guide.cpp#L87) | Start the current specimen’s clip. |
| [`void GuideScreen::leave(Game& g)`](../../src/guide.cpp#L91) | Release the audio preview. |
| [`void GuideScreen::key(Game& g,Window*,int k,int)`](../../src/guide.cpp#L93) | Step through species and clips, or open the scare gallery. |
| [`void GuideScreen::click(Game& g,Window*,float x,float y)`](../../src/guide.cpp#L102) | Interpret species rows, clip buttons and preview dragging. |
| [`void GuideScreen::motion(Game& g,Window*,const Event& e)`](../../src/guide.cpp#L118) | Turn the specimen while dragging. |
| [`void GuideScreen::wheel(Game& g,int turn)`](../../src/guide.cpp#L119) | Step through the species. |
| [`void GuideScreen::scene(Game& g,float dt,int width,int height)`](../../src/guide.cpp#L120) | Advance the clip and render the specimen’s portrait. |
| [`void GuideScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/guide.cpp#L127) | Render the wildlife list, animated specimen, measurements and counterplay. |
| [`void ScareScreen::preview(Game& g,int id)`](../../src/guide.cpp#L208) | Start or cancel the isolated scare audition. |
| [`void ScareScreen::leave(Game& g)`](../../src/guide.cpp#L213) | Cancel the audition. |
| [`void ScareScreen::key(Game& g,Window*,int k,int)`](../../src/guide.cpp#L215) | Move across the gallery and play or stop an entry. |
| [`void ScareScreen::click(Game& g,Window*,float x,float y)`](../../src/guide.cpp#L225) | Route gallery selection and preview actions. |
| [`void ScareScreen::scene(Game& g,float dt,int width,int height)`](../../src/guide.cpp#L233) | Advance the audition and render its frame. |
| [`void ScareScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/guide.cpp#L241) | Present the scare roster and playback controls. |

## results.cpp

[Read the file](../../src/results.cpp)

| Definition | Role |
|---|---|
| [`constexpr Box button(int i)`](../../src/results.cpp#L5) | Place the retry and main menu buttons. |
| [`void choose(Game& g,int i)`](../../src/results.cpp#L6) | Start a fresh retry or return to the main menu. |
| [`void ResultsScreen::enter(Game&,Page)`](../../src/results.cpp#L8) | Restart the guard and ask for a new portrait. |
| [`void ResultsScreen::key(Game& g,Window*,int k,int)`](../../src/results.cpp#L9) | Choose between the buttons once the guard has passed. |
| [`void ResultsScreen::click(Game& g,Window*,float x,float y)`](../../src/results.cpp#L14) | Select a fresh retry or the main menu from the defeat screen. |
| [`void ResultsScreen::scene(Game& g,float dt,int width,int height)`](../../src/results.cpp#L18) | Render the killer’s portrait once, then the apartment. |
| [`void ResultsScreen::draw(UI& ui,Game& g,float x,float y)`](../../src/results.cpp#L29) | Show the killer portrait, completed days, final day time and retry choices. |

## instruments.hpp

[Read the file](../../src/instruments.hpp)

| Definition | Role |
|---|---|
| [`constexpr U hud::alpha(U c,int a)`](../../src/instruments.hpp#L11) | Replace the high byte of a packed color. |
| [`inline U hud::blend(U a,U b,float t)`](../../src/instruments.hpp#L12) | Interpolate all four packed channels independently. |
| [`inline string hud::caps(string s)`](../../src/instruments.hpp#L17) | Uppercase HUD strings safely for byte input. |
| [`inline UI::Point hud::pt(float x,float y,U c)`](../../src/instruments.hpp#L18) | Build a solid-fill UI vertex at logical coordinates. |
| [`inline V hud::hand(float deg)`](../../src/instruments.hpp#L19) | Map clockwise degrees to a vector with zero at twelve o’clock. |

**[`struct hud::instruments`](../../src/instruments.hpp#L20)**

A lightweight drawing adapter over the shared UI batch.

| Definition | Role |
|---|---|
| [`void hud::instruments::line(float x,float y,float ex,float ey,float width,U tint)`](../../src/instruments.hpp#L22) | Add a solid stroke with transparent side strips for antialiasing. |
| [`void hud::instruments::edge(float x,float y,float end,U c,U d,float weight=1)`](../../src/instruments.hpp#L35) | Draw a horizontal color gradient. |
| [`void hud::instruments::plate(float l,float t,float r,float b,float cut=10,U top=0xf82e2215,U bottom=0xf0140f08)`](../../src/instruments.hpp#L40) | Construct a beveled gradient backing with highlighted edges. |
| [`void hud::instruments::orb(float x,float y,float radius,U a,U b,bool glow=false)`](../../src/instruments.hpp#L52) | Select the disc or halo shader path using the encoded U range. |
| [`void hud::instruments::halo(float x,float y,float radius,U c)`](../../src/instruments.hpp#L57) | Place a radial glow behind a marker. |
| [`void hud::instruments::arc(float x,float y,float r,float width,float start,float sweep,U c)`](../../src/instruments.hpp#L60) | Subdivide a clockwise sweep and feather its inner and outer edges. |
| [`void hud::instruments::stroke(float x,float y,float a,float b,float angle,float width,U c)`](../../src/instruments.hpp#L79) | Place a radial dial graduation. |
| [`void hud::instruments::meter(float x,float y,float w,float h,int count,float ratio,U c,float gap=2)`](../../src/instruments.hpp#L82) | Draw segmented bars with partial fill within a segment. |
| [`void hud::instruments::infinity(float x,float y,float r,U c)`](../../src/instruments.hpp#L95) | Construct the unlimited-use symbol. |
| [`float hud::instruments::label(const string& text,float x,float y,float size,float limit,U color,int face=1,int align=0)`](../../src/instruments.hpp#L102) | Fit a string to its allotted width. |
| [`void hud::instruments::key(const string& text,float x,float y,U tint,float maxWidth=128)`](../../src/instruments.hpp#L106) | Size a beveled keycap around the active binding. |
| [`void hud::instruments::jet(float x,float y,U c,float throttle)`](../../src/instruments.hpp#L112) | Mirror thrust indicators around a flight icon. |
| [`void hud::instruments::creature(float x,float y,int id,U c)`](../../src/instruments.hpp#L121) | Draw the creature indicator from primitive shapes. |
| [`void hud::instruments::sun(float x,float y,int mode,U c)`](../../src/instruments.hpp#L141) | Draw the daylight emblem and rays. |

## vitals.cpp

[Read the file](../../src/vitals.cpp)

| Definition | Role |
|---|---|
| [`void player(instruments& d,Game& g,const string& area)`](../../src/vitals.cpp#L6) | Compose area, health and fuel instruments from the current run. |
| [`void clockFace(instruments& d,Game& g)`](../../src/vitals.cpp#L56) | Render phase timing and day progress on the clock. |
| [`void directorPanel(instruments& d,const Fauna& f)`](../../src/vitals.cpp#L97) | Expose global reports, pressure and path statistics without altering AI. |
| [`float cast(const Critter& a,int i)`](../../src/vitals.cpp#L155) | Normalize windup or cooldown progress, accounting for shrew timing. |
| [`void threat(instruments& d,Game& g,float x,float y,int id)`](../../src/vitals.cpp#L160) | Build the focused enemy’s health and attack readout. |
| [`void UI::vitals(Game& g,float x,float y,const std::string& area)`](../../src/vitals.cpp#L204) | Place Survival indicators and additional visible enemy meters with lens and viewport correction. |
| [`void UI::meters(Game& g,float x,float y)`](../../src/vitals.cpp#L276) | Draw ability icons, cooldown masks, key hints, notices and the charge reticle. |

## attack_hints.hpp

[Read the file](../../src/attack_hints.hpp)

Per-hero attack descriptions for the browser follow roster order. Edit these alongside gameplay patterns and icon cases.

## skill_icons.hpp

[Read the file](../../src/skill_icons.hpp)

**[`struct skill_art::Pen`](../../src/skill_icons.hpp#L9)**

A local 40-unit drawing grid whose geometry joins the common UI stream.

| Definition | Role |
|---|---|
| [`static V skill_art::Pen::angle(float deg)`](../../src/skill_icons.hpp#L13) | Convert degrees to a planar unit vector. |
| [`Pen skill_art::Pen::rotate(float deg)const`](../../src/skill_icons.hpp#L17) | Return a rotated drawing basis. |
| [`Pen skill_art::Pen::mirror()const`](../../src/skill_icons.hpp#L21) | Reflect the horizontal basis for paired shapes. |
| [`Pen skill_art::Pen::shrink(float factor)const`](../../src/skill_icons.hpp#L22) | Rescale local artwork around its origin. |
| [`UI::Point skill_art::Pen::at(V p,U c)const`](../../src/skill_icons.hpp#L23) | Transfer a grid point and color to a UI vertex. |
| [`float skill_art::Pen::feather()const`](../../src/skill_icons.hpp#L27) | Compute a scale-aware edge width. |
| [`void skill_art::Pen::dotAt(V center,float radius,U c)const`](../../src/skill_icons.hpp#L30) | Place a filled dot at a local point. |
| [`void skill_art::Pen::edge(V a,V b,V outward,U c)const`](../../src/skill_icons.hpp#L34) | Fade an outer polygon edge to transparency. |
| [`static float skill_art::Pen::side(V a,V b,V p)`](../../src/skill_icons.hpp#L38) | Evaluate the oriented triangle area determinant. |
| [`void skill_art::Pen::fill(U c,std::initializer_list<V> path)const`](../../src/skill_icons.hpp#L43) | Ear-clip a simple polygon of 3–32 points with either winding. |
| [`void skill_art::Pen::sweep(U c,V center,float start,float end,float r0,float r1,float w0,float w1)const`](../../src/skill_icons.hpp#L80) | Build an antialiased angular stroke with interpolated radius and width. |
| [`Pen skill_art::Pen::move(float a,float b)const`](../../src/skill_icons.hpp#L98) | Translate the pen origin in the local frame. |
| [`void skill_art::Pen::bar(U c,V a,V b,float width)const`](../../src/skill_icons.hpp#L102) | Stroke a straight segment with a chosen width. |
| [`void skill_art::Pen::ring(U c,float radius,float width)const`](../../src/skill_icons.hpp#L106) | Draw a full circular stroke. |
| [`void skill_art::Pen::diamond(U c,float r,float h)const`](../../src/skill_icons.hpp#L107) | Fill a diamond centered on the requested point. |
| [`void skill_art::Pen::star(U c,V center,float r)const`](../../src/skill_icons.hpp#L108) | Generate a pointed star motif. |
| [`inline void skill_art::drop(const Pen& p,U c)`](../../src/skill_icons.hpp#L115) | Place a droplet silhouette for liquid attacks. |
| [`inline void skill_art::flame(const Pen& p,U c)`](../../src/skill_icons.hpp#L119) | Layer flame contours into a fire emblem. |
| [`inline void skill_art::bolt(const Pen& p,U c)`](../../src/skill_icons.hpp#L124) | Form a lightning strike from angular segments. |
| [`inline void skill_art::wheel(const Pen& p,U c,U hub)`](../../src/skill_icons.hpp#L129) | Build a wheel motif for rolling attacks. |
| [`inline void skill_art::quill(const Pen& p,U c)`](../../src/skill_icons.hpp#L134) | Draw a pointed quill for spine and feather weapons. |
| [`inline void skill_art::eye(const Pen& p,U c,U pupil)`](../../src/skill_icons.hpp#L137) | Compose a stylized eye and pupil. |
| [`inline void skill_art::arrow(const Pen& p,U c)`](../../src/skill_icons.hpp#L145) | Place a directional projectile glyph. |
| [`inline void skill_art::snow(const Pen& p,U c,U hub)`](../../src/skill_icons.hpp#L148) | Arrange radial frost branches. |
| [`inline void skill_art::paw(const Pen& p,U pad,U toes)`](../../src/skill_icons.hpp#L156) | Combine a pad and toes into a paw print. |
| [`inline void skill_art::feather(const Pen& p,U c)`](../../src/skill_icons.hpp#L163) | Draw the feather emblem in the pen’s frame. |
| [`inline void skill_art::rocket(const Pen& p,U hull,U fire)`](../../src/skill_icons.hpp#L168) | Compose a missile silhouette. |
| [`inline void skill_art::shield(const Pen& p,U border,U heart)`](../../src/skill_icons.hpp#L173) | Fill the armor or defense crest. |
| [`inline void skill_art::heart(const Pen& p,U c)`](../../src/skill_icons.hpp#L178) | Render a heart-shaped motif. |
| [`inline void skill_art::lantern(const Pen& p,U c,U flameTint)`](../../src/skill_icons.hpp#L182) | Draw the lantern outline and luminous center. |
| [`inline void skill_art::yarn(const Pen& p,U c,U thread)`](../../src/skill_icons.hpp#L189) | Build a ball of yarn from overlapping strokes. |
| [`inline void skill_art::primary(const Pen& p,int hero,U ink,U accent)`](../../src/skill_icons.hpp#L195) | Select the hero’s primary icon path. |
| [`inline void skill_art::secondary(const Pen& p,int hero,U ink,U accent)`](../../src/skill_icons.hpp#L397) | Select the hero’s secondary icon path. |
| [`inline void skill_art::ultimate(const Pen& p,int hero,U ink,U accent)`](../../src/skill_icons.hpp#L614) | Select the hero’s ultimate emblem. |
| [`inline void skill_art::trait(const Pen& p,int cls,U ink,U accent)`](../../src/skill_icons.hpp#L806) | Draw the class-shared trait icon. |
| [`inline void skillIcon(UI& u,int model,int slot,float x,float y,float r,U color,U accent)`](../../src/skill_icons.hpp#L860) | Validate model and slot, establish the grid scale and dispatch the correct icon family. |
