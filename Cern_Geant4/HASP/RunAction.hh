#ifndef RUNACTION_HH
#define RUNACTION_HH

#include "G4UserRunAction.hh" // Base class for run-level setup/teardown

class G4Run; // Forward declaration, same reasoning as in PrimaryGeneratorAction.hh

// Handles the start/end of an entire RUN (a run = a batch of many events,
// e.g. everything triggered by one /run/beamOn command). This is where we
// open the output file and define its column structure ONCE, rather than
// re-doing that work for every single event.
class RunAction : public G4UserRunAction {
public:
    RunAction();
    ~RunAction() override = default;

    // Called automatically at the START of a run (on master AND each worker
    // thread in MT mode) - this is where we open the output file.
    void BeginOfRunAction(const G4Run* run) override;

    // Called automatically at the END of a run - this is where we write
    // and close the output file. In MT mode, Geant4's analysis manager
    // automatically merges each worker thread's data into one file.
    void EndOfRunAction(const G4Run* run) override;
};

#endif // RUNACTION_HH
