// ============================================================
//  Cut parameters — adjust these to explore S/B
// ============================================================
const float cut_d0_mass_lo     = 1.82;  // GeV/c^2 — D0 mass window low edge
const float cut_d0_mass_hi     = 1.91;  // GeV/c^2 — D0 mass window high edge
const float cut_dstar_pt_min   = 0.0;   // GeV/c   — D* minimum pT (off to see shape)
const float cut_slow_pi_pt_min = 0.0;   // GeV/c   — slow pion minimum pT (off)
const float cut_kpi_dca_max    = 99.;   // cm — Kpi DCA cut: disabled until full stats
//   (track_1_track_2_DCA or track_1_track_3_DCA depending on which Kpi is in D0 window)
//   Set to a large value (e.g. 99.) to disable
// ============================================================
//
// Strategy (flat 3-body — cascade not supported in ana.542):
//   Descriptor "D*+ -> K^- pi^+ pi^+" saves 3 tracks:
//     track_1 = K^-  (mass hypothesis 0.49368 GeV)
//     track_2 = pi^+ (mass hypothesis 0.13957 GeV)  -- D0 daughter candidate
//     track_3 = pi^+ (mass hypothesis 0.13957 GeV)  -- slow pion candidate
//   KFParticle doesn't know which pi is which, so we try BOTH Kpi combinations.
//   For a real D*+, exactly one combination has M(Kpi) in the D0 window [1.82,1.91];
//   the other (K + slow pi) is far from the D0 mass.
//
//   For each candidate:
//     Compute M12 = M(K, pi_2) and M13 = M(K, pi_3) using TLorentzVector
//     If M12 in D0 window: ΔM = M_mother - M12, slow-pion pT = track_3_pT
//     If M13 in D0 window: ΔM = M_mother - M13, slow-pion pT = track_2_pT
//     If both or neither: skip
//
//   WS descriptor "D*- -> K^- pi^+ pi^-": track_3 is the wrong-sign slow pion.
//     The "D0" is still K^- pi^+ (tracks 1,2); only one combination to check.
//     ΔM = M_mother - M(K, pi^+); no peak at 145 MeV expected.
//
// Branch names: verify with tree->Print() on your first output file.
//   Mother mass  : Dstarplus_mass (RS)  or  Dstarminus_mass (WS)
//   Mother pT    : Dstarplus_pT   (RS)  or  Dstarminus_pT   (WS)
//   Track kine   : track_1_pT, track_1_phi, track_1_eta
//                  track_2_pT, track_2_phi, track_2_eta
//                  track_3_pT, track_3_phi, track_3_eta
// ============================================================

// Build a TLorentzVector from the saved Cartesian components.
// KFParticle stores track_N_px/py/pz/pE with the correct mass hypothesis
// already applied, so no need to reconstruct from pT/phi/eta.
TLorentzVector makeLV(double px, double py, double pz, double pE)
{
  return TLorentzVector(px, py, pz, pE);
}

double invMass(const TLorentzVector &a, const TLorentzVector &b)
{
  return (a + b).M();
}

// ============================================================

void plotDStarDeltaM(
    const std::string &rs_file = "root/DStar_run3pp_merged.root",
    const std::string &ws_file = "root/DStarWS_run3pp_merged.root")
{
  gStyle->SetOptStat(0);

  TFile *frs = TFile::Open(rs_file.c_str(), "READ");
  if (!frs || frs->IsZombie()) { std::cerr << "Cannot open: " << rs_file << std::endl; return; }
  TTree *trs = (TTree *) frs->Get("DecayTree");
  if (!trs) { std::cerr << "No DecayTree in " << rs_file << std::endl; return; }

  TFile *fws = TFile::Open(ws_file.c_str(), "READ");
  if (!fws || fws->IsZombie()) { std::cerr << "Cannot open: " << ws_file << std::endl; return; }
  TTree *tws = (TTree *) fws->Get("DecayTree");
  if (!tws) { std::cerr << "No DecayTree in " << ws_file << std::endl; return; }

  // Dump branch list so you can verify the name aliases below
  std::cout << "\n=== RS tree branches ===" << std::endl;
  trs->Print();

  // ---- Branch aliases ---- verify after tree->Print() ----
  // RS mother name from "D*+" in TDatabasePDG → KFParticle strips special
  // chars; the most common result is "Dstarplus".  Update if different.
  const char *kRS_mother_mass = "Dstarplus_mass";
  const char *kRS_mother_pT   = "Dstarplus_pT";
  const char *kWS_mother_mass = "Dstarminus_mass";
  const char *kWS_mother_pT   = "Dstarminus_pT";
  // --------------------------------------------------------

  // Set branch addresses — use saved Cartesian 4-momenta (px/py/pz/pE)
  // which already carry the correct KFParticle mass hypothesis.
  // Also read pT for cuts, and pairwise DCA for the Kpi-DCA cut.
  struct TrackVars { float px, py, pz, pE, pT; };
  struct CandVars {
    float mass, pT;
    TrackVars t1, t2, t3;
    float dca12, dca13, dca23;
  };

  auto attachBranches = [](TTree *t, const char *mm, const char *mpt, CandVars &v)
  {
    t->SetBranchAddress(mm,  &v.mass);
    t->SetBranchAddress(mpt, &v.pT);
    t->SetBranchAddress("track_1_px", &v.t1.px); t->SetBranchAddress("track_1_py", &v.t1.py);
    t->SetBranchAddress("track_1_pz", &v.t1.pz); t->SetBranchAddress("track_1_pE", &v.t1.pE);
    t->SetBranchAddress("track_1_pT", &v.t1.pT);
    t->SetBranchAddress("track_2_px", &v.t2.px); t->SetBranchAddress("track_2_py", &v.t2.py);
    t->SetBranchAddress("track_2_pz", &v.t2.pz); t->SetBranchAddress("track_2_pE", &v.t2.pE);
    t->SetBranchAddress("track_2_pT", &v.t2.pT);
    t->SetBranchAddress("track_3_px", &v.t3.px); t->SetBranchAddress("track_3_py", &v.t3.py);
    t->SetBranchAddress("track_3_pz", &v.t3.pz); t->SetBranchAddress("track_3_pE", &v.t3.pE);
    t->SetBranchAddress("track_3_pT", &v.t3.pT);
    t->SetBranchAddress("track_1_track_2_DCA", &v.dca12);
    t->SetBranchAddress("track_1_track_3_DCA", &v.dca13);
    t->SetBranchAddress("track_2_track_3_DCA", &v.dca23);
  };

  CandVars rs, ws;
  attachBranches(trs, kRS_mother_mass, kRS_mother_pT, rs);
  attachBranches(tws, kWS_mother_mass, kWS_mother_pT, ws);

  // ΔM range: from below pion mass threshold to upper sideband
  const int   nbins = 18;    // 2 MeV bins — finer makes no sense below ~1k signal counts
  const float dlo   = 0.139, dhi = 0.175;
  double bin_width_mev = (dhi - dlo) / nbins * 1000.;

  TH1F *h_rs = new TH1F("h_rs", "", nbins, dlo, dhi);
  TH1F *h_ws = new TH1F("h_ws", "", nbins, dlo, dhi);

  // Also fill D0 mass histograms (before D0 window cut) for Canvas 4
  TH1F *h_d0_rs = new TH1F("h_d0_rs", "", 70, 1.75, 2.05);
  TH1F *h_d0_ws = new TH1F("h_d0_ws", "", 70, 1.75, 2.05);

  // ---- RS event loop ----
  Long64_t nrs = trs->GetEntries();
  for (Long64_t i = 0; i < nrs; i++)
  {
    trs->GetEntry(i);
    if (rs.pT < cut_dstar_pt_min) continue;

    TLorentzVector lvK  = makeLV(rs.t1.px, rs.t1.py, rs.t1.pz, rs.t1.pE);
    TLorentzVector lvP2 = makeLV(rs.t2.px, rs.t2.py, rs.t2.pz, rs.t2.pE);
    TLorentzVector lvP3 = makeLV(rs.t3.px, rs.t3.py, rs.t3.pz, rs.t3.pE);

    double m12 = invMass(lvK, lvP2);
    double m13 = invMass(lvK, lvP3);

    // Fill D0 mass hist with the Kpi combo closer to PDG D0 mass
    double d0_best = (std::fabs(m12 - 1.86484) < std::fabs(m13 - 1.86484)) ? m12 : m13;
    h_d0_rs->Fill(d0_best);

    bool use12 = (m12 > cut_d0_mass_lo && m12 < cut_d0_mass_hi
                  && rs.dca12 < cut_kpi_dca_max);
    bool use13 = (m13 > cut_d0_mass_lo && m13 < cut_d0_mass_hi
                  && rs.dca13 < cut_kpi_dca_max);

    if (use12 && !use13 && rs.t3.pT > cut_slow_pi_pt_min)
      h_rs->Fill(rs.mass - m12);
    else if (use13 && !use12 && rs.t2.pT > cut_slow_pi_pt_min)
      h_rs->Fill(rs.mass - m13);
    // if both or neither pass D0 window + DCA cut, skip
  }

  // ---- WS event loop ----
  // For "D*- -> K^- pi^+ pi^-": track_1=K^-, track_2=pi^+, track_3=pi^-
  // The D0 candidate is K^-pi^+ (tracks 1,2); pi^- (track_3) is wrong-sign slow pion.
  Long64_t nws = tws->GetEntries();
  for (Long64_t i = 0; i < nws; i++)
  {
    tws->GetEntry(i);
    if (ws.pT < cut_dstar_pt_min) continue;

    TLorentzVector lvK  = makeLV(ws.t1.px, ws.t1.py, ws.t1.pz, ws.t1.pE);
    TLorentzVector lvP2 = makeLV(ws.t2.px, ws.t2.py, ws.t2.pz, ws.t2.pE);

    double m12 = invMass(lvK, lvP2);
    h_d0_ws->Fill(m12);

    if (m12 > cut_d0_mass_lo && m12 < cut_d0_mass_hi
        && ws.dca12 < cut_kpi_dca_max
        && ws.t3.pT > cut_slow_pi_pt_min)
      h_ws->Fill(ws.mass - m12);
  }

  std::cout << "RS entries (raw): " << nrs << std::endl;
  std::cout << "WS entries (raw): " << nws << std::endl;

  // Scale WS to RS in upper sideband [0.160, 0.175] GeV
  int slo = h_rs->FindBin(0.160), shi = h_rs->FindBin(0.175) - 1;
  double rs_sb = h_rs->Integral(slo, shi);
  double ws_sb = h_ws->Integral(slo, shi);
  double scale = (ws_sb > 0) ? rs_sb / ws_sb : 1.0;
  h_ws->Scale(scale);
  std::cout << "WS scale factor : " << scale << std::endl;

  h_rs->SetLineColor(kBlue + 1); h_rs->SetLineWidth(2);
  h_ws->SetLineColor(kRed + 1);  h_ws->SetLineWidth(2); h_ws->SetLineStyle(2);

  TH1F *h_sub = (TH1F *) h_rs->Clone("h_sub");
  h_sub->Add(h_ws, -1.0);
  h_sub->SetLineColor(kBlue + 1); h_sub->SetLineWidth(2);

  std::string base = rs_file.substr(0, rs_file.rfind('.'));

  // -----------------------------------------------------------------------
  // Canvas 1: RS vs WS overlay
  // -----------------------------------------------------------------------
  TCanvas *c1 = new TCanvas("c1", "D* RS vs WS", 900, 650);
  c1->SetLeftMargin(0.12);
  double ymax1 = std::max(h_rs->GetMaximum(), h_ws->GetMaximum()) * 1.20;
  h_rs->GetXaxis()->SetTitle("#DeltaM = M(K#pi#pi) #minus M(K#pi) [GeV/c^{2}]");
  h_rs->GetYaxis()->SetTitle(Form("Candidates / %.1f MeV", bin_width_mev));
  h_rs->SetMaximum(ymax1);
  h_rs->Draw("E");
  h_ws->Draw("E SAME");
  TLine *pdg1 = new TLine(0.14542, 0, 0.14542, ymax1);
  pdg1->SetLineColor(kGreen + 2); pdg1->SetLineStyle(2); pdg1->SetLineWidth(2); pdg1->Draw();
  TLegend *leg1 = new TLegend(0.50, 0.72, 0.88, 0.88);
  leg1->SetBorderSize(0);
  leg1->AddEntry(h_rs,  "Right-sign (RS)", "l");
  leg1->AddEntry(h_ws,  "Wrong-sign (WS, scaled)", "l");
  leg1->AddEntry(pdg1,  "PDG #DeltaM = 145.42 MeV", "l");
  leg1->Draw();
  c1->SaveAs((base + "_RS_WS.pdf").c_str());

  // -----------------------------------------------------------------------
  // Canvas 2: RS - WS subtracted
  // -----------------------------------------------------------------------
  TCanvas *c2 = new TCanvas("c2", "D* DeltaM subtracted", 900, 650);
  c2->SetLeftMargin(0.12);
  h_sub->GetXaxis()->SetTitle("#DeltaM = M(K#pi#pi) #minus M(K#pi) [GeV/c^{2}]");
  h_sub->GetYaxis()->SetTitle(Form("Candidates / %.0f MeV (RS #minus WS)", bin_width_mev));
  h_sub->Draw("E");
  TLine *zero = new TLine(dlo, 0, dhi, 0);
  zero->SetLineColor(kGray + 1); zero->SetLineStyle(3); zero->Draw();
  double sub_max = h_sub->GetMaximum(), sub_min = h_sub->GetMinimum();
  TLine *pdg2 = new TLine(0.14542, sub_min * 1.1, 0.14542, sub_max * 1.15);
  pdg2->SetLineColor(kRed); pdg2->SetLineStyle(2); pdg2->SetLineWidth(2); pdg2->Draw();
  TLegend *leg2 = new TLegend(0.55, 0.75, 0.88, 0.88);
  leg2->SetBorderSize(0);
  leg2->AddEntry(h_sub, "RS #minus WS", "l");
  leg2->AddEntry(pdg2,  "PDG #DeltaM = 145.42 MeV", "l");
  leg2->Draw();
  c2->SaveAs((base + "_subtracted.pdf").c_str());

  // -----------------------------------------------------------------------
  // Canvas 3: Gaussian + threshold fit to RS
  // -----------------------------------------------------------------------
  const double mpi = 0.13957;

  TF1 *bkg_only = new TF1("bkg_only",
      "[0]*pow(x-[1],[2])*exp([3]*x)", dlo, dhi);
  bkg_only->FixParameter(1, mpi);
  bkg_only->SetParameter(0, h_rs->GetMaximum() * 0.5);
  bkg_only->SetParameter(2, 0.5); bkg_only->SetParLimits(2, 0.1, 3.0);
  bkg_only->SetParameter(3, -5.0);
  bkg_only->SetLineColor(kGray + 1); bkg_only->SetLineStyle(2); bkg_only->SetLineWidth(2);

  TH1F *h_sb = (TH1F *) h_rs->Clone("h_sb");
  for (int b = 1; b <= h_sb->GetNbinsX(); b++)
  {
    double bc = h_sb->GetBinCenter(b);
    if (bc > 0.143 && bc < 0.150) { h_sb->SetBinContent(b, 0); h_sb->SetBinError(b, 0); }
  }
  h_sb->Fit(bkg_only, "RQ0", "", dlo, dhi);

  TF1 *fitfn = new TF1("fitfn",
      "[0]*exp(-0.5*pow((x-[1])/[2],2)) + [3]*pow(x-[4],[5])*exp([6]*x)",
      dlo, dhi);
  fitfn->SetParName(0, "sig_amp"); fitfn->SetParName(1, "DeltaM"); fitfn->SetParName(2, "sigma");
  fitfn->SetParName(3, "bkg_norm"); fitfn->SetParName(4, "threshold");
  fitfn->SetParName(5, "bkg_pow"); fitfn->SetParName(6, "bkg_exp");
  fitfn->SetParameter(0, h_rs->GetMaximum() * 0.1);
  fitfn->SetParameter(1, 0.14542); fitfn->SetParLimits(1, 0.143, 0.148);
  fitfn->SetParameter(2, 0.001);   fitfn->SetParLimits(2, 0.0003, 0.005);
  fitfn->FixParameter(4, mpi);
  fitfn->SetParameter(3, bkg_only->GetParameter(0));
  fitfn->SetParameter(5, bkg_only->GetParameter(2));
  fitfn->SetParameter(6, bkg_only->GetParameter(3));
  fitfn->SetLineColor(kRed + 1); fitfn->SetLineWidth(2);
  h_rs->Fit(fitfn, "RQ", "", dlo, dhi);

  TF1 *bkg_full = new TF1("bkg_full", "[0]*pow(x-[1],[2])*exp([3]*x)", dlo, dhi);
  bkg_full->SetParameters(fitfn->GetParameter(3), mpi,
                           fitfn->GetParameter(5), fitfn->GetParameter(6));
  bkg_full->SetLineColor(kGray + 1); bkg_full->SetLineStyle(2); bkg_full->SetLineWidth(2);

  TCanvas *c3 = new TCanvas("c3", "D* DeltaM fit", 900, 700);
  c3->SetLeftMargin(0.12);
  h_rs->GetXaxis()->SetTitle("#DeltaM = M(K#pi#pi) #minus M(K#pi) [GeV/c^{2}]");
  h_rs->GetYaxis()->SetTitle(Form("Candidates / %.1f MeV", bin_width_mev));
  h_rs->Draw("E");
  bkg_only->Draw("SAME"); bkg_full->Draw("SAME"); fitfn->Draw("SAME");
  TLine *pdg3 = new TLine(0.14542, gPad->GetUymin(), 0.14542, gPad->GetUymax());
  pdg3->SetLineColor(kGreen + 2); pdg3->SetLineStyle(2); pdg3->SetLineWidth(2); pdg3->Draw();

  double dm    = fitfn->GetParameter(1), dmE    = fitfn->GetParError(1);
  double sigma = fitfn->GetParameter(2), sigmaE = fitfn->GetParError(2);
  double bw    = (dhi - dlo) / nbins;
  double yield = fitfn->GetParameter(0) * sigma * std::sqrt(2. * TMath::Pi()) / bw;

  TLatex tex; tex.SetNDC(); tex.SetTextSize(0.033);
  tex.DrawLatex(0.55, 0.87, Form("#DeltaM = %.2f #pm %.2f MeV", dm*1000, dmE*1000));
  tex.DrawLatex(0.55, 0.82, Form("#sigma = %.2f #pm %.2f MeV", sigma*1000, sigmaE*1000));
  tex.DrawLatex(0.55, 0.77, Form("Yield #approx %.0f", yield));
  tex.DrawLatex(0.55, 0.72, Form("#chi^{2}/ndf = %.1f/%d", fitfn->GetChisquare(), fitfn->GetNDF()));
  tex.DrawLatex(0.55, 0.67, Form("D* p_{T} > %.1f GeV", cut_dstar_pt_min));
  tex.DrawLatex(0.55, 0.62, Form("D^{0} window [%.2f, %.2f] GeV", cut_d0_mass_lo, cut_d0_mass_hi));

  TLegend *leg3 = new TLegend(0.13, 0.72, 0.46, 0.88);
  leg3->SetBorderSize(0);
  leg3->AddEntry(h_rs,     "RS K^{-}#pi^{+}#pi_{slow}^{+}", "l");
  leg3->AddEntry(fitfn,    "Gauss + threshold bkg", "l");
  leg3->AddEntry(bkg_only, "Threshold bkg (sidebands)", "l");
  leg3->AddEntry(pdg3,     "PDG #DeltaM = 145.42 MeV", "l");
  leg3->Draw();
  c3->SaveAs((base + "_fit.pdf").c_str());

  // -----------------------------------------------------------------------
  // Canvas 4: D0 mass (no D0 window cut) to verify D0 window placement
  // -----------------------------------------------------------------------
  TCanvas *c4 = new TCanvas("c4", "D0 mass", 900, 650);
  c4->SetLeftMargin(0.12);
  h_d0_rs->SetLineColor(kBlue + 1); h_d0_rs->SetLineWidth(2);
  h_d0_ws->SetLineColor(kRed + 1);  h_d0_ws->SetLineWidth(2); h_d0_ws->SetLineStyle(2);
  double ymax4 = std::max(h_d0_rs->GetMaximum(), h_d0_ws->GetMaximum()) * 1.20;
  h_d0_rs->GetXaxis()->SetTitle("M(K^{-}#pi^{+}) [GeV/c^{2}]");
  h_d0_rs->GetYaxis()->SetTitle("Candidates / 4.3 MeV");
  h_d0_rs->SetMaximum(ymax4);
  h_d0_rs->Draw("E");
  h_d0_ws->Draw("E SAME");
  TLine *d0pdg = new TLine(1.86484, 0, 1.86484, ymax4);
  d0pdg->SetLineColor(kGreen + 2); d0pdg->SetLineStyle(2); d0pdg->SetLineWidth(2); d0pdg->Draw();
  TBox *d0box = new TBox(cut_d0_mass_lo, 0, cut_d0_mass_hi, ymax4);
  d0box->SetFillColorAlpha(kYellow, 0.25); d0box->SetLineColor(kOrange + 2);
  d0box->Draw("SAME"); h_d0_rs->Draw("E SAME"); h_d0_ws->Draw("E SAME"); d0pdg->Draw();
  TLegend *leg4 = new TLegend(0.50, 0.72, 0.88, 0.88);
  leg4->SetBorderSize(0);
  leg4->AddEntry(h_d0_rs, "RS best K#pi combination", "l");
  leg4->AddEntry(h_d0_ws, "WS K^{-}#pi^{+} combination", "l");
  leg4->AddEntry(d0pdg,   "PDG D^{0} mass", "l");
  leg4->AddEntry(d0box,   "D^{0} window for #DeltaM", "f");
  leg4->Draw();
  c4->SaveAs((base + "_D0mass.pdf").c_str());

  // Summary
  std::cout << "\n=== Fit result ===" << std::endl;
  std::cout << "DeltaM  : " << dm*1000    << " +/- " << dmE*1000    << " MeV"   << std::endl;
  std::cout << "sigma   : " << sigma*1000 << " +/- " << sigmaE*1000 << " MeV"   << std::endl;
  std::cout << "Yield   : " << yield << " candidates"                            << std::endl;
  std::cout << "chi2/ndf: " << fitfn->GetChisquare() << "/" << fitfn->GetNDF() << std::endl;
}
