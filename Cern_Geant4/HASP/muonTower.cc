// muonTower.cc
// This is the actual program entry point - the file CMakeLists.txt builds
// into the "muonTower" executable. Its job is purely to assemble all the
// pieces we built (geometry, physics, actions) and hand control over to
// Geant4's run manager.

#include "G4RunManagerFactory.hh" // Creates the right kind of run manager (MT or serial)
#include "G4UImanager.hh"         // Lets us run macro commands/files programmatically
#include "G4UIExecutive.hh"       // The interactive terminal/GUI session
#include "G4VisExecutive.hh"      // Sets up visualization drivers (needed for /vis/ commands)
#include "FTFP_BERT.hh"           // Geant4's standard general-purpose physics list

#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"

int main(int argc, char** argv) {
    // --- Decide interactive vs batch mode ---
    // If you run "./muonTower" with NO extra arguments, argc == 1, and we
    // open an interactive session (a terminal/GUI you can type commands into).
    // If you run "./muonTower run1.mac", argc == 2, and we execute that
    // macro file directly with no interactive prompt - good for batch jobs.
    G4UIExecutive* ui = nullptr;
    if (argc == 1) {
        ui = new G4UIExecutive(argc, argv);
    }

    // --- Create the run manager ---
    // G4RunManagerFactory picks the appropriate run manager type for how
    // Geant4 was built - typically multithreaded if your installation
    // supports it. This replaces manually choosing "new G4MTRunManager()"
    // vs "new G4RunManager()" yourself.
    auto runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);

    // --- Register the three mandatory user initialization classes ---
    // Geant4 requires exactly these three pieces before a run can start:
    // geometry, physics, and the primary generator (the last one is
    // actually registered indirectly, through ActionInitialization).
    runManager->SetUserInitialization(new DetectorConstruction());
    runManager->SetUserInitialization(new FTFP_BERT());
    runManager->SetUserInitialization(new ActionInitialization());

    // --- Initialize visualization ---
    // This sets up the available visualization drivers (OpenGL, etc.) so
    // that /vis/open OGL in our init_vis.mac has something to connect to.
    auto visManager = new G4VisExecutive();
    visManager->Initialize();

    // --- Get the UI command interpreter ---
    // This object lets us execute Geant4 "/command/path arguments" style
    // commands from C++ code, exactly as if you'd typed them yourself.
    auto uiManager = G4UImanager::GetUIpointer();

    if (ui) {
        // Interactive mode: load our visualization macro automatically,
        // then hand control to the user via the terminal/GUI session.
        uiManager->ApplyCommand("/control/execute init_vis.mac");
        ui->SessionStart();
        delete ui;
    } else {
        // Batch mode: execute whichever macro file was passed as argv[1],
        // e.g. "./muonTower run1.mac" runs the batch job with no GUI.
        G4String command = "/control/execute ";
        G4String fileName = argv[1];
        uiManager->ApplyCommand(command + fileName);
    }

    // --- Clean up ---
    // Geant4 expects you to explicitly delete these top-level managers
    // when the program is finished, so they can run their internal
    // shutdown/cleanup logic.
    delete visManager;
    delete runManager;

    return 0;
}
