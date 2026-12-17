#ifndef TAGGERHIT_HH
#define TAGGERHIT_HH

#include "G4VHit.hh"
#include "G4THitsCollection.hh"
#include "G4Allocator.hh"
#include "G4ThreadLocal.hh"

// One recorded energy deposit in a tagger scintillator. Simpler than
// TripletHit because each column only has ONE tagger - no layer index needed.
class TaggerHit : public G4VHit {
public:
    TaggerHit() = default;
    ~TaggerHit() override = default;

    inline void* operator new(size_t);
    inline void  operator delete(void* hit);

    G4double edep = 0.;      // energy deposited in this step (MeV)
    G4int columnIndex = -1;  // which column this tagger belongs to
};

using TaggerHitsCollection = G4THitsCollection<TaggerHit>;

extern G4ThreadLocal G4Allocator<TaggerHit>* TaggerHitAllocator;

inline void* TaggerHit::operator new(size_t) {
    if (!TaggerHitAllocator) {
        TaggerHitAllocator = new G4Allocator<TaggerHit>;
    }
    return (void*)TaggerHitAllocator->MallocSingle();
}

inline void TaggerHit::operator delete(void* hit) {
    TaggerHitAllocator->FreeSingle((TaggerHit*)hit);
}

#endif // TAGGERHIT_HH
