#include "G4Run.hh"
#include "G4SystemOfUnits.hh"

#include "RunAct.hh"
#include "Ana.hh"
#include "HitData.hh"



RunAct::RunAct() : G4UserRunAction()
{
	//------------------------------------------------
	// Create analysis manager
	// The choice of analysis technology is done via
	// selectin of a namespace in Ana.hh
	//------------------------------------------------
	G4AnalysisManager* AM = G4AnalysisManager::Instance();
	G4cout << "Using " << AM -> GetType() << G4endl;


	//------------------------------------------------
	// Default settings
	//------------------------------------------------
	AM -> SetVerboseLevel(0);


	//------------------------------------------------
	// Creating ntuple
	//------------------------------------------------
	AM -> CreateNtuple("tree", "events");
	AM -> CreateNtupleIColumn("eventID" );                // Column ID =  0
	AM -> CreateNtupleDColumn("xPV"     );                // Column ID =  1
	AM -> CreateNtupleDColumn("yPV"     );                // Column ID =  2
	AM -> CreateNtupleDColumn("zPV"     );                // Column ID =  3
	AM -> CreateNtupleIColumn("stripID3");                // Column ID =  4
	AM -> CreateNtupleIColumn("stripID4");                // Column ID =  5
	AM -> CreateNtupleDColumn("time3"   );                // Column ID =  6
	AM -> CreateNtupleDColumn("time4"   );                // Column ID =  7
	AM -> CreateNtupleDColumn("theta3"  );                // Column ID =  8
	AM -> CreateNtupleDColumn("theta4"  );                // Column ID =  9
	AM -> CreateNtupleDColumn("energy3" );                // Column ID = 10
	AM -> CreateNtupleDColumn("energy4" );                // Column ID = 11
	AM -> CreateNtupleIColumn("stripID", gHit . stripID); // Column ID = 12
	AM -> CreateNtupleDColumn("t"      , gHit . t      ); // Column ID = 13
	AM -> CreateNtupleDColumn("dE"     , gHit . dE     ); // Column ID = 14
	AM -> FinishNtuple();
}



RunAct::~RunAct()
{
//	delete G4AnalysisManager::Instance();
}



void RunAct::BeginOfRunAction(const G4Run* /*run*/)
{
	//------------------------------------------------
	// Inform the runManager to save random number seed
	//------------------------------------------------
//	G4RunManager::GetRunManager()->SetRandomNumberStore(true);


	//------------------------------------------------
	// Get analysis manager
	//------------------------------------------------
	G4AnalysisManager* AM = G4AnalysisManager::Instance();


	//------------------------------------------------
	// Open an output file
	// The default file name is set in RunAct::RunAct(),
	// it can be overwritten in a macro
	//------------------------------------------------
	// Get current time to include it to file name
	// This time info is going to be used to generate output file name.
	time_t rawTime;
	struct tm* timeInfo;
	char buffer[80];
	time(&rawTime);
	timeInfo = localtime(&rawTime);
	strftime(buffer, sizeof(buffer), "%Y-%m-%d_%H-%M-%S", timeInfo);
	std::string sTime(buffer);

	// Open an output file
	// The default file name is set in LSRunAct::LSRunAct(),
	// and it can be overwritten in a macro
	G4String fileName = "he3pol_";
	fileName += sTime;
	fileName += ".root";
	G4cout << fileName << G4endl;

	AM -> OpenFile(fileName);
	G4cout << "Using " << AM -> GetType() << G4endl;
}



void RunAct::EndOfRunAction(const G4Run* /*run*/)
{
	//------------------------------------------------
	// Save histograms & ntuple
	//------------------------------------------------
	G4AnalysisManager* AM = G4AnalysisManager::Instance();
	AM -> Write();
	AM -> CloseFile();
}
