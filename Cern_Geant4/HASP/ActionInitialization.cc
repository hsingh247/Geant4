#include "ActionInitialization.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"

void ActionInitialization::BuildForMaster() const {
    // SetUserAction() is inherited from the base class - it registers the
    // given action object with Geant4's internals. We don't store these
    // pointers ourselves; Geant4 takes ownership and handles cleanup.
    SetUserAction(new RunAction());
}

void ActionInitialization::Build() const {
    SetUserAction(new PrimaryGeneratorAction());
    SetUserAction(new RunAction());
    SetUserAction(new EventAction());
}
