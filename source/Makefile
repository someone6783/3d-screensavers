CXX ?= g++
FLAGS = -std=c++17 -O3 -Wall -Wextra -Wpedantic
LIBS = -lX11 -lXrandr -lXext -lGL -lpng
COMMON = main.cpp gl.hpp pace.hpp quality.hpp species.hpp assets.S art/fish.png build/light.bin
FLAT = art/reef.png aquarium.hpp models.hpp shaders.hpp
DEPTH = $(wildcard 3d/*.hpp)

all: ../Reef3D ../Reef3D-Night tank pond scenes

../Reef3D: $(COMMON) $(DEPTH)
	$(CXX) $(FLAGS) -DREEF_3D -s main.cpp assets.S -o $@ $(LIBS)

../Reef3D-Night: $(COMMON) $(DEPTH)
	$(CXX) $(FLAGS) -DREEF_3D -DREEF_NIGHT -s main.cpp assets.S -o $@ $(LIBS)

../original/Reef: $(COMMON) $(FLAT)
	mkdir -p ../original
	$(CXX) $(FLAGS) -s main.cpp assets.S -o $@ $(LIBS)

build/light.bin: light.cpp
	mkdir -p build
	$(CXX) $(FLAGS) $< -o build/light
	build/light $@

build/test3d: $(COMMON) $(DEPTH)
	$(CXX) $(FLAGS) -DREEF_TEST -DREEF_3D main.cpp assets.S -o $@ $(LIBS)

build/test: $(COMMON) $(FLAT)
	$(CXX) $(FLAGS) -DREEF_TEST main.cpp assets.S -o $@ $(LIBS)

clean:
	rm -f build/light build/light.bin build/test build/test3d build/testtank build/testpond build/testpondside \
	      build/testocean build/testkelp build/testabyss build/teststream \
	      build/testwreck build/testmanta build/testmangrove \
	      build/testamazon build/testseamount build/testcenote build/testeels build/testice \
	      build/testcichlid build/testseagrass build/testruins build/testwall build/testjetty \
	      build/win/*.rc build/win/*.res.o
.PHONY: all clean tank pond

TANK = $(filter-out art/fish.png,$(COMMON)) $(DEPTH) $(wildcard tank/*.hpp) art/freshwater.png
TANK_FLAGS = $(FLAGS) -DREEF_3D -DFISH_TANK

tank: ../FishTank ../FishTank-Night

../FishTank: $(TANK)
	$(CXX) $(TANK_FLAGS) -s main.cpp assets.S -o $@ $(LIBS)

../FishTank-Night: $(TANK)
	$(CXX) $(TANK_FLAGS) -DREEF_NIGHT -s main.cpp assets.S -o $@ $(LIBS)

build/testtank: $(TANK)
	$(CXX) $(TANK_FLAGS) -DREEF_TEST main.cpp assets.S -o $@ $(LIBS)

POND = main.cpp gl.hpp pace.hpp quality.hpp 3d/mesh.hpp 3d/material.hpp 3d/swim.hpp 3d/fishdetail.hpp $(wildcard pond/*.hpp) pond/assets.S art/koi.png build/light.bin
POND_FLAGS = $(FLAGS) -DREEF_3D -DKOI_POND

pond: ../KoiPond ../KoiPond-Night ../Pondside ../Pondside-Night

../KoiPond: $(POND)
	$(CXX) $(POND_FLAGS) -s main.cpp pond/assets.S -o $@ $(LIBS)

../KoiPond-Night: $(POND)
	$(CXX) $(POND_FLAGS) -DREEF_NIGHT -s main.cpp pond/assets.S -o $@ $(LIBS)

build/testpond: $(POND)
	$(CXX) $(POND_FLAGS) -DREEF_TEST main.cpp pond/assets.S -o $@ $(LIBS)

# The same pond, looking across it from the near edge.
../Pondside: $(POND)
	$(CXX) $(POND_FLAGS) -DPONDSIDE -s main.cpp pond/assets.S -o $@ $(LIBS)

../Pondside-Night: $(POND)
	$(CXX) $(POND_FLAGS) -DPONDSIDE -DREEF_NIGHT -s main.cpp pond/assets.S -o $@ $(LIBS)

build/testpondside: $(POND)
	$(CXX) $(POND_FLAGS) -DPONDSIDE -DREEF_TEST main.cpp pond/assets.S -o $@ $(LIBS)

# Procedural scenes. Each has its main header in scenes/ and needs no artwork.
# Fish modelled from photographs; models/bake.py makes these.
SCANS = scenes/scans.hpp $(wildcard models/baked/*.scan)
SCENE_COMMON = main.cpp gl.hpp pace.hpp quality.hpp 3d/mesh.hpp $(SCANS) scenes/engine.hpp scenes/fishkit.hpp scenes/navigate.hpp scenes/water.hpp scenes/coral.hpp scenes/check.hpp scenes/assets.S build/light.bin
SCENE_FLAGS = $(FLAGS) -DREEF_3D
SCENE_TARGETS =

define scene
SCENE_TARGETS += ../$(1) ../$(1)-Night
../$(1): $$(SCENE_COMMON) scenes/$(2).hpp
	$$(CXX) $$(SCENE_FLAGS) -DSCENE_FILE='"scenes/$(2).hpp"' -DSCENE_NAME='"$(3)"' -s main.cpp scenes/assets.S -o $$@ $$(LIBS)
../$(1)-Night: $$(SCENE_COMMON) scenes/$(2).hpp
	$$(CXX) $$(SCENE_FLAGS) -DREEF_NIGHT -DSCENE_FILE='"scenes/$(2).hpp"' -DSCENE_NAME='"$(3)"' -s main.cpp scenes/assets.S -o $$@ $$(LIBS)
build/test$(2): $$(SCENE_COMMON) scenes/$(2).hpp
	$$(CXX) $$(SCENE_FLAGS) -DREEF_TEST -DSCENE_FILE='"scenes/$(2).hpp"' -DSCENE_NAME='"$(3)"' main.cpp scenes/assets.S -o $$@ $$(LIBS)
endef

$(eval $(call scene,OpenOcean,ocean,Open Ocean))
$(eval $(call scene,KelpForest,kelp,Kelp Forest))
$(eval $(call scene,DeepSea,abyss,Deep Sea))
$(eval $(call scene,TroutStream,stream,Trout Stream))
$(eval $(call scene,Shipwreck,wreck,Shipwreck))
../Shipwreck ../Shipwreck-Night build/testwreck: scenes/salvage.hpp
$(eval $(call scene,MantaReef,manta,Manta Reef))
../MantaReef ../MantaReef-Night build/testmanta: scenes/bommie.hpp
$(eval $(call scene,Mangrove,mangrove,Mangrove))
$(eval $(call scene,FloodedForest,amazon,Flooded Forest))
$(eval $(call scene,Seamount,seamount,Seamount))
$(eval $(call scene,Cenote,cenote,Cenote))
$(eval $(call scene,GardenEels,eels,Garden Eels))
$(eval $(call scene,UnderIce,ice,Under the Ice))
$(eval $(call scene,CichlidLake,cichlid,Cichlid Lake))
$(eval $(call scene,SeagrassMeadow,seagrass,Seagrass Meadow))
$(eval $(call scene,SunkenCity,ruins,Sunken City))
$(eval $(call scene,CoralWall,wall,Coral Wall))
$(eval $(call scene,Jetty,jetty,Jetty))

scenes: $(SCENE_TARGETS)
.PHONY: scenes

# Windows screensavers (.scr) for the fish scenes, cross-compiled with
# MinGW-w64 (sudo apt install g++-mingw-w64-x86-64). The Windows front end is
# win32/saver.cpp; the scenes are shared with Linux.
WIN_CXX = x86_64-w64-mingw32-g++
WIN_RES = x86_64-w64-mingw32-windres
WIN_FLAGS = -std=c++17 -O3 -Wall -Wextra -Wno-unused-function -I. -mwindows -static -s -Wl,--stack,16777216
WIN_LIBS = -lopengl32 -lgdi32 -lole32 -lwindowscodecs -luuid -lwinmm -ladvapi32
WIN_COMMON = win32/saver.cpp win32/glload.hpp win32/resource.h pace.hpp quality.hpp gl.hpp 3d/mesh.hpp build/light.bin
WIN_PROCEDURAL = $(SCANS) scenes/engine.hpp scenes/fishkit.hpp scenes/navigate.hpp scenes/water.hpp scenes/coral.hpp
WIN_TARGETS =

# $(1) file name, $(2) name shown in Windows, $(3) defines, $(4) assets, $(5) other sources
define winsaver
WIN_TARGETS += ../Windows/$(1).scr
build/win/$(1).res.o: win32/saver.rc win32/resource.h win32/saver.manifest
	mkdir -p build/win
	printf '#define SAVER_NAME "%s"\n#define SAVER_FILE "%s.scr"\n#include "saver.rc"\n' '$(2)' '$(1)' > build/win/$(1).rc
	$$(WIN_RES) -I win32 build/win/$(1).rc -O coff -o $$@
../Windows/$(1).scr: $$(WIN_COMMON) build/win/$(1).res.o $(4) $(5)
	mkdir -p ../Windows
	$$(WIN_CXX) $$(WIN_FLAGS) -DREEF_3D $(3) -DSAVER_NAME='"$(2)"' win32/saver.cpp $(4) build/win/$(1).res.o -o $$@ $$(WIN_LIBS)
endef

$(eval $(call winsaver,FishTank,Fish Tank,-DFISH_TANK,assets.S,$(DEPTH) $(wildcard tank/*.hpp) species.hpp art/freshwater.png))
$(eval $(call winsaver,KoiPond,Koi Pond,-DKOI_POND,pond/assets.S,$(wildcard pond/*.hpp) 3d/material.hpp 3d/swim.hpp 3d/fishdetail.hpp art/koi.png))
$(eval $(call winsaver,Pondside,Pondside,-DKOI_POND -DPONDSIDE,pond/assets.S,$(wildcard pond/*.hpp) 3d/material.hpp 3d/swim.hpp 3d/fishdetail.hpp art/koi.png))
$(eval $(call winsaver,Reef3D,Reef 3D,,assets.S,$(DEPTH) species.hpp art/fish.png))
$(eval $(call winsaver,OpenOcean,Open Ocean,-DSCENE_FILE='"scenes/ocean.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/ocean.hpp))
$(eval $(call winsaver,KelpForest,Kelp Forest,-DSCENE_FILE='"scenes/kelp.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/kelp.hpp))
$(eval $(call winsaver,DeepSea,Deep Sea,-DSCENE_FILE='"scenes/abyss.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/abyss.hpp))
$(eval $(call winsaver,TroutStream,Trout Stream,-DSCENE_FILE='"scenes/stream.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/stream.hpp))
$(eval $(call winsaver,Shipwreck,Shipwreck,-DSCENE_FILE='"scenes/wreck.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/salvage.hpp scenes/wreck.hpp))
$(eval $(call winsaver,MantaReef,Manta Reef,-DSCENE_FILE='"scenes/manta.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/bommie.hpp scenes/manta.hpp))
$(eval $(call winsaver,Mangrove,Mangrove,-DSCENE_FILE='"scenes/mangrove.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/mangrove.hpp))
$(eval $(call winsaver,FloodedForest,Flooded Forest,-DSCENE_FILE='"scenes/amazon.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/amazon.hpp))
$(eval $(call winsaver,Seamount,Seamount,-DSCENE_FILE='"scenes/seamount.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/seamount.hpp))
$(eval $(call winsaver,Cenote,Cenote,-DSCENE_FILE='"scenes/cenote.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/cenote.hpp))
$(eval $(call winsaver,GardenEels,Garden Eels,-DSCENE_FILE='"scenes/eels.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/eels.hpp))
$(eval $(call winsaver,UnderIce,Under the Ice,-DSCENE_FILE='"scenes/ice.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/ice.hpp))
$(eval $(call winsaver,CichlidLake,Cichlid Lake,-DSCENE_FILE='"scenes/cichlid.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/cichlid.hpp))
$(eval $(call winsaver,SeagrassMeadow,Seagrass Meadow,-DSCENE_FILE='"scenes/seagrass.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/seagrass.hpp))
$(eval $(call winsaver,SunkenCity,Sunken City,-DSCENE_FILE='"scenes/ruins.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/ruins.hpp))
$(eval $(call winsaver,CoralWall,Coral Wall,-DSCENE_FILE='"scenes/wall.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/wall.hpp))
$(eval $(call winsaver,Jetty,Jetty,-DSCENE_FILE='"scenes/jetty.hpp"',scenes/assets.S,$(WIN_PROCEDURAL) scenes/jetty.hpp))

windows: $(WIN_TARGETS)
.PHONY: windows
