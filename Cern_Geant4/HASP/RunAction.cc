#include "RunAction.hh"
#include "G4AnalysisManager.hh" // Geant4's built-in wrapper for writing ROOT-format output
#include "G4Run.hh"

RunAction::RunAction() {
    // G4AnalysisManager::Instance() is ANOTHER singleton pattern, same idea
    // as G4NistManager and G4SDManager you've already seen - one shared
    // manager object accessed through a static call rather than created
    // directly with "new".
    auto analysisManager = G4AnalysisManager::Instance();

    // Verbose level controls how much the analysis manager prints to the
    // terminal about its own operations - useful for debugging file I/O issues.
    analysisManager->SetVerboseLevel(1);

    // In multithreaded mode, each worker thread writes its own data.
    // SetNtupleMerging(true) tells Geant4 to automatically combine all
    // worker threads' data into ONE final output file at the end of the
    // run, instead of leaving you with N separate files to merge by hand.
    analysisManager->SetNtupleMerging(true);

    // --- Define the structure of our output data table ("ntuple") ---
    // Think of this like defining the COLUMN HEADERS of a spreadsheet -
    // every row added later (one per column per event, from EventAction)
    // must match this exact column structure.
    analysisManager->CreateNtuple("Tree", "Muon tower coincidence data");

    analysisManager->CreateNtupleIColumn("eventID");      // which event this row came from
    analysisManager->CreateNtupleIColumn("column");       // which detector column (0, 1, 2...)
    analysisManager->CreateNtupleDColumn("taggerEdep");   // energy deposited in this column's tagger (MeV)
    analysisManager->CreateNtupleDColumn("tripletEdep");  // total energy deposited across the triplet layers
    analysisManager->CreateNtupleIColumn("layersHit");    // how many of the 3 triplet layers had energy deposit
    analysisManager->CreateNtupleIColumn("coincidence");  // 1 if tagger + >=2 triplet layers hit, else 0

    // Locks in the column structure - must be called once, after all
    // CreateNtuple*Column calls and before any data is filled.
    analysisManager->FinishNtuple();
}

void RunAction::BeginOfRunAction(const G4Run*) {
    auto analysisManager = G4AnalysisManager::Instance();

    // Opens the output file. The analysis manager picks the file extension
    // automatically based on how Geant4 was built (typically .root).
    analysisManager->OpenFile("muonTower_output");
}

void RunAction::EndOfRunAction(const G4Run*) {
    auto analysisManager = G4AnalysisManager::Instance();

    // Write() flushes all accumulated ntuple rows to disk.
    analysisManager->Write();

    // CloseFile() finalizes the file (and, in MT mode, triggers the
    // merge of all worker threads' data, since SetNtupleMerging(true) was set).
    analysisManager->CloseFile();
}
