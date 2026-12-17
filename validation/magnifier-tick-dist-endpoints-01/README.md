# Magnifier dist probe 01-endpoints — ENDPOINTS

**Gap targeted**: X3 (Pine #22 + C++ #11) — magnifier 6 distributions (11/12 codepaths cold).

**Expected behavior**: Excellent (parity baseline). TV uses ENDPOINTS so this dir is the TV-export ground truth for the magnifier-dist family.

**Reference run settings**:
- 15m ETH-USDT-USDT, full corpus window.
- Magnifier ON for the reference run (default ENDPOINTS distribution).
- The reference trades are in `tv_trades.csv`. Other 5 sibling dirs reuse this baseline; their runs are harness-only.
