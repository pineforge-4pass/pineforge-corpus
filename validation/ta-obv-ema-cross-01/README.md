# ta-obv-ema-cross-01

## Purpose

Isolate **`ta.obv`** — On-Balance Volume, used as a SERIES property (no parens:
`obv = ta.obv`). OBV is an unbounded cumulative volume-flow sum: on each bar it
adds the full bar volume when `close > close[1]`, subtracts it when
`close < close[1]`, and carries forward unchanged on a flat close, accumulating
from the very first bar. The probe crosses OBV against its own `ta.ema(obv, 21)`
signal line and trades the cross (long on cross up, short on cross down).

Because OBV's magnitude is dominated by the cumulative seed (the running sum from
bar 0) and the per-bar direction tie-break (`close == close[1]`), only a real
reference trade list can adjudicate the engine's `ta::OBV`. The crossing
of OBV with its EMA is sensitive to both the cumulative offset and the per-bar
volume sign, so a parity match here exercises the indicator end to end.

Engine run (corpus default ETH feed): **5089 trades** (7444 raw),
net_profit=1919.50, bars=53929. See `engine_trades.csv`.

## Case settings and next steps

The case runs on the 15m chart of the corpus reference feed's instrument, with
chart timezone `Asia/Taipei (UTC+8)` — the corpus default. The verifier parses
the reference trade timestamps as UTC+8 wall time and engine timestamps as UTC;
if the reference trades use a different chart tz, set it as `tv_trades_csv_tz`
in `inputs.json` (e.g. `"utc"`) so the comparison stays aligned. No
`strategy()` settings change — the script declares initial capital 1,000,000,
`commission_value=0`, `slippage=0`, `default_qty_value=1`, `pyramiding=1`,
`process_orders_on_close=false`. The reference trades are in `tv_trades.csv` in
this directory.

1. Move this directory into `corpus/validation/` and run `./scripts/run_corpus.sh`
   (or `scripts/verify_corpus.py`) to score parity against `engine_trades.csv`.
