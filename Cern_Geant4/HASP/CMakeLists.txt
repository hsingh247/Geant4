# Minimum CMake version required, and the range of versions this file
# has been tested/written against (standard Geant4 example convention)
cmake_minimum_required(VERSION 3.16...3.27)

# Name of the overall project (just a label, doesn't have to match the executable name)
project(MuonTower)

# Option lets you toggle visualization support on/off at configure time
# (e.g. "cmake -DWITH_GEANT4_UIVIS=OFF ..." to build without a GUI, useful
# on a headless server). Defaults to ON.
option(WITH_GEANT4_UIVIS "Build with Geant4 UI and Vis drivers" ON)

# find_package locates your installed Geant4 build and pulls in its settings.
# ui_all/vis_all request the optional UI (terminal/Qt) and visualization
# (OpenGL etc.) components be included if available.
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

# Pulls in Geant4's own CMake settings (compiler flags, definitions, etc.)
# that your project needs to match in order to link correctly.
include(${Geant4_USE_FILE})

# Tells the compiler where to find your .hh header files when source
# files write #include "DetectorConstruction.hh" without a path prefix.
include_directories(${PROJECT_SOURCE_DIR}/include)

# Automatically collect every .cc file in src/ and every .hh file in
# include/, so you don't have to manually list each new class you add.
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

# Defines the actual executable: name "muonTower", built from your main
# program file plus every source/header file collected above.
add_executable(muonTower muonTower.cc ${sources} ${headers})

# Links your executable against the Geant4 libraries (run manager,
# geometry, physics processes, etc.) so all those G4* symbols resolve.
target_link_libraries(muonTower ${Geant4_LIBRARIES})

# List of macro (.mac) files that should be copied alongside the built
# executable, so you can run "muonTower vis.mac" directly from the build folder.
set(MUONTOWER_SCRIPTS
  init_vis.mac
  vis.mac
  run1.mac
  )

# Copies each macro file from the source directory into the build directory
# every time you re-run cmake/make - keeps them in sync if you edit a macro.
foreach(_script ${MUONTOWER_SCRIPTS})
  configure_file(
    ${PROJECT_SOURCE_DIR}/${_script}
    ${PROJECT_BINARY_DIR}/${_script}
    COPYONLY
    )
endforeach()

# Optional: lets you run "make install" to copy the built executable
# into a system bin/ directory. Not required for day-to-day development.
install(TARGETS muonTower DESTINATION bin)
