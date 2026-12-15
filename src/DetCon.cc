////////////////////////////////////////////////////////////////////////////////
///
///   DetCon.cc
///
///   Definitions of DetCon class's member functions. And it describes geometry
/// of simulation.
///
/// - Author: Hoyong   Jeong   (hoyong5419@korea.ac.kr)
///           Antonino Cannavo (  acannavo@bnl.gov    )
///
////////////////////////////////////////////////////////////////////////////////



///-----------------------------------------------------------------------------
/// Headers
///-----------------------------------------------------------------------------
#include "G4VPhysicalVolume.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4GDMLParser.hh"

#include "DetCon.hh"
#include "Global.hh"
#include "FirstElasticBiasOperator.hh"



///-----------------------------------------------------------------------------
/// Constructor
///-----------------------------------------------------------------------------
DetCon::DetCon()
{
	ConstructMaterials();
	DefineDimensions();
}



///-----------------------------------------------------------------------------
/// Destructor
///-----------------------------------------------------------------------------
DetCon::~DetCon()
{
	DestructMaterials();
}



///-----------------------------------------------------------------------------
/// Define dimensions
///-----------------------------------------------------------------------------
void DetCon::DefineDimensions()
{
	///---------------------------------------------------------
	/// World dimensions: Laboratory size
	///---------------------------------------------------------
	labX = 500.0*mm; // World x dimension
	labY = 500.0*mm; // World y dimension
	labZ = 500.0*mm; // World z dimension


	///---------------------------------------------------------
	/// Biased target dimensions
	///---------------------------------------------------------
	tarX =   5.0*mm; // Target x dimension
	tarY =   5.0*mm; // Target y dimension
	tarZ =  30.0*mm; // Target z dimension
}



///-----------------------------------------------------------------------------
/// Construc geometry
///-----------------------------------------------------------------------------
G4VPhysicalVolume* DetCon::Construct()
{
	///---------------------------------------------------------
	/// Geometry from GDML
	///---------------------------------------------------------
	G4GDMLParser gdmlParser;
	gdmlParser . SetOverlapCheck(true);
//	gdmlParser . Read("geometry/GDML_He3Pol_Simplified_merged-worldVOL.gdml");
	gdmlParser . Read("geometry/He3Pol_Chamber_Collimator_Window_He4GasVolume.gdml");

	auto* rot = new G4RotationMatrix();
	rot -> rotateZ(-90.*deg);


	///---------------------------------------------------------
	/// World
	///---------------------------------------------------------
	G4Box* solidLab = new G4Box("solidLab", labX / 2., labY / 2., labZ / 2.);
	G4LogicalVolume* lvLab = new G4LogicalVolume(solidLab, matTar, "lvLab");
	lvLab -> SetVisAttributes(new G4VisAttributes(0));
	G4VPhysicalVolume* pvLab = new G4PVPlacement(0, G4ThreeVector(), "pvLab", lvLab, 0, false, 0);


	///---------------------------------------------------------
	/// Chamber
	///---------------------------------------------------------
	G4LogicalVolume* lvChamGDML = gdmlParser . GetVolume("LV_Chamber001");
	new G4PVPlacement(rot, G4ThreeVector(), "pvCham", lvChamGDML, pvLab, false, 0);


	///---------------------------------------------------------
	/// Target
	///---------------------------------------------------------
	G4LogicalVolume* lvTargetGDML = gdmlParser . GetVolume("LV_He4_gas_volume");
	lvTargetGDML -> SetMaterial(matTar);
	lvTargetGDML -> SetVisAttributes(new G4VisAttributes(0));
	G4VPhysicalVolume* pvTarget = new G4PVPlacement(rot, G4ThreeVector(), "pvTarget", lvTargetGDML, pvLab, false, 0);


	///---------------------------------------------------------
	/// Target, biased
	///---------------------------------------------------------
	G4Box* solidTargetBiased = new G4Box("solidTargetBiased", tarX / 2., tarY / 2., tarZ / 2.);
	G4LogicalVolume* lvTargetBiased = new G4LogicalVolume(solidTargetBiased, matTar, "lvTargetBiased");
	lvTargetBiased -> SetVisAttributes(new G4VisAttributes(G4Colour::Green()));
	auto* biasOperator = new FirstElasticBiasOperator("targetBias", 1.e7, "hadElastic");
	biasOperator -> AttachTo(lvTargetBiased);
	new G4PVPlacement(0, G4ThreeVector(0., 0., 0.), "pvTargetBiased", lvTargetBiased, pvTarget, false, 0);


	///---------------------------------------------------------
	/// Collimator
	///---------------------------------------------------------
	G4LogicalVolume* lvCollimatorGDML = gdmlParser . GetVolume("LV_Collimator001");
	new G4PVPlacement(rot, G4ThreeVector(), "pvCollimator", lvCollimatorGDML, pvLab, false, 0);


	///---------------------------------------------------------
	/// Window + flange
	///---------------------------------------------------------
	G4LogicalVolume* lvWindowGDML = gdmlParser . GetVolume("LV_Window001");
	lvWindowGDML -> SetMaterial(matWin);
	new G4PVPlacement(rot, G4ThreeVector(), "pvWindow", lvWindowGDML, pvLab, false, 0);


	///---------------------------------------------------------
	/// Silicon detector
	///---------------------------------------------------------
	const G4int    kNStrips        =    35;
	const G4double kStripPitch     =   1.0 * mm;  // center-to-center spacing
	const G4double kStripWidth     =   0.9 * mm;  // strip fills full pitch, no gap assumed
	const G4double kStripLength    =   4.0 * mm;  // along local y (parallel to global y)
	const G4double kStripThickness =  0.03 * mm;  // along local z (normal / depth direction)
	const G4double kDetectorDist   = 127.0 * mm;  // origin -> detector center
	const G4double kRotationAngle  =  49.0 * deg; // rotation about the Y-axis

	const G4double kArrayWidth = kNStrips * kStripPitch; // total width along pitch direction

	//--------------------------------------
	// Single strip solid & logical volume
	//--------------------------------------
	G4Box* solidStrip = new G4Box("solidStrip", kStripWidth / 2., kStripLength / 2., kStripThickness / 2.);
	G4LogicalVolume* logicStrip = new G4LogicalVolume(solidStrip, matDet, "lvStrip");

	//--------------------------------------
	// Envelope holding the 35 strips (one per detector arm)
	//--------------------------------------
	G4Box* solidDetEnvelope = new G4Box("soldDetEnvelope", kArrayWidth / 2., kStripLength / 2., kStripThickness / 2.);
	G4LogicalVolume* lvDetEnvelope = new G4LogicalVolume(solidDetEnvelope, matDet, "lvDetEnvelope");
	lvDetEnvelope -> SetVisAttributes(new G4VisAttributes(0));

	//--------------------------------------
	// Place the 35 strips side by side along local x, inside the envelope
	//--------------------------------------
	for ( G4int i = 0; i < kNStrips; ++i )
	{
		G4double xPos = (1.*i - (1.*kNStrips - 1.) / 2.) * kStripPitch;
		new G4PVPlacement(0, G4ThreeVector(xPos, 0., 0.), logicStrip, "pvStrip", lvDetEnvelope, false, i, true);  // checkOverlaps
	}

	//--------------------------------------
	// Place the two envelopes (left / right) into the world ----
	//
	// Step 1: start at (0,0,kDetectorDist) with identity rotation.
	//         Local z (envelope thickness axis) already points along -z, i.e. at the origin.
	// Step 2: rotate the *whole placement* (position + orientation) about Y by +/-50 deg.\
	//         Since position and orientation rotate together about the same axis,
	//         the normal keeps pointing at the origin, and local y stays parallel
	//         to global y throughout.
	//--------------------------------------
	G4Transform3D invRot(rot->inverse(), G4ThreeVector());
	G4Transform3D transformLeft  = invRot * G4RotateY3D( kRotationAngle) * G4Translate3D(G4ThreeVector(0, 0, kDetectorDist));
	G4Transform3D transformRight = invRot * G4RotateY3D(-kRotationAngle) * G4Translate3D(G4ThreeVector(0, 0, kDetectorDist));

	new G4PVPlacement(transformLeft , lvDetEnvelope, "pvDetLeft" , lvTargetGDML, false, 0, true);
	new G4PVPlacement(transformRight, lvDetEnvelope, "pvDetRight", lvTargetGDML, false, 1, true);


	return pvLab;
}



void DetCon::ConstructMaterials()
{
	const G4double labTemp = 300.0 * kelvin;

	elHe4 = new G4Element("Helium4" , "He4",  2,   4.     *g/mole);
	elN   = new G4Element("Nitrogen",   "N",  7,  14.007  *g/mole);
	elAl  = new G4Element("Aluminum",  "Al", 13,  26.98154*g/mole);
	elSi  = new G4Element("Silicon" ,  "Si", 14,  28.     *g/mole);

	matTar = new G4Material("Tar", 1.08e-6*std::stod(gCM -> Get("PRESSURE"))/5.*g/cm3, 1, kStateGas, labTemp);
	matTar -> AddElement(elHe4, 1);

	matWin = new G4Material("Window", 3.17*g/cm3, 2, kStateSolid, labTemp);
	matWin -> AddElement(elSi, 3);
	matWin -> AddElement(elN , 4);

	matDet = new G4Material("Detector", 2.3*g/cm3, 1, kStateSolid, labTemp);
	matDet -> AddElement(elSi, 1);
}

void DetCon::DestructMaterials()
{
	delete matTar;
	delete elHe4;
}
