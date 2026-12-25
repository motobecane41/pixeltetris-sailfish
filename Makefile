CXXFLAGS += -std=c++17
CPPFLAGS += $(shell pkg-config --cflags sdl2 freetype2 libpng) -MMD -MP
LDLIBS += $(shell pkg-config --libs sdl2 freetype2 libpng)
objects := $(patsubst %.cpp,%.o,$(wildcard pixeltetris/src/*.cpp))

pixel-game: $(objects)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

-include $(objects:.o=.d)
