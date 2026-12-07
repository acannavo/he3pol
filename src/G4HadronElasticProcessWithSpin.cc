
////////////////////////////////////////////////////////////////////////////////
///
///   G4HadronElasticProcessWithSpin.cc
///
/// - Authors: Hoyong   Jeong   (hoyong5419@korea.ac.kr)
///            Antonino Cannavo (  acannavo@bnl.gov    )
///
////////////////////////////////////////////////////////////////////////////////



///-----------------------------------------------------------------------------
/// Headers
///-----------------------------------------------------------------------------
#include "Global.hh"
#include "G4HadronElasticProcessWithSpin.hh"

#include "G4NucleiProperties.hh"
#include "G4ParticleChange.hh"
#include "G4Track.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

#include <atomic>
#include <cmath>



///-----------------------------------------------------------------------------
/// Constructor
///-----------------------------------------------------------------------------
G4HadronElasticProcessWithSpin::G4HadronElasticProcessWithSpin(const G4String& name) : G4HadronElasticProcess(name)
{
	fAPMode = std::stoi(gCM -> Get("APMODE"));
	if ( fAPMode == 2 ) SetAPTable("data/He3He4_ap.dat");
}



///-----------------------------------------------------------------------------
/// Table
///-----------------------------------------------------------------------------
void G4HadronElasticProcessWithSpin::SetAPTable(const G4String& file)
{
	std::ifstream in(file);


	//----------------------------------------------------------
	// Is file open?
	//----------------------------------------------------------
	if ( ! in )
	{
		G4ExceptionDescription ed;
		ed << "Cannot open analyzing power table: " << file;
		G4Exception("G4HadronElasticProcessWithSpin::SetAPTable", "AP_001", FatalException, ed);

		return;
	}


	//----------------------------------------------------------
	// Read out content of the file
	//----------------------------------------------------------
	std::map<G4double, std::vector<std::pair<G4double, G4double>>> raw;
	std::string line;
	while ( std::getline(in, line) )
	{
		//--------------------------------------
		// Skip empty line or comments
		//--------------------------------------
		if ( line . empty() || line[0] == '#' ) continue;

		std::istringstream ss(line);
		G4double e  = 0.;
		G4double th = 0.;
		G4double ap = 0.;
		if ( ! (ss >> e >> th >> ap) ) continue;

		raw[e * MeV] . emplace_back(th * deg, ap);
	}
	
	fBlocks . clear();

	for ( auto& kv : raw )
	{
		auto& v = kv . second;

		//--------------------------------------
		// A single number cannot be used.
		//--------------------------------------
		if ( v . size() < 2 ) continue;

		std::sort(v . begin(), v . end());
		Block b;
		b . e = kv . first;

		for ( const auto& p : v )
		{
			b . th . push_back(p . first );
			b . ap . push_back(p . second);
		}
		fBlocks . push_back(std::move(b));
	}

	if ( fBlocks . empty() )
	{
		G4Exception("G4HadronElasticProcessWithSpin::SetAPTable", "AP_002", FatalException,
		            "No valid energy block (>= 2 angle points).");

		return;
	}

	G4cout << "[WithSpin] AP table: " << fBlocks . size() << " energy block(s) from " << file << G4endl;
}



///-----------------------------------------------------------------------------
/// Block evaluation
///-----------------------------------------------------------------------------
G4double G4HadronElasticProcessWithSpin::EvalBlock(const Block& b, G4double th)
{
	if ( th <= b . th . front() ) return b . ap . front();
	if ( th >= b . th . back()  ) return b . ap . back();

	auto it = std::upper_bound(b . th . begin(), b . th . end(), th);

	const std::size_t i = static_cast<std::size_t>(it - b . th . begin());
	const G4double f = (th - b . th[i - 1]) / (b . th[i] - b . th[i - 1]);

	return b . ap[i - 1] * (1. - f) + b . ap[i] * f;
}



///-----------------------------------------------------------------------------
/// AP as function of energy and angle
///-----------------------------------------------------------------------------
G4double G4HadronElasticProcessWithSpin::AnalyzingPower(G4double e, G4double th) const
{
	if ( fBlocks . empty() ) return 0.;

	if ( e <= fBlocks . front() . e ) return EvalBlock(fBlocks . front(), th);
	if ( e >= fBlocks . back()  . e ) return EvalBlock(fBlocks . back() , th);

	auto hi = std::upper_bound(fBlocks . begin(), fBlocks . end(), e,
		[](G4double x, const Block& b)
		{
			return x < b . e;
		}
	);

	auto lo = hi - 1;

	const G4double f = (e - lo->e) / (hi->e - lo->e);
	
	return EvalBlock(*lo, th) * (1. - f) + EvalBlock(*hi, th) * f;
}



///-----------------------------------------------------------------------------
/// Coordinate
///-----------------------------------------------------------------------------
G4double G4HadronElasticProcessWithSpin::MakeFrame(const G4ThreeVector& kin, const G4ThreeVector& pol, G4ThreeVector& ex, G4ThreeVector& ey)
{
	const G4ThreeVector pperp = pol - pol . dot(kin) * kin;
	const G4double pt = pperp . mag();


	//----------------------------------------------------------
	// y component of polarization
	//----------------------------------------------------------
	if ( pt > 1e-12 )
	{
		ey = pperp / pt;
	}
	//----------------------------------------------------------
	// in case no transverse pol
	//----------------------------------------------------------
	else
	{
		G4ThreeVector ref(1., 0., 0.);
		ref -= ref.dot(kin) * kin;
		if ( ref . mag2() < 1e-12 )
		{
			ref = G4ThreeVector(0., 1., 0.);
			ref -= ref.dot(kin) * kin;
		}

		ey = kin . cross(ref . unit());
	}


	//----------------------------------------------------------
	// ex = ey × ez
	//----------------------------------------------------------
	ex = ey . cross(kin);


	return pt;
}



///-----------------------------------------------------------------------------
/// Rotate
///-----------------------------------------------------------------------------
void G4HadronElasticProcessWithSpin::RotateFinalState(G4ParticleChange* pc, const G4ThreeVector& kin, G4double dphi)
{
	G4ThreeVector kout = *pc -> GetMomentumDirection();


	pc -> ProposeMomentumDirection(kout . rotate(dphi, kin));


	for ( G4int i = 0; i < pc -> GetNumberOfSecondaries(); ++i )
	{
		G4Track* sec = pc -> GetSecondary(i);
		G4ThreeVector d = sec -> GetMomentumDirection();
		sec -> SetMomentumDirection(d . rotate(dphi, kin));
	}
}



///-----------------------------------------------------------------------------
/// PostStepDoIt
///-----------------------------------------------------------------------------
G4VParticleChange* G4HadronElasticProcessWithSpin::PostStepDoIt(const G4Track& track,const G4Step& step)
{
	G4VParticleChange* vpc = G4HadronElasticProcess::PostStepDoIt(track, step);


	//----------------------------------------------------------
	// Original mode (APMODE = 0)
	//----------------------------------------------------------
	if ( fAPMode == 0 ) return vpc;


	auto* pc = dynamic_cast<G4ParticleChange*>(vpc);
	if ( pc == nullptr ) return vpc;


	//----------------------------------------------------------
	// Fetch track information
	//----------------------------------------------------------
	const G4ThreeVector kin = track . GetMomentumDirection() . unit();
	const G4ThreeVector pol = track . GetPolarization();


	//----------------------------------------------------------
	// For mode 2: don't have to do anything if pperp = 0
	//----------------------------------------------------------
	if ( fAPMode == 2 )
	{
		const G4ThreeVector pperp = pol - pol . dot(kin) * kin;
		if ( pperp . mag() < 1e-12 ) return vpc;
	}


	//----------------------------------------------------------
	// Polarization-based frame
	//----------------------------------------------------------
	G4ThreeVector ex, ey;
	const G4double pt = MakeFrame(kin, pol, ex, ey);


	//----------------------------------------------------------
	// Too small theta -> impossible to define phi
	//----------------------------------------------------------
	const G4ThreeVector kout = *pc -> GetMomentumDirection();
	const G4double sinTheta = kin . cross(kout) . mag();
	if ( sinTheta < 1e-6 ) return vpc;


	const G4double phiOld = std::atan2(kout . dot(ey), kout . dot(ex));
	G4double phiNew = phiOld;


	//----------------------------------------------------------
	// Test mode (APMODE = 1): phi is always 0 deg (left)
	//----------------------------------------------------------
	if ( fAPMode == 1 )
	{
		phiNew = 0.;
	}
	//----------------------------------------------------------
	// Custom mode (APMODE = 2): user-defined analyzing power
	//----------------------------------------------------------
	else if ( fAPMode == 2 )
	{
		//--------------------------------------
		// Apply only for He3 (spin 1/2) on He4 (spin 0)
		//--------------------------------------
		const G4Nucleus* tgt = GetTargetNucleus();
		if ( track . GetDefinition() -> GetPDGEncoding() != 1000020030
		  || tgt == nullptr
		  || tgt -> GetZ_asInt() != 2
		  || tgt -> GetA_asInt() != 4 )
		{
			return vpc;
		}

		//--------------------------------------
		// CM scattering angle?
		//--------------------------------------
		const G4double m1 = track . GetDefinition() -> GetPDGMass();
		const G4double m2 = G4NucleiProperties::GetNuclearMass(4, 2);
		const G4double T  = track.GetKineticEnergy();        // incident He3 lab energy
		const G4double E1 = T + m1;
		const G4double p1 = std::sqrt(T * (T + 2. * m1));
		const G4double beta = p1 / (E1 + m2);
		const G4double gamma = (E1 + m2) / std::sqrt(m1 * m1 + m2 * m2 + 2. * E1 * m2);

		const G4double Tp = pc -> GetEnergy();                // scattered  He3 energy
		const G4double Ep = Tp + m1;
		const G4double pp = std::sqrt(Tp * (Tp + 2. * m1));
		const G4double cosLab = kin . dot(kout);
		const G4double thetaCM = std::atan2(pp * sinTheta, gamma * (pp * cosLab - beta * Ep));  // 0..pi

		//--------------------------------------
		// AP(E, theta_cm) and pol
		//--------------------------------------
		G4double AP = AnalyzingPower(T, thetaCM);
		G4double ap = AP * pt;  // f(phi) = 1 + ap cos(phi)

		//--------------------------------------
		// ap = 0 case is trivial
		//--------------------------------------
		if ( ap == 0. ) return vpc;

		//--------------------------------------
		// ap should be in [-1, 1]
		//--------------------------------------
		if ( std::abs(ap) > 1. ) ap = (ap > 0 ? 1. : -1.);

		const G4double fmax = 1. + std::abs(ap);
		G4double phi = phiOld;
		for ( int it = 0; it < 1000; ++it )
		{
			const G4double ph = CLHEP::twopi * G4UniformRand();
			if ( G4UniformRand() * fmax < 1. + ap * std::cos(ph) )
			{
				phi = ph;
				break;
			}
		}
		phiNew = phi;
	}


	//----------------------------------------------------------
	// Apply phi sampling to the particle change
	//----------------------------------------------------------
	RotateFinalState(pc, kin, phiNew - phiOld);


	return vpc;
}
