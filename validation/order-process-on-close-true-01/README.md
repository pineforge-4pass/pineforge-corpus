# process-orders-probe-02-on-close-true

**Gap addressed**: Pine#9 — companion to probe-01. `process_orders_on_close=true` matches current corpus default; same-bar-close fills.

**Expected behavior**: excellent on its own TV export. Acts as the baseline reference for cross-compare with probe-01.

**Risk**: same-bar fill ordering vs intra-bar signal evaluation.

**Reference trades**: held in `tv_trades.csv`. Same window as the corpus 15m bar feed. Diff against the probe-01 reference trades to validate next-bar shift.
