#ifndef TRIPLETSD_HH
#define TRIPLETSD_HH

#include "G4VSensitiveDetector.hh" // Base class all sensitive detectors inherit from
#include "TripletHit.hh"           // Our hit + hits-collection type definitions

// TripletSD is attached to every triplet scintillator logical volume.
// Geant4 automatically calls its methods during the simulation - you never
// call Initialize() or ProcessHits() yourself.
class TripletSD : public G4VSensitiveDetector {
public:
    // Constructor: name = this SD's own name, hitsCollectionName = the name
    // of the collection it will produce (EventAction will look it up by this name)
    TripletSD(const G4String& name, const G4String& hitsCollectionName);

    ~TripletSD() override = default; // Nothing manual to clean up

    // Called automatically at the START of every event, before any stepping.
    // hce = "Hits Collection of this Event" - the container all SDs add their
    // collections into for the current event.
    void Initialize(G4HCofThisEvent* hce) override;

    // Called automatically every time a step occurs inside a volume this SD
    // is attached to. Returns true if a hit was actually recorded.
    G4bool ProcessHits(G4Step* step, G4TouchableHistory*) override;

private:
    // Pointer to the current event's hits collection. Re-created fresh
    // in Initialize() at the start of every event (old one is owned by
    // the framework once added to hce, so we don't delete it ourselves).
    TripletHitsCollection* fHitsCollection = nullptr;
};

#endif // TRIPLETSD_HH
