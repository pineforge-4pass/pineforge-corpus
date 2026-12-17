# symbol-fx-5dp-eurusd-01

## Purpose
FX 5-decimal-pricing probe. Drives a plain `ta.sma(close, 20)` / `ta.sma(close, 50)`
crossover (long on crossover, short on crossunder, `strategy.close` the opposite
leg first) on **OANDA:EURUSD 15m** — a 5-decimal forex instrument with
`mintick = 0.00001`.

This isolates two behaviors the ETH-USDT-USDT corpus feed cannot exercise:

1. **5-decimal price scale.** Prices are ~1.0xxxx instead of ~1800, so any latent
   assumption about price magnitude, tick granularity, or float precision in the
   fill / reporting path surfaces here.
2. **Sub-pip slippage rounding.** `slippage=2` means 2 ticks * `0.00001` =
   `0.00002` added (long) / subtracted (short) at fill. The engine computes
   `slip = slippage_ * syminfo_mintick_`, so the result must land exactly on the
   5th decimal and match TradingView's fill prices to the pip fraction.

The SMA math is deliberately trivial (no Wilder smoothing, no state) so that any
parity drift points squarely at price-scale / slippage-rounding, not indicator
math.

## Required feed (NOT the corpus ETH feed)
This probe needs a EURUSD 15m OHLCV CSV. It is **not** runnable against the
shipped `data/ohlcv_ETH-USDT-USDT_*.csv` feed, so it ships un-run
(`compiled=false`, `ran=false`). The maintainer who holds `tv_trades.csv` must
supply the matching OHLCV CSV and set the tick size.

- `inputs.json` -> `ohlcv_csv`: `ohlcv_OANDA_EURUSD_15m.csv` (drop the EURUSD 15m
  feed next to this file with that name, or repoint the key).
- `inputs.json` -> `mintick` / `runtime_overrides.syminfo_metadata.mintick`:
  `0.00001`. The engine's slippage rounding uses `syminfo.mintick`; it defaults
  to `0.01`, which is wrong for EURUSD and will mis-scale the slippage. Ensure
  the harness wires `syminfo.mintick = 0.00001` before claiming parity.

## Case settings and next steps
The case runs on the 15m chart of the instrument named in the Purpose section,
with chart timezone **UTC**, so the reference trade timestamps are UTC,
matching `tv_trades_csv_tz: "utc"` and `engine_chart_timezone: "Etc/UTC"` in
`inputs.json`. Strategy settings are as declared in `strategy.pine` (initial
capital 1,000,000, `commission_value=0`, **`slippage=2`**,
`default_qty_value=1`, `pyramiding=1`, `process_orders_on_close=false`); the
`strategy(...)` header already encodes them. The reference trades are in
`tv_trades.csv` in this directory, and the OHLCV feed file covers the same
window as those trades.

1. Move this directory into `corpus/validation/` to enroll it in the parity sweep.

## Diagnostic interpretation
| Result | Conclusion |
|---|---|
| `excellent` (0 trade-count drift, tight pnl) | Engine handles 5-dp pricing and sub-pip (`slippage*0.00001`) rounding bit-exact vs TV. |
| fill prices off by ~0.00001-0.00002 | Slippage rounding / mintick scaling. Verify `syminfo.mintick = 0.00001` reached the engine (default `0.01` mis-scales `slip = slippage_ * syminfo_mintick_`). |
| broad trade-count / pnl drift | OHLCV input mismatch: the bar CSV differs from the bars behind the reference trades; check that both cover the same window. |
