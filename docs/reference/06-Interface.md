# Interface and menus

[Source guide](../../01-Source-Code-Deep-Dive.md) · [All systems](README.md)

[ui.cpp](#uicpp) · [title_accent.hpp](#title_accenthpp) · [title.cpp](#titlecpp) · [panel.cpp](#panelcpp) · [selection.cpp](#selectioncpp) · [guide.cpp](#guidecpp) · [instruments.hpp](#instrumentshpp) · [vitals.cpp](#vitalscpp) · [attack_hints.hpp](#attack_hintshpp) · [skill_icons.hpp](#skill_iconshpp)

## ui.cpp

[Read the file](../../src/ui.cpp)

| Definition | Role |
|---|---|
| [`string upper(string s)`](../../src/ui.cpp#L8) | Uppercase area and menu labels. |
| [`string zone(V p)`](../../src/ui.cpp#L9) | Classify the player’s world position, including the distinction between a tabletop and its underside. |

**[`struct FloorPlan`](../../src/ui.cpp#L25)**

A shared north-up floor survey for the full map and the Exploration HUD.

| Definition | Role |
|---|---|
| [`float FloorPlan::height()const`](../../src/ui.cpp#L27) | Keep the survey’s 16 to 9 aspect ratio. |
| [`float FloorPlan::metres(float distance)const`](../../src/ui.cpp#L28) | Scale distances to a map width spanning 8.5 metres. |
| [`V FloorPlan::project(V p)const`](../../src/ui.cpp#L29) | Center the survey and invert world Y for screen coordinates. |
| [`void FloorPlan::draw(UI& ui,U tint)const`](../../src/ui.cpp#L32) | Select the floor-plan texture with negative horizontal UVs. |
| [`void minimap(UI& ui,const Motion& motion,float pixelScale)`](../../src/ui.cpp#L39) | Project destinations and the camera heading, hiding pins that overlap the player. |
| [`void UI::disc(V p,float radius,U color,float pixelScale)`](../../src/ui.cpp#L94) | Draw a circular marker at the current display scale. |
| [`void UI::init()`](../../src/ui.cpp#L114) | Load atlas metrics, shaders and vertex buffers. |
| [`void UI::quad(Point a,Point b,Point c,Point d)`](../../src/ui.cpp#L119) | Append two triangles from four UI vertices. |
| [`void UI::rect(float x,float y,float X,float Y,U c)`](../../src/ui.cpp#L120) | Place a solid axis-aligned rectangle. |
| [`void UI::line(float x,float y,float X,float Y,float t,U c)`](../../src/ui.cpp#L123) | Expand a line into a strip of the specified width. |
| [`void UI::ring(float x,float y,float r,float t,U c,float part)`](../../src/ui.cpp#L127) | Tessellate a circular progress stroke. |
| [`float UI::length(const string& s,float size,int face)`](../../src/ui.cpp#L135) | Measure text using the atlas advance table. |
| [`float UI::text(const string& s,float x,float y,float size,U c,int face,int align,bool shadow)`](../../src/ui.cpp#L139) | Lay out glyphs with font, alignment and optional shadow. |
| [`void UI::badge(string key,float x,float y,bool on)`](../../src/ui.cpp#L154) | Draw a key hint with active or inactive styling. |
| [`void UI::draw(Game& g,int width,int height)`](../../src/ui.cpp#L157) | Choose the current page’s overlays, batch vertices and issue the interface draw. |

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
| [`std::string durationText(int seconds)`](../../src/title.cpp#L24) | Format a phase duration for display. |
| [`void cyclePanel(UI& u,Game& g,float x,float y)`](../../src/title.cpp#L29) | Draw the three schedule tracks and reset affordance. |
| [`void UI::title(Game& g,float x,float y)`](../../src/title.cpp#L80) | Render the title choices or Survival setup with the selected hero. |

## panel.cpp

[Read the file](../../src/panel.cpp)

| Definition | Role |
|---|---|
| [`void chevron(UI& u,float x,float y,float size,int direction,U c)`](../../src/panel.cpp#L10) | Draw a directional arrow from two strokes. |
| [`void pauseIcon(UI& u,int id,float x,float y,U c)`](../../src/panel.cpp#L15) | Select a pause-menu pictogram by row. |
| [`float keycap(UI& u,const string& key,float x,float y,U fill=keyFill,U fg=white)`](../../src/panel.cpp#L49) | Fit a label inside a measured key rectangle and return its width. |
| [`void pausePage(UI& u,Game& g,float x,float y)`](../../src/panel.cpp#L56) | Lay out resume, settings and navigation choices for the paused run. |
| [`void bindingsPage(UI& u,Game& g,float x,float y)`](../../src/panel.cpp#L107) | Render four sliders and the control remapping grid. |
| [`void paragraph(UI& u,string words,float x,float y,float maxWidth,int lines,float size,U c,int face=0)`](../../src/panel.cpp#L163) | Wrap text within a measured width and line limit. |
| [`void graphicsPage(UI& u,Game& g,float x,float y)`](../../src/panel.cpp#L182) | Display render, monitor, audio and adapter settings with their current values. |
| [`void UI::panel(Game& g,float x,float y)`](../../src/panel.cpp#L250) | Dispatch the active pause or configuration page. |

## selection.cpp

[Read the file](../../src/selection.cpp)

| Definition | Role |
|---|---|
| [`int firstMember(int id)`](../../src/selection.cpp#L9) | Clamp a five-row viewport about the candidate within the selected class. |
| [`U tint(V c)`](../../src/selection.cpp#L15) | Pack a float RGB accent into the UI color format. |
| [`void Game::selectClass(int index)`](../../src/selection.cpp#L17) | Select the equipped member of the requested class or its first member. |
| [`void Game::selectMember(int delta)`](../../src/selection.cpp#L21) | Wrap within the candidate’s class and update the preview. |
| [`void Game::selectClick(float x,float y)`](../../src/selection.cpp#L25) | Route character-list, model, action, scale and equipment clicks. |
| [`void UI::selectHero(Game& g,float x,float y)`](../../src/selection.cpp#L49) | Draw the class browser, preview, loadout, audition controls and equipment panel. |

## guide.cpp

[Read the file](../../src/guide.cpp)

| Definition | Role |
|---|---|
| [`string caps(string s)`](../../src/guide.cpp#L19) | Uppercase headings for the field guide. |
| [`string indexLabel(int i)`](../../src/guide.cpp#L23) | Display a zero-padded, one-based entry number. |
| [`const char* groupLabel(int i)`](../../src/guide.cpp#L24) | Choose the guide’s creature grouping from the stable wildlife ID. |
| [`void description(UI& u,const string& copy,float x,float y)`](../../src/guide.cpp#L38) | Wrap tactics or counterplay within the detail column. |
| [`void beetle(UI& u,float x,float y)`](../../src/guide.cpp#L51) | Draw the guide emblem with mirrored strokes. |
| [`void Game::guideStep(int delta)`](../../src/guide.cpp#L67) | Move the wildlife selection and restart the selected animation. |
| [`void Game::guideClick(float x,float y)`](../../src/guide.cpp#L72) | Interpret species rows, clip buttons and preview dragging. |
| [`void UI::guide(Game& g,float x,float y)`](../../src/guide.cpp#L88) | Render the wildlife list, animated specimen, measurements and counterplay. |
| [`void Game::previewScare(int id)`](../../src/guide.cpp#L169) | Start or cancel the isolated scare audition. |
| [`void Game::scareClick(float x,float y)`](../../src/guide.cpp#L175) | Route gallery selection and preview actions. |
| [`void UI::showcaseScares(Game& g,float x,float y)`](../../src/guide.cpp#L184) | Present the scare roster and playback controls. |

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
