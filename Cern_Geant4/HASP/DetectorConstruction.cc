#include "DetectorConstruction.hh"
#include "G4NistManager.hh"      // Gives access to the predefined NIST material database
#include "G4Box.hh"              // Box-shaped solid (used for all volumes here)
#include "G4LogicalVolume.hh"    // Shape + material, not yet placed anywhere
#include "G4PVPlacement.hh"      // Actually places a logical volume into the world
#include "G4SystemOfUnits.hh"    // Defines unit constants like cm, mm, MeV
#include "G4SDManager.hh"        // Manages registration of sensitive detectors
#include "TripletSD.hh"          // Our sensitive detector class for triplet scintillators
#include "TaggerSD.hh"           // Our sensitive detector class for tagger scintillators

// ----------------------------------------------------------------------
// Construct(): builds the full geometry tree, runs ONCE.
// ----------------------------------------------------------------------
G4VPhysicalVolume* DetectorConstruction::Construct() {
    // Get the singleton material manager (there's only ever one of these)
    G4NistManager* nist = G4NistManager::Instance();

    // Look up "air" from the NIST database to use as our world material
    G4Material* worldMat = nist->FindOrBuildMaterial("G4_AIR");

    // Size the world box to comfortably fit every column side by side,
    // plus margin so nothing pokes outside the world volume.
    G4double worldX = (fNumColumns * fColumnSpacing + 50.0) * cm;
    G4double worldY = 60.0 * cm;
    G4double worldZ = 60.0 * cm;

    // 1. SOLID: pure shape, no material or position yet.
    //    G4Box takes HALF-lengths, not full lengths - hence the /2 everywhere.
    auto worldSolid = new G4Box("World", worldX / 2, worldY / 2, worldZ / 2);

    // 2. LOGICAL VOLUME: shape + material combined, still not placed anywhere.
    auto worldLV = new G4LogicalVolume(worldSolid, worldMat, "World");

    // 3. PHYSICAL VOLUME: actually places the logical volume in space.
    //    The world has no mother volume (nullptr), sits at the origin,
    //    and copy number 0 since there's only one world.
    auto worldPV = new G4PVPlacement(
        nullptr,              // no rotation
        G4ThreeVector(),      // placed at (0,0,0)
        worldLV,              // the logical volume being placed
        "World",              // name of this placement
        nullptr,              // no mother volume (this IS the top level)
        false,                // not a boolean operation
        0,                    // copy number (irrelevant here, only one world)
        true                  // check for overlaps
    );

    // Compute the starting x position so the row of columns is centered
    // on x = 0 rather than starting at the world's edge.
    G4double startX = -((fNumColumns - 1) * fColumnSpacing) / 2.0;

    // Loop over each column index and build it at its x offset
    for (G4int i = 0; i < fNumColumns; ++i) {
        G4double xOffset = (startX + i * fColumnSpacing) * cm;
        BuildColumn(i, xOffset, worldLV);
    }

    // Geant4 requires Construct() to return the top-level physical volume
    return worldPV;
}

// ----------------------------------------------------------------------
// BuildColumn(): builds ONE column (tagger + tungsten + triplet stack)
// at the given x offset, placing everything inside worldLV.
// ----------------------------------------------------------------------
void DetectorConstruction::BuildColumn(G4int columnIndex, G4double xOffset,
                                        G4LogicalVolume* worldLV) {
    G4NistManager* nist = G4NistManager::Instance();

    // Look up our two materials once per column (NistManager caches these,
    // so repeated lookups are cheap, not rebuilt from scratch each time)
    auto scintMat = nist->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
    auto wMat     = nist->FindOrBuildMaterial("G4_W"); // tungsten

    // yCursor tracks our current vertical "build position" as we stack
    // volumes from top to bottom. We start near the top of the world.
    G4double yCursor = 20.0 * cm;

    // ---------------- 1. Tagger scintillator ----------------
    auto taggerSolid = new G4Box("Tagger",
                                  fTaggerSize / 2 * cm,
                                  fTaggerThickness / 2 * cm,
                                  fTaggerSize / 2 * cm);

    auto taggerLV = new G4LogicalVolume(taggerSolid, scintMat,
                                         "TaggerLV_" + std::to_string(columnIndex));

    new G4PVPlacement(nullptr,
                       G4ThreeVector(xOffset, yCursor, 0),
                       taggerLV,
                       "Tagger_" + std::to_string(columnIndex),
                       worldLV,
                       false,
                       columnIndex,    // copy number = column index (tagger is one per column)
                       true);

    // Remember this logical volume so ConstructSDandField() can attach an SD to it later
    fTaggerLVs.push_back(taggerLV);

    // Move yCursor down: half the tagger's thickness, plus the gap,
    // plus half the tungsten cube's size (so the cube's CENTER lands correctly)
    yCursor -= (fTaggerThickness / 2 * cm + fGapTaggerToW * cm + fTungstenSize / 2 * cm);

    // ---------------- 2. Tungsten cube ----------------
    auto wSolid = new G4Box("Tungsten",
                             fTungstenSize / 2 * cm,
                             fTungstenSize / 2 * cm,
                             fTungstenSize / 2 * cm);

    auto wLV = new G4LogicalVolume(wSolid, wMat,
                                    "TungstenLV_" + std::to_string(columnIndex));

    new G4PVPlacement(nullptr,
                       G4ThreeVector(xOffset, yCursor, 0),
                       wLV,
                       "Tungsten_" + std::to_string(columnIndex),
                       worldLV,
                       false,
                       columnIndex,
                       true);
    // No sensitive detector needed on the tungsten - we only care about
    // energy deposits in the scintillators, not the absorber itself.

    // Move yCursor down past the tungsten cube, the next gap, and half
    // the first triplet layer's thickness.
    yCursor -= (fTungstenSize / 2 * cm + fGapWToTriplet * cm + fTripletThickness / 2 * cm);

    // ---------------- 3. Triplet of close-packed scintillators ----------------
    for (G4int layer = 0; layer < fTripletLayers; ++layer) {
        auto tripSolid = new G4Box("Triplet",
                                    fTripletSize / 2 * cm,
                                    fTripletThickness / 2 * cm,
                                    fTripletSize / 2 * cm);

        // Unique logical volume name per column+layer for clarity in
        // visualization/debugging tools (e.g. geometry viewers, error messages)
        G4String name = "TripletLV_" + std::to_string(columnIndex) +
                         "_" + std::to_string(layer);

        auto tripLV = new G4LogicalVolume(tripSolid, scintMat, name);

        // Copy number encodes BOTH column and layer in one integer:
        // columnIndex * 10 + layer  ->  e.g. column 2, layer 1 = 21
        // TripletSD::ProcessHits() decodes this back with / and %
        G4int copyNo = columnIndex * 10 + layer;

        new G4PVPlacement(nullptr,
                           G4ThreeVector(xOffset, yCursor, 0),
                           tripLV,
                           name,
                           worldLV,
                           false,
                           copyNo,
                           true);

        // Remember this logical volume so ConstructSDandField() can attach
        // the same TripletSD object to it (one SD shared across all triplets)
        fTripletLVs.push_back(tripLV);

        // Move down to the next layer's center position, but only if
        // there IS a next layer (avoids an unnecessary move after the last one)
        if (layer < fTripletLayers - 1) {
            yCursor -= (fTripletThickness * cm + fTripletGap * cm);
        }
    }
}

// ----------------------------------------------------------------------
// ConstructSDandField(): attaches sensitive detectors to geometry.
// Runs ONCE PER WORKER THREAD in multithreaded mode.
// ----------------------------------------------------------------------
void DetectorConstruction::ConstructSDandField() {
    // Get the singleton SD manager
    auto sdManager = G4SDManager::GetSDMpointer();

    // Create ONE TripletSD instance - it will be shared across every
    // triplet logical volume in every column. ProcessHits() figures out
    // WHICH column/layer per-step using the copy number, so one shared
    // SD object is sufficient (no need for one SD per column).
    auto tripletSD = new TripletSD("TripletSD", "TripletHitsCollection");
    sdManager->AddNewDetector(tripletSD);

    // Attach this SD to every triplet logical volume we tracked earlier
    for (auto lv : fTripletLVs) {
        SetSensitiveDetector(lv, tripletSD);
    }

    // Same pattern for the tagger scintillators: one shared TaggerSD,
    // attached to every tagger logical volume across all columns.
    auto taggerSD = new TaggerSD("TaggerSD", "TaggerHitsCollection");
    sdManager->AddNewDetector(taggerSD);

    for (auto lv : fTaggerLVs) {
        SetSensitiveDetector(lv, taggerSD);
    }
}
