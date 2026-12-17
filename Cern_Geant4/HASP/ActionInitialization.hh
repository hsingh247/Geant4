#ifndef ACTIONINITIALIZATION_HH
#define ACTIONINITIALIZATION_HH

#include "G4VUserActionInitialization.hh" // Base class Geant4 expects for this purpose

// In multithreaded Geant4, "user action" objects (PrimaryGeneratorAction,
// RunAction, EventAction) must be created FRESH on each worker thread,
// the same way ConstructSDandField() works for sensitive detectors.
// ActionInitialization is the single place that tells Geant4 which
// actions to create, and Geant4 calls Build() once per worker thread
// automatically.
class ActionInitialization : public G4VUserActionInitialization {
public:
    ActionInitialization() = default;
    ~ActionInitialization() override = default;

    // Called once on the MASTER thread. The master thread doesn't simulate
    // events itself in MT mode, so it only needs RunAction (for the
    // begin/end-of-run file handling, including the final ntuple merge).
    void BuildForMaster() const override;

    // Called once on EACH WORKER thread - these threads do the actual
    // event simulation, so they need the full set of actions.
    void Build() const override;
};

#endif // ACTIONINITIALIZATION_HH
