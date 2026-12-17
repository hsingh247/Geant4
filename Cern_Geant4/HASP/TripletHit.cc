#include "TripletHit.hh"   // Brings in the declaration we're defining below

// Every "extern" declaration in a header needs exactly ONE matching definition
// somewhere in a .cc file - this is that definition. It starts as nullptr;
// the first call to "new TripletHit()" on each thread will allocate the
// actual G4Allocator object (see TripletHit.hh operator new).
G4ThreadLocal G4Allocator<TripletHit>* TripletHitAllocator = nullptr;
