#ifndef DETECTORCONSTRUCTION_HH
#define DETECTORCONSTRUCTION_HH

#include "G4VUserDetectorConstruction.hh" // Base class Geant4 expects you to inherit from
#include "G4LogicalVolume.hh"             // Needed for the vector members below
#include <vector>                          // For std::vector

// DetectorConstruction defines the geometry: a row of columns, each column
// being [tagger scintillator] -> [tungsten cube] -> [3 close-packed scintillators]
class DetectorConstruction : public G4VUserDetectorConstruction {
public:
    DetectorConstruction() = default;   // Nothing special needed at construction
    ~DetectorConstruction() override = default;

    // Called ONCE by Geant4, builds the geometry tree, must return the
    // top-level "world" physical volume.
    G4VPhysicalVolume* Construct() override;

    // Called ONCE PER WORKER THREAD in multithreaded mode - this is where
    // sensitive detectors get created and attached, kept separate from
    // Construct() because geometry is shared across threads but SDs are not.
    void ConstructSDandField() override;

    // --- Public getters ---
    // Other classes (PrimaryGeneratorAction, EventAction) need to know
    // these numbers without duplicating them as separate hardcoded values,
    // which would risk the two classes silently disagreeing.
    G4int GetNumColumns()    const { return fNumColumns; }
    G4int GetTripletLayers() const { return fTripletLayers; }
    G4double GetColumnSpacing() const { return fColumnSpacing; }

private:
    // Helper function: builds ONE full column (tagger + tungsten + triplet)
    // at a given x position, and places it inside worldLV.
    // columnIndex is used to assign unique copy numbers for hit decoding.
    void BuildColumn(G4int columnIndex, G4double xOffset, G4LogicalVolume* worldLV);

    // ---------------- Tunable geometry parameters ----------------
    // Keeping these as named member variables (instead of hardcoded numbers
    // buried in BuildColumn) means the whole geometry design is visible and
    // editable from this header alone.

    G4int    fNumColumns      = 5;     // how many columns in the row
    G4double fColumnSpacing   = 30.0;  // cm, center-to-center spacing along x

    G4double fTaggerSize      = 20.0;  // cm, square tagger scintillator side length
    G4double fTaggerThickness = 1.0;   // cm, tagger thickness

    G4double fTungstenSize    = 5.0;   // cm, tungsten cube side length

    G4int    fTripletLayers    = 3;    // number of close-packed scintillators per column
    G4double fTripletSize      = 20.0; // cm, square triplet scintillator side length
    G4double fTripletThickness = 1.0;  // cm, thickness of each triplet layer
    G4double fTripletGap       = 0.5;  // cm, gap BETWEEN the 3 triplet layers

    G4double fGapTaggerToW     = 5.0;  // cm, gap between tagger and tungsten
    G4double fGapWToTriplet    = 5.0;  // cm, gap between tungsten and triplet stack

    // -------------- Bookkeeping for sensitive detectors --------------
    // We collect pointers to every logical volume that needs an SD attached,
    // so ConstructSDandField() can loop over them later without rebuilding
    // any geometry logic.
    std::vector<G4LogicalVolume*> fTaggerLVs;
    std::vector<G4LogicalVolume*> fTripletLVs; // all columns' triplet layers, flattened
};

#endif // DETECTORCONSTRUCTION_HH
