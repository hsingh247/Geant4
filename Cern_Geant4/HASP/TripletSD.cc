#include "TripletSD.hh"
#include "G4SDManager.hh"       // Singleton manager that tracks all SDs and collection IDs
#include "G4Step.hh"            // Represents one discrete step of a particle's path
#include "G4HCofThisEvent.hh"   // Container of all hits collections for the current event
#include "G4TouchableHistory.hh"// Lets us identify exactly which physical volume a step was in

// Constructor: pass our name up to the base class, and register the name
// of the hits collection we will produce. collectionName is a member
// inherited from G4VSensitiveDetector - it's a list because an SD could
// technically produce more than one named collection (ours only has one).
TripletSD::TripletSD(const G4String& name, const G4String& hitsCollectionName)
    : G4VSensitiveDetector(name) {
    collectionName.insert(hitsCollectionName);
}

// Runs automatically at the start of every event
void TripletSD::Initialize(G4HCofThisEvent* hce) {
    // Create a brand new, empty hits collection for this event.
    // SensitiveDetectorName and collectionName[0] are inherited members
    // identifying which SD and which named collection this belongs to.
    fHitsCollection = new TripletHitsCollection(SensitiveDetectorName, collectionName[0]);

    // Ask the SD manager to convert our collection's NAME into its
    // integer ID (string lookups are slow, so this is resolved once
    // and IDs are used internally from here on).
    G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);

    // Register our fresh collection into this event's master container,
    // so EventAction can retrieve it later by this same ID.
    hce->AddHitsCollection(hcID, fHitsCollection);
}

// Runs automatically every time a step happens inside an attached volume
G4bool TripletSD::ProcessHits(G4Step* step, G4TouchableHistory*) {
    // How much energy was deposited in the material during this step
    G4double edep = step->GetTotalEnergyDeposit();

    // Ignore steps that deposited no energy (e.g. a particle just passing
    // through empty space inside the volume's bounding region) - no point
    // recording a hit with zero physics content.
    if (edep <= 0.) return false;

    // GetPreStepPoint() = the step's starting point (Geant4 convention:
    // read geometry info from the pre-step point).
    // GetTouchableHandle() = identifies exactly which physical volume,
    // including its full placement in the geometry hierarchy.
    // GetCopyNumber() = the integer we assigned in G4PVPlacement back in
    // DetectorConstruction (columnIndex * 10 + layer).
    G4int copyNo = step->GetPreStepPoint()->GetTouchableHandle()->GetCopyNumber();

    // Decode column and layer back out of that single integer
    G4int column = copyNo / 10;  // integer division strips the layer digit
    G4int layer  = copyNo % 10;  // remainder gives just the layer digit

    // Create a new hit object (uses our custom pool allocator from TripletHit.hh)
    auto hit = new TripletHit();
    hit->edep = edep;
    hit->columnIndex = column;
    hit->layerIndex  = layer;

    // Add it to this event's collection
    fHitsCollection->insert(hit);

    return true; // we did record a hit
}
