// Regressions from the gameplay review of e046b6a. The first nine checks are
// the review's own. The rest cover how each fix behaves around its edges.
// The roof, nest and chase checks load the apartment. The guide check needs
// SDL2 offscreen OpenGL. The save checks write to a temporary profile.
#include "game.hpp"
#include "combat_fixture.hpp"
#include "room_fixture.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

namespace {
using combat::dt;
using combat::require;
namespace fs = std::filesystem;

void input(Game& game, int code, bool down) {
    Event e{};
    e.time = U(game.run.ticks * 1000 / tickRate);
    if (code >= 512) {
        e.type = down ? 0x401 : 0x402;
        e.button.id = B(code - 512);
    } else {
        e.type = down ? 0x300 : 0x301;
        e.key.scan = code;
    }
    game.input(nullptr, e);
}

void key(Game& game, int code) {
    input(game, code, true);
    input(game, code, false);
}

void advance(Game& g, int ticks) {
    for (int i = 0; i < ticks; ++i) g.tick(dt, 0, 0, false);
}

void clearActors(Fauna& f) {
    for (auto& a : f.actors) {
        a = {};
        a.state = Critter::Down;
    }
}

void place(Fauna& f, int species, V feet) {
    auto& a = f.actors[species];
    a.spawned = true;
    a.hp = f.maxHP;
    a.home = a.feet = feet;
    a.turn = 1;
    f.enter(species, Critter::Rest);
}

struct Scene {
    Renderer renderer;
    std::unique_ptr<Game> game;
    explicit Scene(int hero = 0) {
        renderer.room = combat::floorArena();
        game = std::make_unique<Game>(renderer);
        Game& g = *game;
        g.beginRun(true, 1, 311);
        require(g.equip(hero, 100, 100, true), "Hero setup failed");
        g.m.teleport({0, 0, g.m.radius});
        g.captured = true;
        clearActors(g.fauna);
    }
};

// Hard, default Cindercrest, default coffee table. Use actual abilities,
// flight controls and clock. No teleports, geometry edits or forced AI state.
void rooftop(bool kitchenEdge) {
    Renderer r;
    r.room = loadRoom();
    auto game = std::make_unique<Game>(r);
    Game& g = *game;
    require(g.equip(0, 100, 100, true), "Could not equip Cindercrest");
    g.beginRun(true, 2, 311);
    g.captured = true;
    auto press = [&](int action, bool down) {
        input(g, g.prefs.keys[action], down);
    };
    Event up{};
    up.type = 0x400;
    up.motion.dy = -2000;
    g.input(nullptr, up);
    advance(g, 5);
    press(ClassTrait, true);
    press(ClassTrait, false);
    for (int i = 0; i < 4; ++i) {
        press(Primary, true);
        advance(g, 5 + int(std::ceil(roster[0].wind*tickRate)));
        press(Primary, false);
        advance(g, 17);
    }
    press(Jump, true);
    advance(g, 8);
    press(Jump, false);
    advance(g, 10);
    press(Jump, true);
    for (int i = 0; i < 330 && g.m.pose.center.z < 2.22f; ++i)
        g.tick(dt, 0, 0, true);
    press(Hover, true);
    for (int i = 0; i < 80; ++i) g.tick(dt, -1, 0, true);
    press(Hover, false);
    press(Jump, false);
    advance(g, tickRate);
    if (kitchenEdge) {
        // Continue backward across the seam, then land at the kitchen perimeter.
        const auto back = [&](int ticks) {
            for (int i = 0; i < ticks && g.page == Play; ++i) g.tick(dt, -1, 0, true);
        };
        back(5*tickRate);
        press(Jump, true);
        back(8);
        press(Jump, false);
        back(10);
        press(Jump, true);
        back(60);
        press(Hover, true);
        back(180);
        press(Hover, false);
        press(Jump, false);
        advance(g, tickRate);
        std::printf("  Kitchen approach x=%.4f, y=%.4f\n", g.m.pose.center.x, g.m.pose.center.y);
    }
    std::printf("  Landed at z=%.4f m after %.2f s\n", g.m.pose.center.z, g.run.ticks*dt);
    if (g.m.pose.center.z < 2.16f || !g.run.ranked) return;
    const auto& stats = g.fauna.pace.stats;
    advance(g, 1200*tickRate);
    std::printf("  Hard seed 311, HP=%d, dispatches=%d, attacks=%d, ranked=%d\n",
                g.fauna.health, stats.dispatches, stats.attacks, int(g.run.ranked));
    require(!g.run.ranked || g.page != Play || g.m.pose.center.z < 2.16f ||
            stats.attacks || stats.contactSeconds > 0,
            "A rooftop should not provide two uncontested days of ranked Survival");
}

// Axis-aligned panels with the supplied corner as the minimum point.
void panel(Room& room, V p, V a, V b) {
    const auto base = static_cast<unsigned>(room.pos.size());
    room.pieces.push_back({p, p+a+b, {}, int(room.pieces.size()), 1, int(room.idx.size()), 6});
    room.pos.insert(room.pos.end(), {p, p+a, p+a+b, p+b});
    for (int id : {0,1,2,0,2,3}) room.idx.push_back(base + id);
}

void cover() {
    // Extend the protected-wall case from tests/combat_test.cpp to secondaries.
    Room room = combat::floorArena();
    panel(room, {.05f,-1,0}, {0,2,0}, {0,0,1});
    Motion m(room);
    m.teleport(combat::Z * m.radius);
    Fauna f(m);
    Damage d(room);
    d.motion = &m;
    d.fauna = &f;
    int leaks = 0;
    for (int hero = 0; hero < heroCount; ++hero) {
        d.repair();
        f.start(2, 13);
        clearActors(f);
        place(f, combat::ant, {.08f,0,.000036f});
        m.pose.facing = combat::X;
        const V eye = m.pose.center - combat::X*.035f + combat::Z*.01155f;
        const V forward = unit(f.center(combat::ant) - eye);
        const V right = unit(cross(combat::X, combat::Z));
        const Camera camera{eye, right, cross(right, forward), forward};
        require(f.blocked(m.pose.center, f.center(combat::ant)) &&
                d.targetRay(eye, forward, 1).piece == 1, "Fixture needs cover");
        d.attack(hero, true, camera, m.pose, 1, m.radius);
        for (int i = 0; i < tickRate; ++i) d.step(dt);
        const int lost = f.maxHP - f.actors[combat::ant].hp;
        if (lost) {
            ++leaks;
            std::printf("  %s dealt %d damage through the wall\n", roster[hero].name, lost);
        }
    }
    require(!leaks, "Protected wall should stop secondary hits");
}

void staleShot() {
    Scene scene(classMember(AlienClass, 0));
    auto& g = *scene.game;
    auto fire = [&] { key(g, 515); }; // Right mouse button
    fire();
    advance(g, secondaryTicks - 12);
    fire();                         // Inside the 150 ms buffer.
    advance(g, 12);
    require(g.run.skills.secondary == 0, "Expected cooldown boundary");
    fire();                         // A new press before the next tick.
    advance(g, 2);
    key(g, g.prefs.keys[ClassTrait]);
    require(g.fauna.cloaked, "Veil did not activate");
    advance(g, secondaryTicks);
    std::printf("  After 1 s idle, cloaked=%d and cooldown=%d ticks\n",
                int(g.fauna.cloaked), g.run.skills.secondary);
    require(g.fauna.cloaked && !g.run.skills.secondary,
            "A fresh secondary must consume the old buffered input");
}

void rankedCast() {
    for (int growth : {0, 10}) {
        Scene scene;
        auto& g = *scene.game;
        advance(g, tickRate);
        place(g.fauna, combat::ant, {.25f,0,.000036f});
        key(g, g.prefs.keys[Characters]);
        for (int i = 0; i < growth; ++i) key(g, 48); // ]
        // SDL can deliver Enter, X and C in one batch between simulation ticks.
        key(g, 40);
        key(g, g.prefs.keys[Ultimate]);
        key(g, g.prefs.keys[Characters]);
        int damage = g.fauna.maxHP - g.fauna.actors[combat::ant].hp;
        for (int i = 0; i < growth; ++i) key(g, 47); // [
        key(g, 40);
        require(g.standardBody() && g.page == Play, "Default body must be restored");
        advance(g, tickRate);
        g.fauna.health = 0;
        advance(g, 1);
        std::printf("  Body %d%%, damage %d, new best %d\n", 100 + 10*growth, damage, int(g.newRecord));
        if (!growth) require(g.newRecord && !damage, "Standard-body control case failed");
        else require(!damage || (!g.newRecord && !g.prefs.records[1]),
                     "A custom-size hit must not qualify for a standard record");
    }
}

void failedSave() {
    std::string name = (fs::temp_directory_path() / "hr-review-XXXXXX").string();
    require(mkdtemp(name.data()) != nullptr, "Could not isolate profile");
    struct Cleanup {
        fs::path dir;
        ~Cleanup() { std::error_code ec; fs::remove_all(dir, ec); }
    } clean{fs::absolute(name)};
    const auto folder = clean.dir / "profile";
    require(setenv("XDG_CONFIG_HOME", folder.c_str(), 1) == 0, "Could not redirect profile");
    Scene scene;
    Game& g = *scene.game;
    g.persist = true;
    g.prefs.records[1] = 5;
    require(g.flushSettings(), "Initial save failed");
    fs::rename(folder, clean.dir / "previous");
    std::ofstream(folder) << "Temporarily unavailable";
    g.run.ticks = 10*tickRate;
    g.fauna.health = 0;
    advance(g, 1);
    require(g.page == GameOver && g.prefs.records[1] == 10, "Expected a new record");
    std::printf("  At defeat, new best=%d, pending save=%d, notice time=%.1f s\n",
                int(g.newRecord), int(g.unsaved), g.noticeTime);
    fs::remove(folder);
    fs::rename(clean.dir / "previous", folder);
    g.settleSettings(2.f);
    if (g.unsaved) g.flushSettings();   // Normal exit path in src/main.cpp.
    Settings loaded;
    require(loaded.load(), "Restored profile is missing");
    std::printf("  Reloaded best %d s, expected 10 s\n", loaded.records[1]);
    require(loaded.records[1] == 10, "Retry the personal best after a transient save failure");
}

void nestRefill() {
    // Break the desk under the jumping spider's nest using Cindercrest.
    Room room = loadRoom();
    constexpr int spider = 8;
    const V home = wildlife[spider].home;
    {
        Motion shooter(room);
        Damage damage(room);
        damage.motion = &shooter;
        shooter.teleport({home.x-.04f, home.y, .920f});
        shooter.look(1.57079633f+1.245f, -1.55f);
        shooter.aim(0);
        shooter.pose.charge = 1;
        for (int i = 0; i < 4; ++i)
            damage.attack(0, false, shooter.camera, shooter.pose, shooter.size, shooter.radius);
        require(damage.durability(2180) == 0, "Failed to remove desk support");
    }
    Motion m(room);
    m.teleport({home.x-.05f, home.y, m.radius});
    m.look(1.57079633f+1.245f, -.14f);
    m.aim(0);
    require(m.canMaterialize(), "Player intersects scenery");
    Fauna f(m);
    f.start(2, 1234);
    f.morning(300);
    f.updatePacing(2, 500);
    clearActors(f);
    auto& a = f.actors[spider];
    a.spawned = true;
    f.enter(spider, Critter::Down);
    a.age = a.delay;
    f.pace.nextLead = f.pace.nextWave = f.pace.age;
    f.pressureWave(dt, 0, false);
    require(f.pace.nextWave > f.pace.age, "Wave did not run");
    if (a.hp) {
        const float actual = len(a.feet - m.pose.center);
        const bool visible = dot(unit(f.center(spider) - m.camera.eye), m.camera.forward) > .57f &&
                             !f.blocked(m.camera.eye, f.center(spider));
        std::printf("  Nest %.3f m away, actual spawn %.3f m away, visible=%d\n",
                    len(home - m.pose.center), actual, int(visible));
        require(actual >= .48f && !visible, "Check distance and visibility at the resolved spawn");
    }
}

void wallChase() {
    Room room = loadRoom();
    Motion m(room);
    Fauna f(m);
    f.start(2, 1234);
    f.morning(300);
    m.look(1.57079633f+1.245f, 0);
    m.teleport({.42f,.27f,m.radius});
    m.toggleGrip();
    for (int i = 0; i < 80 && m.pose.center.z < .048f; ++i) m.step(dt, 1, 0, false, false);
    for (int i = 0; i < 48; ++i) m.step(dt, 0, 0, false, false);
    require(m.grip && m.pose.up.x < -.99f, "Could not grip the wall");
    f.previous = m.pose.center;
    clearActors(f);
    place(f, 0, {.42f,.27f,.000036f}); // Ant
    place(f, 1, {.42f,.27f,.000036f}); // Cockroach
    place(f, 11, {1.8f,.34f,.44f});   // Available flyer
    for (int i = 0; i < 150*tickRate; ++i) {
        m.step(dt, 0, 0, false, false);
        f.updatePacing(0, 130 + i*dt);
        f.step(dt, 0);
    }
    const auto& stats = f.pace.stats;
    std::printf("  150 s of wall grip, attacks=%d, dispatches=%d, pressure=%.2f\n",
                stats.attacks, stats.dispatches, f.director.pressure);
    const bool stalled = f.actors[0].state == Critter::Chase && f.actors[1].state == Critter::Chase;
    require(!stalled || stats.attacks || stats.dispatches,
            "Two stalled ground pursuers should eventually attack, disengage or allow help");
}

void consoleFullscreen() {
    Scene scene;
    Game& g = *scene.game;
    g.change(Console);
    bool before = g.fullscreen;
    key(g, 68);
    require(g.page == Console && before != g.fullscreen, "F11 should work in the console");
}

extern "C" void glGetIntegerv(U, int*);
void guideResize() {
    // The game uses the offscreen SDL driver in Linux integration tests.
    require(!setenv("SDL_VIDEODRIVER", "offscreen", 1), "Cannot select offscreen driver");
    if (SDL_Init(32) != 0) throw std::runtime_error(SDL_GetError());
    struct Display {
        Window* window = nullptr;
        void* context = nullptr;
        ~Display() {
            if (context) SDL_GL_DeleteContext(context);
            if (window) SDL_DestroyWindow(window);
            SDL_Quit();
        }
    } display;
    SDL_GL_SetAttribute(17, 3);
    SDL_GL_SetAttribute(18, 3);
    SDL_GL_SetAttribute(21, 1);
    display.window = SDL_CreateWindow("review", 0, 0, 640, 360, 2|8);
    if (!display.window) throw std::runtime_error(SDL_GetError());
    display.context = SDL_GL_CreateContext(display.window);
    if (!display.context) throw std::runtime_error(SDL_GetError());
    Scene scene;
    UI ui;
    ui.init();
    scene.game->change(ScareGuide);
    for (int w : {640, 1280}) {
        SDL_SetWindowSize(display.window, w, w*9/16);
        int width, height, viewport[4]{};
        SDL_GL_GetDrawableSize(display.window, &width, &height);
        require(width == w && height == w*9/16, "Driver did not resize the drawable");
        scene.game->paint(ui, 1.f/60, width, height);
        checkGl("Scare guide");
        glGetIntegerv(0x0BA2, viewport); // GL_VIEWPORT
        std::printf("  Drawable %dx%d, viewport %dx%d\n", width, height, viewport[2], viewport[3]);
        require(viewport[2] == width && viewport[3] == height,
                "The idle scare guide should follow window size changes");
    }
}
// Every roof panel that opens a way out also lets flyers follow, or stops the
// run from counting. An intact roof offers no route at all.
void roofPanels() {
    Room room = loadRoom();
    Motion m(room);
    Navigation nav;
    require(!nav.follows(room, {.5f,.3f,2.19f}), "Found a route through an intact roof");
    int open = 0, narrow = 0;
    for (int id = 0; id < int(room.pieces.size()); ++id) {
        auto& p = room.pieces[id];
        if (p.lo.z < 2.11f || p.hi.x-p.lo.x < .3f || p.hi.y-p.lo.y < .3f) continue;
        const V at{(p.lo.x+p.hi.x)*.5f, (p.lo.y+p.hi.y)*.5f, 2.2f};
        p.gone = true; ++room.revision;
        PathPlan path;
        if (nav.follows(room, at)) {
            ++open;
            require(nav.plan(room, {.5f,0,1.2f}, at, true, .04f, path), "Lost the route up");
            V last{.5f,0,1.2f};
            for (V q : path.points) {
                for (float t = 0; t <= 1; t += .01f)
                    require(nav.passable(room, mix(last, q, t)), "Roof route crosses a solid");
                last = q;
            }
            require(nav.plan(room, at, {.5f,0,1.2f}, true, .04f, path) &&
                    len(path.points.back()-V{.5f,0,1.2f}) < .1f, "No way back down");
        } else ++narrow;
        p.gone = false; ++room.revision;
    }
    std::printf("  %d panels let hunters follow, %d do not\n", open, narrow);
    require(open > 100, "Too few roof panels can be used");
}

// Panel 754 opens a slot beside the wall that is narrower than the grid.
void strandedPerch() {
    for (int tile : {754, 700}) {
        Renderer r;
        r.room = loadRoom();
        auto game = std::make_unique<Game>(r);
        Game& g = *game;
        g.beginRun(true, 1, 311);
        clearActors(g.fauna);
        auto& p = r.room.pieces[tile];
        require(p.lo.z > 2.11f, "Expected a roof panel");
        p.gone = true; ++r.room.revision;
        g.m.teleport({p.lo.x-.08f, (std::max(p.lo.y,-1.42f)+p.hi.y)*.5f, 2.19f});
        advance(g, 2*tickRate);
        const bool follow = g.fauna.follows(g.m.pose.center);
        Navigation fresh;
        require(fresh.follows(r.room, g.m.pose.center) == follow,
                "A grid loaded after a breach should find the same route");
        require(g.m.pose.center.z > 2.16f && g.run.ranked && follow == (tile == 700),
                "Unexpected start on the roof");
        require(follow || (g.run.stranded && g.noticeTime > 0), "No warning before losing the rank");
        advance(g, outsideTicks);
        std::printf("  Panel %d, route=%d, ranked=%d after %.0f s\n", tile, int(follow),
                    int(g.run.ranked), g.run.ticks*dt);
        require(g.run.ranked == follow, "Rank should depend on whether hunters can follow");
    }
}

// Cover is judged when a pulse lands. Break the wall in between and it passes.
void coverTiming() {
    for (bool broken : {false, true}) {
        Room room = combat::floorArena();
        panel(room, {.05f,-1,0}, {0,2,0}, {0,0,1});
        Motion m(room);
        m.teleport(combat::Z * m.radius);
        Fauna f(m);
        Damage d(room);
        d.motion = &m; d.fauna = &f;
        f.start(2, 13);
        clearActors(f);
        place(f, combat::ant, {.08f,0,.000036f});
        m.pose.facing = combat::X;
        const V eye = m.pose.center - combat::X*.035f + combat::Z*.01155f;
        const V forward = unit(f.center(combat::ant) - eye);
        const V right = unit(cross(combat::X, combat::Z));
        const Camera camera{eye, right, cross(right, forward), forward};
        d.attack(2, true, camera, m.pose, 1, m.radius); // Mireglass, all pulses delayed
        require(f.actors[combat::ant].hp == f.maxHP, "Expected a delayed hit");
        if (broken) { room.pieces[1].gone = true; ++room.revision; }
        for (int i = 0; i < tickRate; ++i) d.step(dt);
        const int lost = f.maxHP - f.actors[combat::ant].hp;
        std::printf("  Wall %s, damage %d\n", broken ? "broken in flight" : "intact", lost);
        require((lost > 0) == broken, "Cover must be judged at impact time");
    }
}

// No basic attack may hurt an animal that is wholly behind a wall or ceiling,
// from any distance, including pressed against it.
void coverSweep() {
    int cases = 0, leaks = 0;
    for (bool secondary : {false, true}) for (bool ceiling : {false, true})
    for (int hero = 0; hero < heroCount; ++hero)
    for (float gap : {.0045f, .012f, .03f, .05f}) for (float behind : {.01f, .03f}) {
        Room room = combat::floorArena();
        Motion m(room);
        const float top = m.radius + gap;
        if (ceiling) panel(room, {-1,-1,top}, {2,0,0}, {0,2,0});
        else panel(room, {gap,-1,0}, {0,2,0}, {0,0,1});
        Motion player(room);
        player.teleport(combat::Z * player.radius);
        Fauna f(player);
        Damage d(room);
        d.motion = &player; d.fauna = &f;
        f.start(2, 13);
        clearActors(f);
        place(f, combat::ant, ceiling ? V{.004f,0,top+behind} : V{gap+behind,0,.000036f});
        player.pose.facing = combat::X;
        const V eye = player.pose.center - combat::X*.0035f + combat::Z*.001f;
        const V forward = unit(combat::X - combat::Z*.02f);
        const V right = unit(cross(combat::X, combat::Z));
        const Camera camera{eye, right, cross(right, forward), forward};
        require(f.blocked(player.pose.center, f.center(combat::ant)), "Sweep needs cover");
        d.attack(hero, secondary, camera, player.pose, 1, player.radius);
        for (int i = 0; i < tickRate; ++i) d.step(dt);
        ++cases;
        if (f.actors[combat::ant].hp < f.maxHP) {
            ++leaks;
            std::printf("  %s %s passed a %s %.1f mm away\n", roster[hero].name,
                        secondary ? "secondary" : "primary", ceiling ? "ceiling" : "wall", gap*1000);
        }
    }
    std::printf("  %d attacks against cover\n", cases);
    require(!leaks, "An attack passed through cover");
}

// Veil pressed while a shot is still buffered. The newest input wins.
void veilDropsBuffer() {
    Scene scene(classMember(AlienClass, 0));
    auto& g = *scene.game;
    key(g, 515);
    advance(g, secondaryTicks - 12);
    key(g, 515);
    key(g, g.prefs.keys[ClassTrait]);
    advance(g, tickRate);
    require(g.fauna.cloaked && !g.run.skills.secondary, "A waiting shot broke the Veil");
}

// Keep the best through menus, retry quietly, and recover without an exit.
void saveBackoff() {
    std::string name = (fs::temp_directory_path() / "hr-retry-XXXXXX").string();
    require(mkdtemp(name.data()) != nullptr, "Could not isolate profile");
    struct Cleanup {
        fs::path dir;
        ~Cleanup() { std::error_code ec; fs::remove_all(dir, ec); }
    } clean{fs::absolute(name)};
    const auto folder = clean.dir / "profile";
    require(setenv("XDG_CONFIG_HOME", folder.c_str(), 1) == 0, "Could not redirect profile");
    std::ofstream(folder) << "Unavailable";
    Scene scene;
    Game& g = *scene.game;
    g.persist = true;
    g.run.ticks = 10*tickRate;
    g.fauna.health = 0;
    advance(g, 1);
    require(g.newRecord && g.unsaved && g.saveFailed, "Expected a failed save");
    int attempts = 0;
    float before = g.saveDelay;
    for (int i = 0; i < 10*60; ++i) {
        g.settleSettings(1.f/60);
        attempts += g.saveDelay > before;
        before = g.saveDelay;
    }
    require(attempts >= 4 && attempts <= 5, "Retries should be two seconds apart");
    g.change(Title);
    require(g.unsaved && g.saveFailed, "A page change dropped the pending save");
    fs::remove(folder);
    for (int i = 0; i < 130; ++i) g.settleSettings(1.f/60);
    Settings loaded;
    require(!g.unsaved && !g.saveFailed && loaded.load() && loaded.records[1] == 10,
            "The next retry should save the best");
}

// Giving up needs a player who stays put. One who keeps moving is still
// hunted, and one who leaves the perch is hunted again.
void chaseMoves(bool dropOnly) {
    Room room = loadRoom();
    Motion m(room);
    Fauna f(m);
    f.start(2, 1234);
    f.morning(300);
    m.look(1.57079633f+1.245f, 0);
    m.teleport({.42f,.27f,m.radius});
    m.toggleGrip();
    for (int i = 0; i < 80 && m.pose.center.z < .048f; ++i) m.step(dt, 1, 0, false, false);
    for (int i = 0; i < 48; ++i) m.step(dt, 0, 0, false, false);
    require(m.grip, "Could not grip the wall");
    f.previous = m.pose.center;
    clearActors(f);
    place(f, 0, {.42f,.27f,.000036f});
    f.actors[0].hp = f.maxHP;
    int gave = -1;
    int i = 0;
    for (; i < 40*tickRate && gave < 0; ++i) {
        m.step(dt, 0, 0, false, false);
        f.updatePacing(0, 130 + i*dt);
        f.step(dt, 0);
        if (f.actors[0].foiled > 0) gave = i;
    }
    require(gave > 4*tickRate, "Gave up too soon or never");
    m.toggleGrip();
    // A short drop can put the player within biting distance of the ant.
    if (!dropOnly) m.teleport({.42f,.17f,m.radius});
    int inReach = 0;
    int again = -1;
    for (int j = 0; j < 10*tickRate && again < 0; ++j) {
        m.step(dt, 0, 0, false, false);
        f.updatePacing(0, 130 + (i+j)*dt);
        f.step(dt, 0);
        if (f.actors[0].visible && len(f.center(0)-m.pose.center) < f.reach(0)) ++inReach;
        const auto s = f.actors[0].state;
        if (s == Critter::Chase || s == Critter::Attack) again = j;
    }
    std::printf("  Gave up after %.1f s, visible in reach for %.2f s before reacquiring or timeout\n",
                gave*dt, inReach*dt);
    require(again >= 0, "Ignored a player who came back into reach");
}

// The profile is already inaccessible at startup, then returns before the retry.
void restoredProfile(int seconds) {
    std::string name = (fs::temp_directory_path() / "hr-restore-XXXXXX").string();
    require(mkdtemp(name.data()) != nullptr, "Could not isolate profile");
    struct Cleanup {
        fs::path dir;
        std::string previous;
        bool hadXdg;
        ~Cleanup() {
            if (hadXdg) setenv("XDG_CONFIG_HOME", previous.c_str(), 1);
            else unsetenv("XDG_CONFIG_HOME");
            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    };
    const char* old = std::getenv("XDG_CONFIG_HOME");
    Cleanup clean{fs::absolute(name), old ? old : "", old != nullptr};
    const auto folder = clean.dir / "profile";
    require(setenv("XDG_CONFIG_HOME", folder.c_str(), 1) == 0, "Could not redirect profile");
    Settings prior;
    prior.records[1] = 100;
    prior.records[2] = 54;
    prior.sensitivity = 112;
    prior.model = 9;
    require(prior.save(), "Cannot seed profile");
    fs::rename(folder, clean.dir / "previous");
    std::ofstream(folder) << "Unavailable";
    Scene scene;
    Game& g = *scene.game;
    require(!g.prefs.load(), "Expected a failed profile read at startup");
    g.persist = true;
    g.prefs.music = 0;
    g.run.ticks = seconds*tickRate;
    g.fauna.health = 0;
    advance(g, 1);
    require(g.page == GameOver && g.newRecord && g.unsaved, "Expected a pending record");
    fs::remove(folder);
    fs::rename(clean.dir / "previous", folder);
    g.settleSettings(2.f);
    Settings loaded;
    require(loaded.load(), "Restored profile no longer readable");
    std::printf("  Medium 100 -> %d, Hard 54 -> %d\n", loaded.records[1], loaded.records[2]);
    require(!g.unsaved && loaded.records[1] == std::max(100, seconds) && loaded.records[2] == 54,
            "A retry should keep the higher record on each difficulty");
    require(g.newRecord == (seconds > 100), "Incorrect record badge after recovery");
    require(loaded.sensitivity == 112 && loaded.model == 9 && loaded.music == 0,
            "Keep both recovered preferences and local edits");
    require(g.prefs.model == 0, "Recovery changed the live hero");
    g.prefs.music = 40;
    require(g.flushSettings() && loaded.load() && loaded.music == 40 && loaded.model == 9,
            "Later edits should retain the recovered profile");
}

// Keep the ceiling just beyond the cage, or put a chain target behind a wall.
void voltaCover(bool cage, bool prop, bool breakWall = false) {
    Room room = combat::floorArena();
    constexpr float top = .0543f;
    if (cage) panel(room, {-1,-1,top}, {2,0,0}, {0,2,0});
    else {
        panel(room, {.05f,-1,0}, {0,2,0}, {0,0,1});
        if (prop) {
            panel(room, {.18f,-.05f,0}, {0,.1f,0}, {0,0,.03f});
            room.pieces.back().flags = 0;
            // The farther, visible object should win over the nearer, occluded one.
            panel(room, {-.12f,-.05f,0}, {0,.1f,0}, {0,0,.03f});
            room.pieces.back().flags = 0;
        }
    }
    Motion m(room);
    m.teleport(combat::Z*m.radius);
    Fauna f(m);
    Damage d(room);
    d.motion = &m;
    d.fauna = &f;
    f.start(2, 13);
    clearActors(f);
    if (prop) place(f, 1, {-.10f,0,.000036f});
    place(f, combat::ant, cage ? V{.118f,0,top+.010f} : V{.16f,0,.000036f});
    m.pose.facing = combat::X;
    const V eye = m.pose.center - combat::X*.035f + combat::Z*.01155f;
    const V forward = cage ? combat::X : unit(f.center(combat::ant)-eye);
    const V right = unit(cross(combat::X, combat::Z));
    const Camera camera{eye, right, cross(right, forward), forward};
    require(f.blocked(m.pose.center, f.center(combat::ant)), "Missing cover");
    if (!cage) require(d.targetRay(eye, forward, 1).piece == 1, "Expected to aim at the wall");
    d.attack(9, cage, camera, m.pose, 1, m.radius);
    for (int i = 0; i < 8; ++i) d.step(dt);
    require(f.actors[combat::ant].hp == f.maxHP, "Damage before the first hop");
    if (breakWall) { room.pieces[1].gone = true; ++room.revision; }
    for (int i = 8; i < tickRate; ++i) d.step(dt);
    const int lost = f.maxHP - f.actors[combat::ant].hp;
    if (breakWall) {
        require(lost == 20, "The opening should allow the next hop through");
        return;
    }
    if (prop) require(f.maxHP - f.actors[1].hp == 20, "Chain skipped a visible alternative");
    require(!room.pieces[1].gone && f.blocked(m.pose.center, f.center(combat::ant)),
            "Expected intact cover after impact");
    std::printf("  %s, breakable prop=%d, damage=%d\n", cage ? "Tesla cage" : "Chain bolt",
                int(prop), lost);
    require(!lost, "Volta damaged a target behind intact cover");
}

// Observe what the HUD actually draws with and without an active warning.
void hoverWarning() {
    Renderer r;
    r.room = loadRoom();
    auto game = std::make_unique<Game>(r);
    Game& g = *game;
    require(g.equip(classMember(FantasyClass, 0), 100, 100, true), "Cannot equip Solwing");
    g.beginRun(true, 1, 311);
    clearActors(g.fauna);
    auto& p = r.room.pieces[754];
    p.gone = true;
    ++r.room.revision;
    g.m.teleport({p.lo.x-.08f, (std::max(p.lo.y,-1.42f)+p.hi.y)*.5f, 2.19f});
    g.useTrait();
    g.jumpDown = g.allowThrust = g.hoverDown = true;
    g.pressedFor = .2f;
    advance(g, 5*tickRate); // Even after ordinary popup text would have expired.
    require(g.m.flying && g.run.stranded && g.run.ranked, "Expected to hover above a narrow slot");
    UI ui;
    std::ifstream widths("assets/widths.bin", std::ios::binary);
    require(bool(widths.read(reinterpret_cast<char*>(ui.widths), sizeof(ui.widths))), "Missing font widths");
    ui.meters(g, 640, 360);
    const auto warned = ui.v;
    g.run.stranded = false;
    g.run.outside = 0;
    g.noticeTime = 0;
    g.note.clear();
    ui.v.clear();
    ui.meters(g, 640, 360);
    const auto same = [](const UI::Point& a, const UI::Point& b) {
        return a.x == b.x && a.y == b.y && a.u == b.u && a.v == b.v && a.c == b.c;
    };
    require(!std::equal(warned.begin(), warned.end(), ui.v.begin(), ui.v.end(), same),
            "HUD is unchanged by the rank warning while flying");
}
} // namespace

int main() {
    int failures = 0;
    const auto run = [&](const char* name, void (*test)()) {
        try {
            test();
            std::printf("PASS  %s\n", name);
        } catch (const std::exception& e) {
            ++failures;
            std::printf("FAIL  %s  %s\n", name, e.what());
        }
    };
    run("Ranked rooftop", [] { rooftop(false); });
    run("Secondary cover", cover);
    run("Buffered secondary", staleShot);
    run("Record eligibility", rankedCast);
    run("Record persistence", failedSave);
    run("Nest refill", nestRefill);
    run("Chase progress", wallChase);
    run("Console shortcut", consoleFullscreen);
    run("Scare guide resize", guideResize);
    run("Roof panels", roofPanels);
    run("Stranded perch", strandedPerch);
    run("Cover timing", coverTiming);
    run("Cover sweep", coverSweep);
    run("Veil drops buffer", veilDropsBuffer);
    run("Save backoff", saveBackoff);
    run("Chase after a stall", [] { chaseMoves(false); });
    run("Restored profile", [] { restoredProfile(10); restoredProfile(160); });
    run("Kitchen roof edge", [] { rooftop(true); });
    run("Short drop after a stall", [] { chaseMoves(true); });
    run("Chain bolt through a wall", [] {
        voltaCover(false, false);
        voltaCover(false, true);
        voltaCover(false, true, true);
    });
    run("Tesla cage near a ceiling", [] { voltaCover(true, false); });
    run("Rank warning during hover", hoverWarning);
    std::printf("%d checks failed\n", failures);
    return failures ? 1 : 0;
}
