# Native Linux build. The platform ABI declarations live in src/.
# Link to the same SONAMEs that the prebuilt game uses.
CXX ?= g++
CXXFLAGS ?= -O3 -DNDEBUG -fno-math-errno
LDLIBS += -l:libGL.so.1 -l:libSDL2-2.0.so.0
sources := $(wildcard src/*.cpp)
objects := $(patsubst src/%.cpp,.build/%.o,$(sources))

.PHONY: all clean abi
all: HouseRunner

demo3: HouseRunner
	ln -sf HouseRunner demo3

HouseRunner: $(objects) | assets/room.d3
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -pthread $^ $(LDLIBS) -o $@.tmp
	mv -f $@.tmp $@

.build/%.o: src/%.cpp Makefile | assets/room.d3
	@mkdir -p .build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -pthread -MMD -MP -c $< -o $@

-include $(objects:.o=.d)

abi: demo3
	@readelf -d ./demo3 | grep NEEDED
	@for lib in GLIBC GLIBCXX CXXABI; do \
		readelf -V ./demo3 | grep -oE "$${lib}_[0-9.]+" | sort -Vu | tail -1; \
	done

clean:
	rm -rf .build
	rm -f demo3 HouseRunner HouseRunner.tmp

.PHONY: check
check: HouseRunner check-fauna check-session check-bank
	@mkdir -p .build
	$(CXX) $(CXXFLAGS) -std=c++17 tests/motion_test.cpp src/motion.cpp -o .build/motion_test
	.build/motion_test
	$(CXX) $(CXXFLAGS) -std=c++17 tests/settings_test.cpp src/settings.cpp -l:libSDL2-2.0.so.0 -o .build/settings_test
	.build/settings_test
	$(CXX) $(CXXFLAGS) -std=c++17 tests/gpu_test.cpp src/gpu.cpp -o .build/gpu_test
	.build/gpu_test
	./HouseRunner --test --size 640x360
	$(MAKE) check-startup

.PHONY: check-startup
check-startup: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 $(LDFLAGS) -pthread tests/startup_test.cpp $(objects) \
	  -Wl,--wrap=SDL_PollEvent,--wrap=glGetString $(LDLIBS) -o .build/startup_test
	sh tests/startup_test.sh

.PHONY: check-fauna check-bank
check-fauna: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 tests/accent_test.cpp .build/beast.o .build/arcane.o .build/mechs.o .build/wilds.o .build/flight.o .build/forge.o .build/visitors.o -o .build/accent_test
	.build/accent_test
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tests/fauna_audio_test.cpp -o .build/fauna_audio_test
	.build/fauna_audio_test
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tests/scare_audio_test.cpp .build/audio.o -o .build/scare_audio_test
	.build/scare_audio_test
	$(CXX) $(CXXFLAGS) -std=c++17 tests/fauna_test.cpp .build/motion.o .build/fauna.o .build/navigation.o .build/director.o .build/climb.o -o .build/fauna_test
	.build/fauna_test --room
	$(CXX) $(CXXFLAGS) -std=c++17 tests/combat_test.cpp .build/motion.o .build/fauna.o .build/navigation.o .build/director.o .build/climb.o .build/damage.o -o .build/combat_test
	.build/combat_test

check-bank:
	python3 tools/fauna/validate_fauna.py assets/fauna/fauna.bin

.PHONY: check-session balance
check-session: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 tests/session_test.cpp -o .build/session_test
	.build/session_test
	$(MAKE) balance

balance: .build/motion.o .build/fauna.o .build/navigation.o .build/director.o .build/climb.o .build/damage.o
	$(CXX) $(CXXFLAGS) -std=c++17 tests/balance_test.cpp $^ -o .build/balance_test
	.build/balance_test

.PHONY: patrol
patrol: .build/motion.o .build/fauna.o .build/navigation.o .build/director.o .build/climb.o
	$(CXX) $(CXXFLAGS) -std=c++17 tests/patrol_test.cpp $^ -o .build/patrol_test
	.build/patrol_test

.PHONY: check-lighting
check-lighting: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/lighting_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/lighting_test
	.build/lighting_test --fauna
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/cycle_lighting_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/cycle_lighting_test
	.build/cycle_lighting_test

.PHONY: trials
trials: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/survival_trials.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/survival_trials
	.build/survival_trials

.PHONY: endurance
endurance: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/medium_endurance.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/medium_endurance
	.build/medium_endurance

.PHONY: check-durability check-audio
check: check-durability check-audio

check-durability: .build/motion.o .build/fauna.o .build/navigation.o .build/director.o .build/climb.o .build/damage.o
	$(CXX) $(CXXFLAGS) -std=c++17 tests/durability_test.cpp $^ -o .build/durability_test
	.build/durability_test --room

check-audio: .build/audio.o
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tests/hero_audio_test.cpp $^ -o .build/hero_audio_test
	.build/hero_audio_test
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tests/score_test.cpp -o .build/score_test
	.build/score_test

.PHONY: check-map
check: check-map
check-map: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/minimap_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/minimap_test
	.build/minimap_test

.PHONY: check-prints check-soundtrack
check: check-prints check-soundtrack

check-prints: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/prints_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/prints_test
	.build/prints_test

check-soundtrack: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tests/event_audio_test.cpp .build/audio.o -o .build/event_audio_test
	.build/event_audio_test
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/soundtrack_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/soundtrack_test
	.build/soundtrack_test

.PHONY: check-classes
check: check-classes
check-classes: $(objects)
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tools/heroes/validate.cpp .build/insignia.o -o .build/validate_insignia
	.build/validate_insignia
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/trait_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/trait_test
	.build/trait_test
	$(CXX) $(CXXFLAGS) -std=c++17 -Isrc tools/heroes/actions.cpp .build/insignia.o .build/beast.o .build/arcane.o .build/mechs.o .build/wilds.o .build/flight.o .build/forge.o .build/visitors.o -o .build/hero_actions
	.build/hero_actions

.PHONY: check-pacing
check: check-pacing
check-pacing: HouseRunner
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/pacing_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/pacing_test
	.build/pacing_test
	python3 -B tests/survival_stats_test.py
	./HouseRunner --balance medium --runs 4 --minutes 2 --cycle 30,30,30 >.build/single.csv
	./HouseRunner --balance medium --runs 4 --minutes 2 --cycle 30,30,30 --jobs 3 >.build/multi.csv
	cmp .build/single.csv .build/multi.csv

.PHONY: check-navigation bake-navigation
.build/nav_bake: tools/navigation/bake.cpp src/navgrid.hpp src/fauna.hpp tests/room_fixture.hpp
	@mkdir -p .build
	$(CXX) $(CXXFLAGS) -std=c++17 tools/navigation/bake.cpp -o $@
bake-navigation: .build/nav_bake | assets/room.d3
	.build/nav_bake
check-navigation: .build/nav_bake $(objects)
	.build/nav_bake --check
	$(CXX) $(CXXFLAGS) -std=c++17 tests/navigation_test.cpp .build/navigation.o -o .build/navigation_test
	.build/navigation_test
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/climb_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/climb_test
	.build/climb_test
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread tests/director_test.cpp $(filter-out .build/main.o,$(objects)) $(LDLIBS) -o .build/director_test
	.build/director_test
	python3 -B tests/encounter_study_test.py
check: check-navigation

assets/room.d3: assets/room.zip tools/unpack_room.py
	python3 tools/unpack_room.py
