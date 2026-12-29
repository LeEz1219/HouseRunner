#include "game.hpp"
#include "insignia.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

// The caller owns renderer and viewport lifetimes. The content root is set
// before loading the mesh, so all data is independent of the process cwd.
void Game::initialize(Window& win, const std::string& profileFile,
                      const std::string& gpuName, bool soundEnabled) {
    gpu = gpuName;
    sound = soundEnabled;
    persist = !profileFile.empty();
    prefs.profileFile = profileFile;
    const bool loaded = persist && prefs.load();
    prefs.sessionOnly();

    // Load once on the game thread, before any audio callbacks or play.
    Insignia::load();
    fauna.navigation.prepare(r.room);
    m.travel(initialLocation);
    fauna.onTravel();
    mode = explorationLight;
    stats = prefs.stats;
    fullscreen = prefs.fullscreen;
    vsync = prefs.vsync;
    muted.store(prefs.mute);
    r.quality = prefs.quality;
    r.aperture = prefs.blur ? .65f : 0.f;
    if (!equip(prefs.model, prefs.size, prefs.hitbox, true) &&
        !equip(prefs.model, 100, 100, true)) {
        throw std::runtime_error("Unable to place hero at coffee table");
    }
    // Let UE choose the window size on first launch. Render resolution
    // remains selectable independently of the editor's viewport size.
    resizeDisplay(loaded ? &win : nullptr);
    win.syncChanged = true;

    const bool wildlifeReady = audio.fauna.open("assets/fauna/wav");
    const bool scaresReady = audio.openScares("assets/horror/sounds");
    if(soundEnabled)audio.prepareImpacts();
    if (!wildlifeReady || !scaresReady)
        warning = "Some audio clips could not be loaded.";
    audio.levels(prefs.sfx, prefs.scares);
    audio.score.set(prefs.music, 0);
    run.start(false, 1, 1833);
    change(Title);
    if (prefs.preserve) {
        popup("Settings file unreadable. Defaults in use, records kept.");
        noticeTime = 6.f;
    }
}

// The controller feeds physical input and one wall-clock delta per tick.
// Keep the fixed 120 Hz gameplay step and frame-time cap separate from
// the real-time profile retry, frame counter and score clocks.
float Game::advance(float actualSeconds) {
    if (!playing) return 0.f;
    if (!std::isfinite(actualSeconds) || actualSeconds < 0.f) actualSeconds = 0.f;
    const float dt = std::min(.08333f, actualSeconds);
    settleSettings(actualSeconds);
    elapsed += actualSeconds;
    ++frames;
    if (elapsed > .4f) {
        fps = float(frames) / elapsed;
        elapsed = 0.f;
        frames = 0;
    }

    if (page == Play) {
        auto pressed = [this](Action action) {
            return held(action, heldKeys.data(), heldButtons);
        };
        const float walk = float(pressed(Forward) - pressed(Back));
        const float strafe = float(pressed(Right) - pressed(Left));
        const bool sprint = pressed(Sprint);
        m.look((heldKeys[Key::Right] - heldKeys[Key::Left]) * dt * 2.05f,
               (heldKeys[Key::Up] - heldKeys[Key::Down]) * dt * 1.32f);
        constexpr float interval = 1.f / tickRate;
        dtBank += dt * rate;
        while (page == Play && dtBank >= interval) {
            dtBank -= interval;
            tick(interval, walk, strafe, sprint);
        }
    }

    const auto& pose = m.pose;
    audio.levels(prefs.sfx, prefs.scares);
    audio.score.set(prefs.music, musicScene(actualSeconds));
    audio.flight(prefs.model, page == Play && m.flying, m.hovering);
    audio.update(pose.speed, pose.grounded, pose.charge, mode, page != Play);
    return dt;
}
