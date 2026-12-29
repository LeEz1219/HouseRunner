#pragma once
#include <string>

struct Game;
struct Window;

// The standalone -RunnerChecks instance owns this session exclusively. Run
// after data loading, before attaching an audio consumer. No profile writes.
// Returns the first failing stage and assertion, or an empty string on success.
std::string RunRunnerChecks(Game& g, Window& win, bool day = false, std::string* daySummary = nullptr);
bool RunBedChecks(Game& g, std::string& report);
