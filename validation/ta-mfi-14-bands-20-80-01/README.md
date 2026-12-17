# TA isolate probe — MFI(14) bands 20/80

**Indicator isolated**: `ta.mfi(hlc3, 14)` — Money Flow Index, a volume-weighted
RSI variant. Internally MFI accumulates positive vs. negative raw money flow
(typical price × volume) over the lookback, so its `.compute()` takes an
*explicit* source plus an *implicitly-appended* `volume`. This probe is the only
MFI TradingView-parity case in the corpus.

**Trigger**: static integer bands make the signal depend purely on the MFI value.
- Long on `ta.crossover(mfi, 20)` (cross up out of oversold).
- Short on `ta.crossunder(mfi, 80)` (cross down out of overbought).

Any trade-list drift implicates the money-flow accumulation (typical-price ×
volume, positive/negative flow split, RSI-style ratio), not the band logic.

**Engine baseline**: 442 trades (639 raw), net_profit=-186.09 over 53929 bars on
the default ETH-USDT-USDT 15m feed (warmup 6m).

## Case settings and next steps

The case runs on the 15m corpus default feed, with chart timezone **UTC** (the
corpus default). The reference bars must match the engine `ohlcv_csv` exactly so
volume is identical — volume drives MFI. Bar Magnifier is **OFF**. Strategy
properties are the script defaults (the `strategy(...)` call already pins
initial capital 1,000,000, commission 0, slippage 0, qty 1, pyramiding 1,
process_orders_on_close=false), not overridden. The reference trades are in
`tv_trades.csv` in this directory.

1. Move this directory into `corpus/validation/` to enroll it in the parity sweep.
