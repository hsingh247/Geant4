#include "PrimaryGeneratorAction.hh"
#include "G4Event.hh"             // Holds everything about one simulated event
#include "G4ParticleTable.hh"     // Looks up particle definitions by name
#include "G4SystemOfUnits.hh"     // Unit constants: cm, GeV, etc.
#include "G4PhysicalConstants.hh" // CLHEP::pi
#include "Randomize.hh"           // G4UniformRand() - Geant4's random number source
#include <cmath>

PrimaryGeneratorAction::PrimaryGeneratorAction() {
    // A G4ParticleGun fires exactly one primary particle per event.
    // The "1" argument means "one particle per GeneratePrimaries() call".
    fParticleGun = new G4ParticleGun(1);

    // Look up the muon (negative) particle definition from Geant4's
    // built-in particle table by its standard name string.
    auto particleTable = G4ParticleTable::GetParticleTable();
    auto muonDef = particleTable->FindParticle("mu-");
    fParticleGun->SetParticleDefinition(muonDef);

    // These get overwritten every event in GeneratePrimaries(), but the
    // gun requires SOME initial values to exist before first use.
    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0, -1, 0));
    fParticleGun->SetParticleEnergy(3.0 * GeV);
    fParticleGun->SetParticlePosition(G4ThreeVector(0, fThrowY * cm, 0));
}

PrimaryGeneratorAction::~PrimaryGeneratorAction() {
    delete fParticleGun; // We allocated it with "new", so we own its cleanup
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event) {
    // ---------------- Angular sampling: cos^2(theta) distribution ----------------
    // Real cosmic ray muons arrive more often from straight overhead than
    // from shallow angles, following roughly a cos^2(theta) intensity law,
    // where theta is the "zenith angle" measured from straight down.
    //
    // We use REJECTION SAMPLING to draw from this distribution:
    //   1. Pick a random candidate angle theta, uniformly between 0 and 90 degrees.
    //   2. Compute the "acceptance probability" cos^2(theta) for that angle.
    //   3. Pick a random number 0-1; if it's BELOW the acceptance probability,
    //      keep this theta. Otherwise, throw it away and try again.
    // Angles near 0 (straight down) have acceptance probability near 1,
    // so they're rarely rejected. Angles near 90 degrees (horizontal) have
    // acceptance probability near 0, so they're almost always rejected -
    // which is exactly the physical behavior we want.
    G4double theta;
    G4double cosTheta;
    do {
        theta = G4UniformRand() * (CLHEP::pi / 2.0); // candidate, 0 to 90 degrees in radians
        cosTheta = std::cos(theta);
    } while (G4UniformRand() > cosTheta * cosTheta); // reject/retry until accepted

    // Azimuthal angle (compass direction) has no preferred direction -
    // muons arrive equally from all sides - so this is simple uniform sampling.
    G4double phi = G4UniformRand() * 2.0 * CLHEP::pi;

    // Convert the spherical angles (theta from vertical, phi around vertical)
    // into a direction vector. Our "vertical" axis is y (muons travel in -y).
    G4double sinTheta = std::sin(theta);
    G4double dirX = sinTheta * std::cos(phi);
    G4double dirZ = sinTheta * std::sin(phi);
    G4double dirY = -cosTheta; // negative: muon travels DOWNWARD

    G4ThreeVector direction(dirX, dirY, dirZ);
    fParticleGun->SetParticleMomentumDirection(direction);

    // ---------------- Energy sampling (simplified) ----------------
    // Real cosmic muon energy spectra are NOT uniform - they peak around
    // a few GeV and fall off at higher energies (roughly following a
    // power law). Uniform sampling between min/max is a simplification
    // to get you running; replacing this with the Gaisser parameterization
    // is a natural improvement once the basic simulation works end to end.
    G4double energy = fMinEnergy + G4UniformRand() * (fMaxEnergy - fMinEnergy);
    fParticleGun->SetParticleEnergy(energy * GeV);

    // ---------------- Position sampling ----------------
    // Spread the starting position randomly over a rectangular area above
    // the column row, so muons don't all travel down the exact same line.
    G4double x0 = (G4UniformRand() - 0.5) * 2.0 * fThrowHalfX;
    G4double z0 = (G4UniformRand() - 0.5) * 2.0 * fThrowHalfZ;
    fParticleGun->SetParticlePosition(G4ThreeVector(x0 * cm, fThrowY * cm, z0 * cm));

    // Finally, tell the gun to actually generate this event's primary
    // particle using all the settings configured above.
    fParticleGun->GeneratePrimaryVertex(event);
}
