# ta-cmo-9-zero-cross-01

## Purpose

Isolate `ta.cmo(series, length)` — the Chande Momentum Oscillator — against
TradingView parity. CMO sums up-moves and down-moves over `length` bars and
returns `100 * (sumUp - sumDown) / (sumUp + sumDown)`, bounded to [-100, +100].

This probe computes `cmo = ta.cmo(close, 9)` and drives a flat long/short flip
purely off the zero-line sign change:

- `ta.crossover(cmo, 0)`  -> `strategy.entry("L", strategy.long)`
- `ta.crossunder(cmo, 0)` -> `strategy.entry("S", strategy.short)`

No signal line, no thresholds, no filters — the only moving part is CMO itself,
so the reference trades adjudicate the engine's CMO warmup window and
up/down accumulation directly. CMO has no TradingView-parity coverage in the
corpus yet.

## Engine run (already done)

- Feed: ETH-USDT-USDT 15m, 6-month warmup (corpus default feed).
- Result: 6189 trades, net_profit=1442.20, 53929 bars -> `engine_trades.csv`.

## Case settings and next steps

The case runs on the 15m chart of the same instrument as the corpus feed, with
the chart timezone set to UTC so the reference trade timestamps line up with the
engine's UTC bars. No `strategy()` setting is changed — the script already pins
initial_capital=1,000,000, commission=0, slippage=0, default_qty=1,
pyramiding=1, process_orders_on_close=false. The reference trades are in
`tv_trades.csv` in this directory.

1. Move this whole directory into `corpus/validation/` so the corpus sweep
   (`./scripts/run_corpus.sh`) picks it up.

## Files

- `strategy.pine`    — clean-room Pine v6 source.
- `generated.cpp`    — transpiled engine strategy (`ta::CMO`).
- `strategy.dylib`   — compiled engine strategy.
- `engine_trades.csv`— engine run output (6189 trades).
- `inputs.json`      — feed note (ETH-USDT-USDT 15m warmup6m).
- `tv_trades.csv`    — reference trades for parity.
