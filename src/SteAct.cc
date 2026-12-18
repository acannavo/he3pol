////////////////////////////////////////////////////////////////////////////////
///
///   SteAct.cc
///
/// - Description
///   Definitions of SteAct class's member functions. Details of user
/// actions are here.
///
///
/// - Authors
///   Hoyong   Jeong   (hoyong5419@korea.ac.kr)
///   Antonino Cannavo (  acannavo@bnl.gov    )
///
////////////////////////////////////////////////////////////////////////////////



////////////////////////////////////////////////////////////////////////////////
/// Headers
////////////////////////////////////////////////////////////////////////////////
#include "G4VProcess.hh"
#include "G4SystemOfUnits.hh"
#include "G4RunManager.hh"
#include "SteAct.hh"
#include "EveAct.hh"
#include "HitData.hh"



////////////////////////////////////////////////////////////////////////////////
/// Constructor
////////////////////////////////////////////////////////////////////////////////
SteAct::SteAct(EveAct* EA) : G4UserSteppingAction(), m_EA(EA)
{
}



////////////////////////////////////////////////////////////////////////////////
/// Destructor
////////////////////////////////////////////////////////////////////////////////
SteAct::~SteAct()
{
}



////////////////////////////////////////////////////////////////////////////////
/// User action
////////////////////////////////////////////////////////////////////////////////
void SteAct::UserSteppingAction(const G4Step* step)
{
	//------------------------------------------------------------------------------
	// Who am I? Where am I? What am I undergoing?
	//------------------------------------------------------------------------------
	//----------------------------------------------------------
	// Track ID
	//----------------------------------------------------------
	G4Track* track = step -> GetTrack();
//	G4int trackID = track -> GetTrackID();


	//----------------------------------------------------------
	// Particle name
	//----------------------------------------------------------
	G4String parName = track -> GetDefinition() -> GetParticleName();


	//----------------------------------------------------------
	// Particle ID
	//----------------------------------------------------------
//	G4int parID = track -> GetDefinition() -> GetPDGEncoding();


	//----------------------------------------------------------
	// Particle charge
	//----------------------------------------------------------
//	G4int parCharge = track -> GetDefinition() -> GetPDGCharge();


	//----------------------------------------------------------
	// Step points
	//----------------------------------------------------------
	G4StepPoint* preStepPoint  = step -> GetPreStepPoint();
	G4StepPoint* postStepPoint = step -> GetPostStepPoint();


	//----------------------------------------------------------
	// Process name
	//----------------------------------------------------------
//	const G4VProcess* creProc = track -> GetCreatorProcess();
//	G4String procName = postStepPoint -> GetProcessDefinedStep() -> GetProcessName();


	//----------------------------------------------------------
	// Physical volume
	//----------------------------------------------------------
	G4String namePrePV = preStepPoint -> GetPhysicalVolume() -> GetName();
	G4String namePostPV;
	G4VPhysicalVolume* postPV = postStepPoint -> GetPhysicalVolume();
	if ( postPV != 0 ) namePostPV = postPV -> GetName();
	else namePostPV = "outside";


	//----------------------------------------------------------
	// Status
	//----------------------------------------------------------
//	G4StepStatus preStat  = preStepPoint  -> GetStepStatus();
//	G4StepStatus postStat = postStepPoint -> GetStepStatus();


	//----------------------------------------------------------
	// Position
	//----------------------------------------------------------
	G4ThreeVector prePos  = preStepPoint  -> GetPosition();
//	G4ThreeVector postPos = postStepPoint -> GetPosition();


	//----------------------------------------------------------
	// Momentum
	//----------------------------------------------------------
//	G4ThreeVector preMom  = preStepPoint  -> GetMomentum();
//	G4ThreeVector postMom = postStepPoint -> GetMomentum();


	//----------------------------------------------------------
	// Kinetic energy
	//----------------------------------------------------------
	G4double preKinEgy  = preStepPoint  -> GetKineticEnergy();
	G4double postKinEgy = postStepPoint -> GetKineticEnergy();


	//----------------------------------------------------------
	// Energy deposition
	//----------------------------------------------------------
	G4double eDepTotal = step -> GetTotalEnergyDeposit();
	G4double eDepNoIon = step -> GetNonIonizingEnergyDeposit();
	G4double eDep      = eDepTotal - eDepNoIon;  // Read by silicon sensor


	//----------------------------------------------------------
	// Global time
	//----------------------------------------------------------
	G4double preTime  = preStepPoint  -> GetGlobalTime();
	G4double postTime = postStepPoint -> GetGlobalTime();



	//------------------------------------------------------------------------------
	// Recording
	//------------------------------------------------------------------------------
	//----------------------------------------------------------
	// We only care about strips
	//----------------------------------------------------------
	if ( namePrePV != "pvStrip"                   ) return;
//	if ( parName   != "He3" && parName != "alpha" ) return;

	G4TouchableHandle touchable = preStepPoint -> GetTouchableHandle();


	//----------------------------------------------------------
	// Strip number (0 to 34)
	//----------------------------------------------------------
	G4int stripID = touchable -> GetCopyNumber();


	//----------------------------------------------------------
	// Left or right? 
	//----------------------------------------------------------
	G4VPhysicalVolume* motherVolume = touchable -> GetVolume(1);
	const G4String& motherName = motherVolume -> GetName(); // "pvDetLeft" or "pVDetRight"
	G4double theta = std::atan2(std::hypot(prePos . x(), prePos . y()), prePos . z());


	//----------------------------------------------------------
	// Revert ID for the right
	//----------------------------------------------------------
	G4int side = ( motherName == "pvDetLeft" ) ? 0 : 1;
	if ( side == 1 ) stripID = 34 - stripID;


	//----------------------------------------------------------
	// Strip channel grouping
	//----------------------------------------------------------
	if      ( stripID ==  0 | stripID ==  1 | stripID ==  2 ) stripID =  0;
	else if ( stripID ==  3 | stripID ==  4 | stripID ==  5 ) stripID =  1;
	else if ( stripID ==  6 | stripID ==  7 | stripID ==  8 ) stripID =  2;
	else if ( stripID ==  9 | stripID == 10 | stripID == 11 ) stripID =  3;
	else if ( stripID == 12 | stripID == 13 | stripID == 14 ) stripID =  4;
	else if ( stripID == 15 | stripID == 16 | stripID == 17 ) stripID =  5;
	else if ( stripID == 18 | stripID == 19 | stripID == 20 ) stripID =  6;
	else if ( stripID == 21 | stripID == 22 | stripID == 23 ) stripID =  7;
	else if ( stripID == 24 | stripID == 25 | stripID == 26 ) stripID =  8;
	else if ( stripID == 27 | stripID == 28 | stripID == 29 ) stripID =  9;
	else if ( stripID == 30 | stripID == 31 | stripID == 32 ) stripID = 10;
	else if ( stripID == 33 | stripID == 34                 ) stripID = 11;


	//----------------------------------------------------------
	// Combine ID
	//----------------------------------------------------------
    G4int uniqueStripID = side * 100 + stripID;  // ex: Left strip 5 -> 5, Right strip 5 -> 105


	//----------------------------------------------------------
	// Record MC truth
	//----------------------------------------------------------
	if      ( parName == "He3"   )
	{
		m_EA -> SetHe3(uniqueStripID, preTime / ns, theta / degree, preKinEgy / MeV);
	}
	else if ( parName == "alpha" )
	{
		m_EA -> SetHe4(uniqueStripID, preTime / ns, theta / degree, preKinEgy / MeV);
		m_EA -> SetPV(track -> GetVertexPosition());
	}


	//----------------------------------------------------------
	// Record sensor signal
	//----------------------------------------------------------
	gHit . stripID . push_back(uniqueStripID);
	gHit . t       . push_back(preTime / ns );
	gHit . dE      . push_back(eDep    / MeV);
}
