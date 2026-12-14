# All-In Anaconda build
#
#   make          build the game            (all_in_anaconda / all_in_anaconda.exe)
#   make run      build and start the game
#   make test     build and run the headless game-logic tests
#   make playtest let a bot play every mode and print a report (GAMES=5 per setup)
#   make balance  run the balance model of the proposed round/roulette/slot system
#   make web      build the browser version into build/web (needs emscripten)
#   make clean    delete everything that was built
#
# The code is split into two static libraries plus a small application:
#   build/libanaconda_core.a   game rules, no graphics   (src/core)
#   build/libanaconda_ui.a     raylib drawing + widgets  (src/ui)
#   main.cpp + src/app         window, screens, input

# Folder that holds raylib.h and libraylib.a. Override if yours differs:
#   make RAYLIB_PATH=/path/to/raylib/src
RAYLIB_PATH ?= C:/raylib/raylib/src

CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Isrc -I$(RAYLIB_PATH)
BUILD    := build

ifeq ($(OS),Windows_NT)
  TARGET := all_in_anaconda.exe
  LDLIBS := -L$(RAYLIB_PATH) -lraylib -lopengl32 -lgdi32 -lwinmm -static
else
  TARGET := all_in_anaconda
  LDLIBS := -L$(RAYLIB_PATH) -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

CORE_SRCS := $(wildcard src/core/*.cpp)
UI_SRCS   := $(wildcard src/ui/*.cpp)
APP_SRCS  := main.cpp $(wildcard src/app/*.cpp)

CORE_OBJS := $(CORE_SRCS:%.cpp=$(BUILD)/%.o)
UI_OBJS   := $(UI_SRCS:%.cpp=$(BUILD)/%.o)
APP_OBJS  := $(APP_SRCS:%.cpp=$(BUILD)/%.o)

CORE_LIB := $(BUILD)/libanaconda_core.a
UI_LIB   := $(BUILD)/libanaconda_ui.a
TEST_BIN := $(BUILD)/core_tests
PLAYTEST_BIN := $(BUILD)/playtest

# Games the playtest bot plays per setup:  make playtest GAMES=20
GAMES ?= 5

.PHONY: all run test playtest balance web clean

all: $(TARGET)

# The UI library depends on the core library, so it comes first on the line.
$(TARGET): $(APP_OBJS) $(UI_LIB) $(CORE_LIB)
	$(CXX) $(APP_OBJS) $(UI_LIB) $(CORE_LIB) $(LDLIBS) -o $@

$(CORE_LIB): $(CORE_OBJS)
	$(AR) rcs $@ $^

$(UI_LIB): $(UI_OBJS)
	$(AR) rcs $@ $^

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET)

# The tests link only against the core library: no raylib, no window.
$(TEST_BIN): $(BUILD)/tests/core_tests.o $(CORE_LIB)
	$(CXX) $^ -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

# The playtest bot also needs only the core library.
$(PLAYTEST_BIN): $(BUILD)/tools/playtest.o $(CORE_LIB)
	$(CXX) $^ -o $@

playtest: $(PLAYTEST_BIN)
	./$(PLAYTEST_BIN) $(GAMES)

# The balance model stands alone: it uses none of the game's code.
$(BUILD)/balance_sim: $(BUILD)/tools/balance_sim.o
	$(CXX) $^ -o $@

# Target median run length in minutes:  make balance MINUTES=30
MINUTES ?= 22

balance: $(BUILD)/balance_sim
	./$(BUILD)/balance_sim $(MINUTES)

web:
	@mkdir -p $(BUILD)/web
	em++ -std=c++17 -O2 -Isrc -I$(RAYLIB_PATH) -DPLATFORM_WEB \
	  $(APP_SRCS) $(UI_SRCS) $(CORE_SRCS) $(RAYLIB_PATH)/libraylib.web.a \
	  -s USE_GLFW=3 -s ALLOW_MEMORY_GROWTH=1 \
	  --shell-file $(RAYLIB_PATH)/minshell.html -o $(BUILD)/web/index.html

clean:
	rm -rf $(BUILD) $(TARGET)

# Header dependencies written by -MMD, so editing a .h rebuilds its users.
-include $(CORE_OBJS:.o=.d) $(UI_OBJS:.o=.d) $(APP_OBJS:.o=.d)
-include $(BUILD)/tests/core_tests.d $(BUILD)/tools/playtest.d
