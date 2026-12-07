////////////////////////////////////////////////////////////////////////////////
///
///   printSONIKDXS.C
///
///   This is a script that outputs differential cross-sections based on the
/// SONIK parametrization, with intervals of 0.1 MeV and 1 degree in CM frame.
/// The output is saved in a `data` directory and subsequently used for
/// t-sampling in custom hadronic elastic scattering simulations.
///
/// Hoyong Jeong
/// Antonino Cannavo
///
////////////////////////////////////////////////////////////////////////////////


///-----------------------------------------------------------------------------
/// Headers
///-----------------------------------------------------------------------------
#include "He3He4_Elastic.C"



///-----------------------------------------------------------------------------
/// A function that returns rutherford XS by given lab kinetic energy, thetaCM in He3-He4 scattering
///-----------------------------------------------------------------------------
double ruth_mb(double tlab, double thetaCM_deg, double m1 = 2808.391, double m2 = 3727.379, int z1 = 2, int z2 = 2)
{
	const double e2  = 1.439964;                       // alpha*hbar*c [MeV fm]
	const double ecm = tlab * m2 / (m1 + m2);          // CM kinetic energy [MeV]
	const double s   = std::sin(0.5 * thetaCM_deg * TMath::DegToRad());
	const double a   = z1 * z2 * e2 / (4.0 * ecm);     // [fm]

	return 10.0 * a * a / (s * s * s * s);             // 1 fm^2 = 10 mb
}



///-----------------------------------------------------------------------------
/// Main macro function
///-----------------------------------------------------------------------------
void printSONIKDXS()
{
	//----------------------------------------------------------
	// Header text
	//----------------------------------------------------------
	cout << "# 4He(3He       3He)4He elastic  4-6 MeV (3He lab energy)"    << endl;
	cout << "# By Paneru's SONIK parametrization subtracted by Rutherford" << endl;
	cout << "# Elab[MeV]     theta_cm[deg]   dsigma/dOmega[mb/sr]"         << endl;


	//----------------------------------------------------------
	// Looping over kinetic energies, from 4 to 6 MeV with interval of 0.1 MeV
	//----------------------------------------------------------
	double dxs = 0.;
	for ( unsigned short int energy = 40; energy <= 60; ++energy )
	{
		//--------------------------------------
		// Looping over angles, from 1 to 180  deg with interval of 1 deg
		//--------------------------------------
		for ( unsigned short int angle = 1; angle <= 180; ++angle )
		{
			//------------------
			// Calculate
			//------------------
			dxs = He3He4_CrossSectionCM(.1 * energy, 1. * angle) - ruth_mb(.1 * energy, 1. * angle);

			//------------------
			// Negative value not allowed
			//------------------
			dxs = dxs < 0 ? 0. : dxs;

			//------------------
			// Prevent too much value in low angle
			//------------------
			dxs = dxs > 1.e4 ? 0. : dxs;

			//------------------
			// Print
			//------------------
			cout << .1 * energy << " " << angle << " " << dxs << endl;
		}
	}


	return;
}
