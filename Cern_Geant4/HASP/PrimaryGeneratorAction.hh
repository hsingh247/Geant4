#ifndef PRIMARYGENERATORACTION_HH
#define PRIMARYGENERATORACTION_HH

#include "G4VUserPrimaryGeneratorAction.hh" // Base class Geant4 expects for event generation
#include "G4ParticleGun.hh"                 // The simplest Geant4 tool for firing one particle per event

class G4Event; // Forward declaration - we only need a pointer/reference to
                // this type here, so a full #include isn't required, which
                // keeps compile times a little faster.

// Generates one cosmic muon per event, sampled from a simplified
// angular (cos^2 theta) and energy distribution, fired from above
// the column row down toward the detectors.
class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction {
public:
    PrimaryGeneratorAction();
    ~PrimaryGeneratorAction() override;

    // Called automatically by Geant4 at the start of every event - this
    // is where we randomize the muon's direction, energy, and position.
    void GeneratePrimaries(G4Event* event) override;

private:
    G4ParticleGun* fParticleGun = nullptr;

    // --- Tunable source parameters ---
    G4double fMinEnergy = 1.0;   // GeV, lower bound of simplified energy sampling
    G4double fMaxEnergy = 10.0;  // GeV, upper bound

    G4double fThrowHalfX = 100.0; // cm, half-width of the area muons are thrown from (x)
    G4double fThrowHalfZ = 30.0;  // cm, half-width of the area muons are thrown from (z)
    G4double fThrowY     = 25.0;  // cm, fixed height muons are generated at (above the taggers)
};

#endif // PRIMARYGENERATORACTION_HH
