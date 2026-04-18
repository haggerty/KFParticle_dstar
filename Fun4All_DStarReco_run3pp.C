/*
 * Fun4All macro to run KFParticle D*+ reconstruction via the cascade
 *
 *   D*+ -> D0 pi_slow+    (ΔM = 145.42 MeV, Γ_nat ~ 83 keV)
 *                 └─ K^- pi^+   (cτ(D0) = 123 μm, BR ~ 3.9%)
 *
 * The signal is extracted from the narrow peak in ΔM = M(Kpipi) - M(Kpi)
 * at 145.42 MeV.  The small natural width means the peak is entirely
 * resolution-limited (~1-2 MeV), sitting on a smooth combinatorial
 * background from fake slow pions.
 *
 * Both D*+ and the charge conjugate D*- are included automatically
 * by KFParticle.
 *
 * Wrong-sign background (WS): D0(K^-pi^+) combined with a wrong-sign slow pion
 * (pi^-) gives the shape of the combinatorial ΔM background.  The descriptor
 * "D*- -> {D0 -> K^- pi^+} pi^-" produces D0 + pi_wrong_sign pairs that
 * cannot form a physical D* and are free of signal.
 *
 * Usage:
 *   root -b -q 'Fun4All_DStarReco_run3pp.C(1000)'
 */

#include <GlobalVariables.C>

#include <G4_ActsGeom.C>
#include <G4_Magnet.C>
#include <QA.C>
#include <Trkr_Clustering.C>
#include <Trkr_Reco.C>
#include <Trkr_RecoInit.C>
#include <Trkr_TpcReadoutInit.C>

#include <globalvertex/GlobalVertexReco.h>

#include <cdbobjects/CDBTTree.h>

#include <kfparticle_sphenix/KFParticle_sPHENIX.h>

#include <ffamodules/CDBInterface.h>

#include <fun4all/Fun4AllDstInputManager.h>
#include <fun4all/Fun4AllInputManager.h>
#include <fun4all/Fun4AllRunNodeInputManager.h>
#include <fun4all/Fun4AllServer.h>
#include <fun4all/Fun4AllUtils.h>

#include <phool/recoConsts.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wundefined-internal"
#include <kfparticle_sphenix/KFParticle_sPHENIX.h>
#pragma GCC diagnostic pop

R__LOAD_LIBRARY(libkfparticle_sphenix.so)
R__LOAD_LIBRARY(libfun4all.so)
R__LOAD_LIBRARY(libffamodules.so)
R__LOAD_LIBRARY(libphool.so)
R__LOAD_LIBRARY(libcdbobjects.so)
R__LOAD_LIBRARY(libTrackingDiagnostics.so)
R__LOAD_LIBRARY(libtrackingqa.so)

void Fun4All_DStarReco_run3pp(
    const int nEvents = 0,
    const std::string &inputDST = "DST_TRKR_TRACKS_run3pp_ana538_2025p011_v001-00079709-08158.root",
    const std::string &inputDir = "/sphenix/lustre01/sphnxpro/production/run3pp/physics/ana538_2025p011_v001/DST_TRKR_TRACKS/run_00079700_00079800/",
    const int nSkip = 0)
{
  std::string inputFile = inputDir + inputDST;

  std::pair<int, int> runseg = Fun4AllUtils::GetRunSegment(inputDST);
  int runnumber = runseg.first;
  int segment   = runseg.second;

  std::stringstream nice_runnumber;
  nice_runnumber << std::setw(8) << std::setfill('0') << runnumber;
  std::stringstream nice_segment;
  nice_segment << std::setw(5) << std::setfill('0') << segment;
  std::stringstream nice_skip;
  nice_skip << std::setw(5) << std::setfill('0') << nSkip;

  // --- Output paths ---
  std::string output_dir        = "./";
  std::string trailer           = "_" + nice_runnumber.str() + "_" + nice_segment.str() + "_" + nice_skip.str() + ".root";

  auto make_paths = [&](const std::string &name) -> std::pair<std::string, std::string>
  {
    std::string rdir = output_dir + name + "/inReconstruction/";
    system(("mkdir -p " + rdir).c_str());
    return {rdir, rdir + "outputKFParticle_" + name + trailer};
  };

  auto [rs_dir, rs_file] = make_paths("DStar_run3pp");
  auto [ws_dir, ws_file] = make_paths("DStarWS_run3pp");

  // --- Setup ---
  TRACKING::pp_mode = true;
  G4TRACKING::SC_CALIBMODE = false;
  Enable::MVTX_APPLYMISALIGNMENT = true;
  ACTSGEOM::mvtx_applymisalignment = Enable::MVTX_APPLYMISALIGNMENT;

  auto *rc = recoConsts::instance();
  rc->set_IntFlag("RUNNUMBER", runnumber);

  Enable::CDB = true;
  rc->set_StringFlag("CDB_GLOBALTAG", "newcdbtag");
  rc->set_uint64Flag("TIMESTAMP", runnumber);

  std::string geofile = CDBInterface::instance()->getUrl("Tracking_Geometry");

  TpcReadoutInit(runnumber);
  std::cout << " run: " << runnumber
            << " samples: " << TRACKING::reco_tpc_maxtime_sample
            << " pre: " << TRACKING::reco_tpc_time_presample
            << " vdrift: " << G4TPC::tpc_drift_velocity_reco
            << std::endl;

  auto *se = Fun4AllServer::instance();
  se->Verbosity(0);

  // --- Geometry ---
  Fun4AllRunNodeInputManager *ingeo = new Fun4AllRunNodeInputManager("GeoIn");
  ingeo->AddFile(geofile);
  se->registerInputManager(ingeo);

  TrackingInit();

  // --- Input DST ---
  auto *tracks = new Fun4AllDstInputManager("TrackInputManager");
  tracks->fileopen(inputFile);
  se->registerInputManager(tracks);

  // --- Global vertex ---
  GlobalVertexReco *gblvertex = new GlobalVertexReco();
  gblvertex->Verbosity(0);
  se->registerSubsystem(gblvertex);

  // -----------------------------------------------------------------------
  // Signal: D*+ -> {D0 -> K^- pi^+} pi^+
  //
  // Physics parameters:
  //   D*+ PDG mass: 2010.26 MeV, Γ_nat ~ 83 keV
  //   D0 PDG mass: 1864.84 MeV, cτ = 123 μm → displaced secondary vertex
  //   ΔM = M(D*) - M(D0) = 145.42 MeV — the signal observable
  //   Slow pion lab pT: ~100-400 MeV for typical D* pT ~ 2-5 GeV
  //
  // Cut strategy vs. K*(892)^0:
  //   - D0 is a real displaced vertex (not prompt) → setFlightDistancechi2 > 0
  //   - Slow pion is soft → lower pT threshold and TPC hit requirement
  //   - D0 daughters are displaced → tighter vertex chi2 and daughter DCA
  //   - D* itself is prompt → constrainToPrimaryVertex(true)
  //   - No track IP chi2 cut: would bias against the soft slow pion from PV
  // -----------------------------------------------------------------------

  KFParticle_sPHENIX *kfp_rs = new KFParticle_sPHENIX("DStar_run3pp");
  kfp_rs->Verbosity(0);

  // Flat 3-body descriptor — cascade topology not supported in ana.542.
  // ΔM = M(Kpipi) - M(Kpi) is computed in plotDStarDeltaM.C by trying both
  // Kpi combinations and selecting the one whose mass falls in the D0 window.
  kfp_rs->setDecayDescriptor("D*+ -> K^- pi^+ pi^+");

  kfp_rs->magFieldFile("FIELDMAP_TRACKING");
  kfp_rs->usePID(false);
  kfp_rs->allowZeroMassTracks();
  kfp_rs->dontUseGlobalVertex(false);
  kfp_rs->requireTrackVertexBunchCrossingMatch(true);
  kfp_rs->getAllPVInfo(false);
  kfp_rs->use2Dmatching(false);
  kfp_rs->getTriggerInfo(false);
  kfp_rs->getDetectorInfo(false);
  kfp_rs->saveDST(false);
  kfp_rs->setContainerName("DStar_run3pp");

  // PV constraint and flight distance cut disabled for diagnostic run.
  // constrainToPrimaryVertex(true) + cascade intermediate displaced vertex
  // caused a segfault — likely a null-pointer in the flight distance calc
  // when the mother is pinned to the PV but the intermediate is not.
  // Re-enable after confirming the cascade runs cleanly.
  // D0 displacement (ctau=123um) will be applied as a post-processing cut.
  kfp_rs->constrainToPrimaryVertex(false);
  kfp_rs->setMotherIPchi2(FLT_MAX);
  kfp_rs->setFlightDistancechi2(-1.);

  kfp_rs->setMinDIRA(-1.1);                      // off — apply DIRA cut in post-processing
  kfp_rs->setDecayLengthRange(0., FLT_MAX);
  kfp_rs->setDecayTimeRange(-1. * FLT_MAX, FLT_MAX);

  // Track quality — applied to all tracks (K, pi from D0, and pi_slow)
  // min MVTX hits = 1: confirms each track passes through the innermost detector;
  //   D0 daughters are barely displaced (~100 μm) so MVTX coverage is unaffected.
  // min TPC hits = 15 (vs 20 for K*): slow pion at pT ~100-200 MeV may not
  //   complete a full TPC traversal before spiralling.
  // min pT = 100 MeV: slow pion in lab frame can be as soft as ~100 MeV for
  //   D* pT ~ 2 GeV; the D0 daughters are typically > 500 MeV and unaffected.
  // max track chi2/nDOF = 5 (vs 100 for K*): tighter quality for D0 vertex resolution.
  // No minimum track IP chi2 cut: the slow pion comes from near the PV and would
  //   be cut by an IP significance requirement.
  kfp_rs->setMinMVTXhits(1);
  kfp_rs->setMinTPChits(15);
  kfp_rs->setMinimumTrackPT(0.1);
  kfp_rs->setMinimumTrackIPchi2(-1.);
  kfp_rs->setMinimumTrackIP(-1.);
  kfp_rs->setMaximumTrackchi2nDOF(5.);

  // Vertex quality — kept loose: in the flat 3-body fit, the slow pion
  // originates from near the PV while the K and D0-daughter pi come from the
  // displaced D0 vertex, so all 3 do NOT share a true common vertex.
  // Tight vertex chi2/DCA cuts would hurt signal more than background here.
  // Signal discrimination comes from the sharp ΔM peak in post-processing.
  kfp_rs->setMaximumVertexchi2nDOF(50.);
  kfp_rs->setMaximumDaughterDCA(1.0);

  // D* mother window — wide enough to cover the full ΔM sideband.
  // M(D*) = M(D0) + ΔM; D0 window [1.82,1.91] + ΔM [0.10,0.20] → [1.92, 2.11].
  // Using [1.90, 2.12] with small margin.
  kfp_rs->setMotherPT(0.);
  kfp_rs->setMinimumMass(1.90);
  kfp_rs->setMaximumMass(2.12);
  kfp_rs->setMaximumMotherVertexVolume(0.1);

  // D0 intermediate mass window is applied in plotDStarDeltaM.C (cut_d0_mass_lo/hi)
  // rather than here — setIntermediateMinMass/MaxMass are not available in ana.542.

  kfp_rs->setOutputName(rs_file);

  se->registerSubsystem(kfp_rs);

  // -----------------------------------------------------------------------
  // Wrong-sign background: D*- -> K^- pi^+ pi^-
  //
  // Combines K^- pi^+ (the "D0" candidate) with a wrong-sign slow pion pi^-.
  // Total charge = -1 matching D*-, which is forbidden for D*+ signal.
  // KFParticle includes the charge conjugate D*+ -> K^+ pi^- pi^+.
  // The ΔM distribution has no peak at 145 MeV, giving the combinatorial shape.
  // All cuts identical to signal to avoid shape biases.
  // -----------------------------------------------------------------------

  KFParticle_sPHENIX *kfp_ws = new KFParticle_sPHENIX("DStarWS_run3pp");
  kfp_ws->Verbosity(0);

  kfp_ws->setDecayDescriptor("D*- -> K^- pi^+ pi^-");

  kfp_ws->magFieldFile("FIELDMAP_TRACKING");
  kfp_ws->usePID(false);
  kfp_ws->allowZeroMassTracks();
  kfp_ws->dontUseGlobalVertex(false);
  kfp_ws->requireTrackVertexBunchCrossingMatch(true);
  kfp_ws->getAllPVInfo(false);
  kfp_ws->use2Dmatching(false);
  kfp_ws->getTriggerInfo(false);
  kfp_ws->getDetectorInfo(false);
  kfp_ws->saveDST(false);
  kfp_ws->setContainerName("DStarWS_run3pp");

  kfp_ws->constrainToPrimaryVertex(false);
  kfp_ws->setMotherIPchi2(FLT_MAX);
  kfp_ws->setFlightDistancechi2(-1.);
  kfp_ws->setMinDIRA(-1.1);
  kfp_ws->setDecayLengthRange(0., FLT_MAX);
  kfp_ws->setDecayTimeRange(-1. * FLT_MAX, FLT_MAX);

  kfp_ws->setMinMVTXhits(1);
  kfp_ws->setMinTPChits(15);
  kfp_ws->setMinimumTrackPT(0.1);
  kfp_ws->setMinimumTrackIPchi2(-1.);
  kfp_ws->setMinimumTrackIP(-1.);
  kfp_ws->setMaximumTrackchi2nDOF(5.);

  kfp_ws->setMaximumVertexchi2nDOF(50.);
  kfp_ws->setMaximumDaughterDCA(1.0);

  kfp_ws->setMotherPT(0.);
  kfp_ws->setMinimumMass(1.90);
  kfp_ws->setMaximumMass(2.12);
  kfp_ws->setMaximumMotherVertexVolume(0.1);

  kfp_ws->setOutputName(ws_file);

  se->registerSubsystem(kfp_ws);

  // --- Run ---
  se->skip(nSkip);
  se->run(nEvents);
  se->End();
  se->PrintTimer();

  // Move outputs out of inReconstruction/ when done
  auto move_output = [&](const std::string &src, const std::string &name)
  {
    std::ifstream f(src);
    if (f.good())
      system(("mv " + src + " " + output_dir + name + "/").c_str());
  };
  move_output(rs_file, "DStar_run3pp");
  move_output(ws_file, "DStarWS_run3pp");

  std::cout << "Finished" << std::endl;
  gSystem->Exit(0);
}
