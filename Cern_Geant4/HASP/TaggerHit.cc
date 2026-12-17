#include "TaggerHit.hh"

// One definition of the thread-local allocator pointer per thread,
// matching the extern declaration in TaggerHit.hh.
G4ThreadLocal G4Allocator<TaggerHit>* TaggerHitAllocator = nullptr;
