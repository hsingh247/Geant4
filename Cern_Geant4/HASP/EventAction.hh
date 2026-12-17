#ifndef EVENTACTION_HH
#define EVENTACTION_HH

#include "G4UserEventAction.hh" // Base class for per-event logic

class G4Event;

// Runs at the end of every event: reads the hits collections produced by
// TaggerSD and TripletSD, groups them by column, and decides per-column
// whether a "coincidence" happened (tagger hit + at least 2 of 3 triplet
// layers hit) - then writes one row per column to the output ntuple.
class EventAction : public G4UserEventAction {
public:
    EventAction() = default;
    ~EventAction() override = default;

    void EndOfEventAction(const G4Event* event) override;

private:
    // Collection IDs are looked up by NAME once (lazily, on first use) and
    // cached here, since repeated name lookups would be wasteful - this
    // mirrors the same "ID instead of string" optimization you saw inside
    // TripletSD::Initialize().
    G4int fTaggerHCID  = -1;
    G4int fTripletHCID = -1;

    // Minimum energy deposit (MeV) for a hit to "count" - filters out
    // negligible energy deposits that wouldn't trigger a real detector.
    G4double fEnergyThreshold = 0.05; // MeV, a reasonable starting guess
};

#endif // EVENTACTION_HH
