#ifndef TAGGERSD_HH
#define TAGGERSD_HH

#include "G4VSensitiveDetector.hh"
#include "TaggerHit.hh"

// Sensitive detector attached to every tagger scintillator. Same pattern
// as TripletSD, just decoding a single column index instead of column+layer.
class TaggerSD : public G4VSensitiveDetector {
public:
    TaggerSD(const G4String& name, const G4String& hitsCollectionName);
    ~TaggerSD() override = default;

    void Initialize(G4HCofThisEvent* hce) override;
    G4bool ProcessHits(G4Step* step, G4TouchableHistory*) override;

private:
    TaggerHitsCollection* fHitsCollection = nullptr;
};

#endif // TAGGERSD_HH
