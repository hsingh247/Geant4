#ifndef TRIPLETHIT_HH          // Include guard: prevents this file from being
#define TRIPLETHIT_HH          // pasted into the same compilation twice if multiple
                                // files #include it.

#include "G4VHit.hh"            // Base class all Geant4 "hit" objects must inherit from
#include "G4THitsCollection.hh" // Template for a collection (list) of hits
#include "G4Allocator.hh"       // Geant4's fast custom memory allocator system
#include "G4ThreadLocal.hh"     // Macro for declaring per-thread (not shared) variables

// TripletHit represents ONE recorded energy deposit inside a triplet scintillator.
// Geant4 may create many of these per event - one each time a step deposits
// energy inside a sensitive volume.
class TripletHit : public G4VHit {
public:
    TripletHit() = default;          // Default constructor: data members below get
                                      // their default values automatically (see bottom).
    ~TripletHit() override = default; // Default destructor: nothing manual to clean up.

    // --- Custom memory management (explained below the class) ---
    inline void* operator new(size_t);     // Overrides how "new TripletHit()" allocates memory
    inline void  operator delete(void* hit); // Overrides how that memory gets freed

    // --- The actual physics data this hit stores ---
    G4double edep = 0.;        // Energy deposited in this step (Geant4 default unit: MeV)
    G4int columnIndex = -1;    // Which column (0,1,2,...) - decoded from copy number
    G4int layerIndex  = -1;    // Which triplet layer (0,1,2) - decoded from copy number
};

// A "HitsCollection" is just a list of TripletHit objects, scoped to one event.
// G4THitsCollection<TripletHit> is Geant4's template wrapper around a vector
// of hits, with extra bookkeeping (an ID, a name) the framework needs.
using TripletHitsCollection = G4THitsCollection<TripletHit>;

// --- Why custom new/delete? ---
// Plain C++ "new" goes through the general-purpose heap allocator, which is
// slow when you're creating and destroying thousands of small objects every
// single event (which is exactly what happens here). Geant4 provides a
// pool allocator (G4Allocator) tuned for this "many small same-size objects"
// pattern. G4ThreadLocal means each worker thread gets its OWN allocator
// instance - required for thread safety in multithreaded mode.
extern G4ThreadLocal G4Allocator<TripletHit>* TripletHitAllocator;

// Called automatically whenever code does "new TripletHit()"
inline void* TripletHit::operator new(size_t) {
    // Lazily create this thread's allocator the first time it's needed
    if (!TripletHitAllocator) {
        TripletHitAllocator = new G4Allocator<TripletHit>;
    }
    // Ask the pool allocator for memory for exactly one TripletHit
    return (void*)TripletHitAllocator->MallocSingle();
}

// Called automatically whenever code does "delete hitPointer"
inline void TripletHit::operator delete(void* hit) {
    // Return the memory to the same pool it came from
    TripletHitAllocator->FreeSingle((TripletHit*)hit);
}

#endif // TRIPLETHIT_HH (matches the #ifndef at the top)
