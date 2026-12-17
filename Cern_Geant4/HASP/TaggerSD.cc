#include "TaggerSD.hh"
#include "G4SDManager.hh"
#include "G4Step.hh"
#include "G4HCofThisEvent.hh"
#include "G4TouchableHistory.hh"

TaggerSD::TaggerSD(const G4String& name, const G4String& hitsCollectionName)
    : G4VSensitiveDetector(name) {
    collectionName.insert(hitsCollectionName);
}

void TaggerSD::Initialize(G4HCofThisEvent* hce) {
    // Fresh collection every event, same reasoning as TripletSD
    fHitsCollection = new TaggerHitsCollection(SensitiveDetectorName, collectionName[0]);
    G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);
    hce->AddHitsCollection(hcID, fHitsCollection);
}

G4bool TaggerSD::ProcessHits(G4Step* step, G4TouchableHistory*) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return false;

    // Recall: in DetectorConstruction, the tagger's copy number was set
    // directly equal to the column index (no /10 encoding needed here,
    // since there's only one tagger per column - nothing to disambiguate).
    G4int columnIndex = step->GetPreStepPoint()->GetTouchableHandle()->GetCopyNumber();

    auto hit = new TaggerHit();
    hit->edep = edep;
    hit->columnIndex = columnIndex;
    fHitsCollection->insert(hit);

    return true;
}
