# TA recompute probe 02 — ALMA/SAR/Correlation under magnifier

**Gap targeted**: X6 (C++ #5) — ALMA, SAR, correlation classes with zero save/restore coverage in C++ gap report.

**Expected behavior**: Parity-anomaly possible. These three classes have never been round-tripped under recompute. First-emission landmine candidate; magnifier ON exercises sub-bar recompute.

**Reference run settings**:
- 15m ETH-USDT-USDT, full corpus window.
- Magnifier ON for the reference run (default ENDPOINTS distribution).
- The reference trades are in `tv_trades.csv` in this folder.
