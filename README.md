# KFParticle_dstar

D*(2010)⁺ → D⁰(K⁻π⁺) π⁺_slow reconstruction for sPHENIX Run 3 p+p data using KFParticle,
via the ΔM = M(Kππ) − M(Kπ) method.

The charge conjugate D*(2010)⁻ is included automatically.

## Result summary

The D*(2010)⁺ is **not visible** in this dataset without PID. Running over ~10 000
DST_TRKR_TRACKS segments, the ΔM distribution shows a smooth combinatorial threshold
rise with no enhancement at the PDG value of 145.42 MeV. A Gaussian + threshold
background fit returns a yield of −390, confirming the absence of a visible signal.
The right-sign (RS) and wrong-sign (WS) distributions are consistent throughout.

**Root cause:** Without K/π PID, all three tracks are treated as pions by the
combinatorial background. The D⁰ → K⁻π⁺ decay has no displaced-vertex signature
strong enough to discriminate signal from the overwhelming combinatorial background
at the statistics available here. The D⁰ mass distribution shows no peak at 1.865 GeV,
confirming that real D⁰ candidates are not being selected.

**Contrast with K_S0:** K_S0 → π⁺π⁻ is accessible because the long decay length
(cτ ≈ 2.7 cm) provides geometric discrimination. The D*(2010)⁺ decay chain relies on
the D⁰ displaced vertex (cτ = 123 μm) and the sharp ΔM peak — both of which require
PID to suppress the combinatorial background to a manageable level.

**Note on cascade topology:** KFParticle_sPHENIX in ana.542 does not support the full
cascade descriptor `D*(2010)+ -> {D0 -> K^- pi^+} pi^+`. Attempting it produces a
segfault on the first event. The analysis therefore uses a flat 3-body descriptor
`D*+ -> K^- pi^+ pi^+` and computes ΔM = M(Kππ) − M(Kπ) in post-processing by
trying both Kπ combinations and selecting the one closest to the D⁰ PDG mass.

## Plots (~10 000 DST segments)

**Right-sign vs wrong-sign ΔM overlay**

RS (blue) and WS (red dashed, scaled) are consistent throughout with no excess at
ΔM = 145.42 MeV. The smooth threshold rise from m_π ≈ 139.57 MeV is the expected
combinatorial shape.

![RS vs WS](plots/DStar_run3pp_10k_RS_WS.png)

**RS − WS subtracted**

After subtracting the scaled WS distribution, the result is consistent with zero
across the full ΔM range. No coherent excess at the signal position.

![Subtracted](plots/DStar_run3pp_10k_subtracted.png)

**Gaussian + threshold background fit**

A Gaussian + threshold function fit to the RS ΔM distribution. The fit returns
ΔM = 145.62 ± 0.54 MeV (consistent with PDG within 1σ) but a yield of −390,
confirming no visible signal.

![Fit](plots/DStar_run3pp_10k_fit.png)

**D⁰ candidate mass distribution**

The Kπ invariant mass from the best Kπ combination shows a smooth falling
distribution with no peak at the D⁰ PDG mass (1864.84 MeV), confirming that
signal D⁰ candidates are not being selected.

![D0 mass](plots/DStar_run3pp_10k_D0mass.png)

## Input

`DST_TRKR_TRACKS` files from the sPHENIX production catalog (Run 3 p+p,
production tag `ana538_2025p011_v001`). Same input stream as `KFParticle_kstar`.

## Running interactively

```bash
source /cvmfs/sphenix.sdcc.bnl.gov/alma9.2-gcc-14.2.0/opt/sphenix/core/bin/sphenix_setup.sh -n ana.542
root -b -q 'Fun4All_DStarReco_run3pp.C(1000)'
```

Output lands in `DStar_run3pp/inReconstruction/` and is moved to `DStar_run3pp/` on completion.

## Condor submission

```bash
cd condor
./create_condor_list.sh [max_jobs]
condor_submit condor.job
```

Output root files are collected in `root/`.

## Merging and plotting

```bash
hadd -f DStar_run3pp_10k.root root/outputKFParticle_DStar_run3pp_*.root
hadd -f DStarWS_run3pp_10k.root root/outputKFParticle_DStarWS_run3pp_*.root
root -b -q 'plotDStarDeltaM.C("DStar_run3pp_10k.root","DStarWS_run3pp_10k.root","DStar_run3pp_10k")'
```

## Reconstruction settings

| Parameter | Value |
|-----------|-------|
| Decay descriptor | `D*+ -> K^- pi^+ pi^+` (flat 3-body; cascade not supported in ana.542) |
| Wrong-sign descriptor | `D*- -> K^- pi^+ pi^-` |
| CDB tag | `newcdbtag` |
| Software tag | `ana.542` |
| Primary vertex constraint | No (`constrainToPrimaryVertex(false)`) |
| Flight distance χ² | Off (`-1`) |
| Min MVTX hits | 1 |
| Min TPC hits | 15 |
| Min track p_T | 0.1 GeV/c |
| Max track χ²/nDOF | 5 |
| Max daughter DCA | 1.0 cm |
| Max vertex χ²/nDOF | 50 |
| D* mass window | 1.90 – 2.12 GeV/c² |
| D⁰ mass window (post-processing) | 1.82 – 1.91 GeV/c² |

### Why no PID?

`usePID(false)` — sPHENIX Run 3 p+p tracking DSTs do not include RICH or EMCal PID nodes.
KFParticle assigns mass hypotheses from the decay descriptor only.

### Why no primary vertex constraint?

`constrainToPrimaryVertex(false)` — in the flat 3-body fit, the slow pion originates
near the PV while the K and D⁰-daughter π come from the displaced D⁰ vertex (~100 μm).
These three tracks do not share a common vertex, so pinning the mother to the PV
would bias the fit and produced a segfault in testing.

### Why lower TPC hit requirement (15 vs 20)?

The slow pion has p_T ~ 100–200 MeV in the lab frame and may spiral out of the TPC
before completing a full traversal. Requiring only 15 TPC hits preserves efficiency
for these soft tracks.

## Physics

| Quantity | Value |
|----------|-------|
| PDG mass D*(2010)⁺ | 2010.26 MeV/c² |
| Natural width Γ | ~83 keV (resolution-limited) |
| ΔM = M(D*) − M(D⁰) | 145.42 MeV/c² |
| D⁰ PDG mass | 1864.84 MeV/c² |
| D⁰ cτ | 123 μm |
| D⁰ → K⁻π⁺ BR | ~3.9% |
| Slow pion lab p_T | ~100–400 MeV/c (for D* p_T ~ 2–5 GeV/c) |

## DecayTree branch reference

KFParticle names the mother `Dstarplus` (right-sign) and `Dstarminus` (wrong-sign).
Key branches:

| Branch | Description |
|--------|-------------|
| `Dstarplus_mass` | D* candidate invariant mass (GeV/c²) |
| `Dstarplus_pT` | D* transverse momentum (GeV/c) |
| `track_1_px/py/pz/pE` | Kaon candidate 4-momentum (Cartesian) |
| `track_2_px/py/pz/pE` | Pion candidate 4-momentum |
| `track_3_px/py/pz/pE` | Slow pion candidate 4-momentum |
| `track_1_track_2_DCA` | DCA between tracks 1 and 2 (cm) |
| `track_1_track_3_DCA` | DCA between tracks 1 and 3 (cm) |
| `track_2_track_3_DCA` | DCA between tracks 2 and 3 (cm) |
