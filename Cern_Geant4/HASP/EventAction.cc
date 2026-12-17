#include "EventAction.hh"
#include "G4Event.hh"
#include "G4HCofThisEvent.hh"
#include "G4SDManager.hh"
#include "G4AnalysisManager.hh"
#include "G4RunManager.hh"
#include "TaggerHit.hh"
#include "TripletHit.hh"
#include "DetectorConstruction.hh"
#include <vector>

void EventAction::EndOfEventAction(const G4Event* event) {
    // --- Look up collection IDs once, the first time this runs ---
    // These names ("TaggerHitsCollection" etc.) must EXACTLY match the
    // names given when TaggerSD/TripletSD were constructed back in
    // DetectorConstruction::ConstructSDandField().
    if (fTaggerHCID < 0) {
        fTaggerHCID  = G4SDManager::GetSDMpointer()->GetCollectionID("TaggerHitsCollection");
        fTripletHCID = G4SDManager::GetSDMpointer()->GetCollectionID("TripletHitsCollection");
    }

    // Get this event's hits-collection container. If somehow nothing was
    // recorded (shouldn't normally happen once SDs are attached), bail out.
    auto hce = event->GetHCofThisEvent();
    if (!hce) return;

    // Retrieve and cast each collection back to its concrete hit type -
    // G4HCofThisEvent stores them generically, so we cast using the ID.
    auto taggerHits  = static_cast<TaggerHitsCollection*>(hce->GetHC(fTaggerHCID));
    auto tripletHits = static_cast<TripletHitsCollection*>(hce->GetHC(fTripletHCID));
    if (!taggerHits || !tripletHits) return;

    // --- Find out how many columns/layers exist, from the geometry itself ---
    // Casting GetUserDetectorConstruction() back to our concrete class lets
    // us call the getters we added - this avoids hardcoding "5 columns" or
    // "3 layers" a second time in a totally different file, which would risk
    // EventAction and DetectorConstruction silently disagreeing if one changes.
    auto detConstruction = static_cast<const DetectorConstruction*>(
        G4RunManager::GetRunManager()->GetUserDetectorConstruction());
    G4int numColumns    = detConstruction->GetNumColumns();
    G4int tripletLayers = detConstruction->GetTripletLayers();

    // --- Accumulate energy per column ---
    // taggerEdep[col]            = total tagger energy for that column
    // tripletEdepByLayer[col][l] = energy in one specific triplet layer
    std::vector<G4double> taggerEdep(numColumns, 0.0);
    std::vector<std::vector<G4double>> tripletEdepByLayer(
        numColumns, std::vector<G4double>(tripletLayers, 0.0));

    // Loop over every tagger hit this event and add its energy into the
    // correct column's running total. A column's tagger may have produced
    // multiple hits (multiple steps), hence the "+=" accumulation.
    for (size_t i = 0; i < taggerHits->entries(); ++i) {
        auto hit = (*taggerHits)[i];
        if (hit->columnIndex >= 0 && hit->columnIndex < numColumns) {
            taggerEdep[hit->columnIndex] += hit->edep;
        }
    }

    // Same idea for triplet hits, but indexed by both column AND layer.
    for (size_t i = 0; i < tripletHits->entries(); ++i) {
        auto hit = (*tripletHits)[i];
        if (hit->columnIndex >= 0 && hit->columnIndex < numColumns &&
            hit->layerIndex  >= 0 && hit->layerIndex  < tripletLayers) {
            tripletEdepByLayer[hit->columnIndex][hit->layerIndex] += hit->edep;
        }
    }

    // --- Apply coincidence logic and write one ntuple row per column ---
    auto analysisManager = G4AnalysisManager::Instance();
    G4int eventID = event->GetEventID();

    for (G4int col = 0; col < numColumns; ++col) {
        // Count how many of this column's triplet layers were hit above threshold
        G4int layersHit = 0;
        G4double tripletTotal = 0.0;
        for (G4int layer = 0; layer < tripletLayers; ++layer) {
            G4double layerEdep = tripletEdepByLayer[col][layer];
            tripletTotal += layerEdep;
            if (layerEdep > fEnergyThreshold) {
                ++layersHit;
            }
        }

        // Coincidence condition: tagger fired AND at least 2 of 3 triplet
        // layers fired. This threshold (2-of-3) is a reasonable starting
        // point - tightening to 3-of-3 reduces accidental coincidences but
        // also reduces efficiency, a tradeoff worth exploring once this runs.
        G4bool taggerFired = taggerEdep[col] > fEnergyThreshold;
        G4bool coincidence = taggerFired && (layersHit >= 2);

        // Fill one row of the ntuple. Column index in FillNtuple*Column
        // (the "0", "1", "2"...) refers to which COLUMN OF THE TABLE this
        // is - matching the order CreateNtuple*Column calls were made in
        // RunAction's constructor. Don't confuse this with our detector
        // "column" variable - same word, two different meanings here.
        analysisManager->FillNtupleIColumn(0, eventID);
        analysisManager->FillNtupleIColumn(1, col);
        analysisManager->FillNtupleDColumn(2, taggerEdep[col]);
        analysisManager->FillNtupleDColumn(3, tripletTotal);
        analysisManager->FillNtupleIColumn(4, layersHit);
        analysisManager->FillNtupleIColumn(5, coincidence ? 1 : 0);
        analysisManager->AddNtupleRow();
    }
}
