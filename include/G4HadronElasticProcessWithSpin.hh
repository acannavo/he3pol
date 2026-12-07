//////////////////////////////////////////////////////////////////////
///
///   G4HadronElasticProcessWithSpin.hh
///
///   After the standard elastic final state is generated, the whole
/// final state (scattered projectile + recoil secondaries) is rotated
/// about the incident direction so that the projectile azimuth follows
/// asymmetry by analyzing power.
///
/// - Authors: Hoyong   Jeong   (hoyong5419@korea.ac.kr)
///            Antonino Cannavo (  acannavo@bnl.gov    )
///
//////////////////////////////////////////////////////////////////////



#ifndef G4HadronElasticProcessWithSpin_h
#define G4HadronElasticProcessWithSpin_h 1



///-------------------------------------------------------------------
/// Headers
///-------------------------------------------------------------------
#include "G4HadronElasticProcess.hh"



///-------------------------------------------------------------------
/// Class declaration
///-------------------------------------------------------------------
class G4HadronElasticProcessWithSpin : public G4HadronElasticProcess
{
	public:
	explicit G4HadronElasticProcessWithSpin(const G4String& name = "hadElastic");
	~G4HadronElasticProcessWithSpin() override = default;

	G4VParticleChange* PostStepDoIt(const G4Track& track, const G4Step& step) override;

	void SetAPMode(G4int m) { fAPMode = m; }
	G4int GetAPMode() const { return fAPMode; }

	// Data file: "lab_energy[MeV] cm_angle[deg] ap"
	void SetAPTable(const G4String& file);


	private:
	struct Block
	{
		G4double e = 0.;               // He3 lab kinetic energy
		std::vector<G4double> th, ap;  // theta_cm [rad], AP
	};

	G4double AnalyzingPower(G4double ekin, G4double thetaCM) const;
	static G4double EvalBlock(const Block& b, G4double th);
	static G4double MakeFrame(const G4ThreeVector& kin, const G4ThreeVector& pol, G4ThreeVector& ex, G4ThreeVector& ey); // returns p_perp
	static void RotateFinalState(G4ParticleChange* pc, const G4ThreeVector& kin, G4double dphi);

	G4int fAPMode = 0;
	std::vector<Block> fBlocks;  // Sort by energy
	G4int fNPrint = 0;
};



#endif
