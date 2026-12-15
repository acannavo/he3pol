////////////////////////////////////////////////////////////////////////////
//  CompareTheta.C
//
//  Compares the tree's simulated hit angles (theta3, theta4) against the
//  GetTheta() formula derived from DetCon.cc, evaluated at the strip that
//  actually fired (stripID3, stripID4) for each entry.
//
//  Usage:
//    root -l
//    root [0] .x CompareTheta.C("your_file.root")
//
//  or non-interactively:
//    root -l -b -q 'CompareTheta.C("your_file.root")'
////////////////////////////////////////////////////////////////////////////

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TGraph.h"
#include "TCanvas.h"
#include "TLine.h"
#include "TMath.h"
#include "TStyle.h"

#include <cmath>
#include <iostream>
#include <utility>

// ---- Same geometry / formula as StripThetaMap.hh -------------------------
struct ThetaInfo
{
    double center = -999.0;
    double min    = -999.0;
    double max    = -999.0;
};

ThetaInfo GetTheta(int stripID)
{
    constexpr int    kNStrips      = 35;
    constexpr double kStripPitch   = 1.0;                     // mm
    constexpr double kStripWidth   = 0.9;                     // mm
    constexpr double kStripHeight  = 4.0;                     // mm
    constexpr double kDetectorDist = 120.0;                    // mm
    constexpr double kRotAngle     = 50.0 * TMath::Pi() / 180.0; // rad

    ThetaInfo info;

    int localID = (stripID < 100) ? stripID : stripID - 100;
    if (localID < 0 || localID >= kNStrips) return info; // stays -999

    double xCenter = (localID - (kNStrips - 1) / 2.0) * kStripPitch;

    auto theta = [&](double x, double y) -> double
    {
        double xLab =  x * std::cos(kRotAngle) + kDetectorDist * std::sin(kRotAngle);
        double zLab = -x * std::sin(kRotAngle) + kDetectorDist * std::cos(kRotAngle);
        return std::atan2(std::hypot(xLab, y), zLab) * 180.0 / TMath::Pi();
    };

    info.center = theta(xCenter, 0.0);
    // theta increases monotonically with x and with |y| in this geometry,
    // so the footprint extremes give the angle extremes directly.
    info.min = theta(xCenter - kStripWidth / 2.0, 0.0);
    info.max = theta(xCenter + kStripWidth / 2.0, kStripHeight / 2.0);

    return info;
}
// ---------------------------------------------------------------------------

void CompareTheta(const char* filename)
{
    TFile* f = TFile::Open(filename);
    if (!f || f->IsZombie())
    {
        std::cerr << "[CompareTheta] Cannot open " << filename << std::endl;
        return;
    }

    TTree* tree = (TTree*)f->Get("tree");
    if (!tree)
    {
        std::cerr << "[CompareTheta] No TTree named 'tree' found in " << filename << std::endl;
        return;
    }

    Int_t    stripID3, stripID4;
    Double_t theta3, theta4;

    tree->SetBranchAddress("stripID3", &stripID3);
    tree->SetBranchAddress("stripID4", &stripID4);
    tree->SetBranchAddress("theta3",   &theta3);
    tree->SetBranchAddress("theta4",   &theta4);

    TH1D* hRes = new TH1D("hRes",
        "GetTheta() residuals;#theta_{tree} #minus GetTheta(stripID)  [deg];Entries",
        100, -0.5, 0.5);

    TGraph* gInBand  = new TGraph();
    TGraph* gOutBand = new TGraph();
    gInBand->SetTitle("Tree #theta vs GetTheta(stripID);GetTheta(stripID)  [deg];#theta_{tree}  [deg]");

    Long64_t nEntries = tree->GetEntries();
    double sum = 0.0, sumSq = 0.0, maxAbs = 0.0;
    Long64_t nPoints = 0, nIn = 0, nOut = 0;
    double worstOverflow = 0.0; // largest distance outside the band, if any

    for (Long64_t i = 0; i < nEntries; ++i)
    {
        tree->GetEntry(i);

        for (auto pr : { std::make_pair(stripID3, theta3), std::make_pair(stripID4, theta4) })
        {
            int    sid   = pr.first;
            double tTree = pr.second;
            ThetaInfo info = GetTheta(sid);
            if (info.center < -998.0) continue; // invalid stripID, skip

            double res = tTree - info.center;
            hRes->Fill(res);

            bool inBand = (tTree >= info.min && tTree <= info.max);
            if (inBand) { gInBand->SetPoint(nIn++, info.center, tTree); }
            else
            {
                gOutBand->SetPoint(nOut++, info.center, tTree);
                double overflow = (tTree < info.min) ? (info.min - tTree) : (tTree - info.max);
                if (overflow > worstOverflow) worstOverflow = overflow;
            }

            sum   += res;
            sumSq += res * res;
            if (std::fabs(res) > maxAbs) maxAbs = std::fabs(res);
            nPoints++;
        }
    }

    double mean = sum / nPoints;
    double rms  = std::sqrt(sumSq / nPoints - mean * mean);

    std::cout << "=== GetTheta() vs tree comparison ===\n"
              << "N points               : " << nPoints << "\n"
              << "Mean residual          : " << mean   << " deg\n"
              << "RMS residual           : " << rms    << " deg\n"
              << "Max |residual|         : " << maxAbs << " deg\n"
              << "--- band check ---\n"
              << "Inside [min,max] band  : " << nIn  << " / " << nPoints << "\n"
              << "Outside band           : " << nOut << " / " << nPoints << "\n";
    if (nOut > 0)
        std::cout << "Worst overflow         : " << worstOverflow << " deg\n";

    gStyle->SetOptStat(1);

    TCanvas* c1 = new TCanvas("c1", "GetTheta validation", 1000, 480);
    c1->Divide(2, 1);

    c1->cd(1);
    hRes->SetLineColor(kAzure + 2);
    hRes->SetFillColorAlpha(kAzure - 9, 0.5);
    hRes->Draw();

    c1->cd(2);
    gInBand->SetMarkerStyle(20);
    gInBand->SetMarkerSize(0.6);
    gInBand->SetMarkerColor(kGreen + 2);
    gInBand->Draw("AP");

    if (nOut > 0)
    {
        gOutBand->SetMarkerStyle(20);
        gOutBand->SetMarkerSize(0.8);
        gOutBand->SetMarkerColor(kRed);
        gOutBand->Draw("P SAME");
    }

    double lo = 40.0, hi = 60.0;
    TLine* line = new TLine(lo, lo, hi, hi);
    line->SetLineColor(kBlack);
    line->SetLineStyle(2);
    line->Draw();

    c1->SaveAs("GetTheta_validation.png");
}
