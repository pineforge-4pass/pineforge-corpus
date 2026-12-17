# leverage-margin-call-perp-5x-01

## Purpose

Isolate TradingView's broker-emulator **forced liquidation (Margin Call)** for an
**in-position long held through an adverse move at 5x leverage**.

The strategy declares `margin_long=20, margin_short=20` — 20% required margin,
i.e. **5x leverage**. A single, oversized long (notional ≈ 5 × `initial_capital`)
is entered **once** near the start of the feed (first bar at/after `bar_index 50`,
while flat and with no prior closed trades) and is **never exited by the script**.
There is no `strategy.close` / `strategy.exit` anywhere.

If price falls far enough that the position's losses exhaust the posted 20%
margin, TradingView's emulator injects a **Margin Call** exit row that the script
itself never issued.

### Expected divergence (this is the finding)

The PineForge engine currently has **no in-position liquidation path**: it holds
the entry indefinitely and produces no margin-call exit. This probe is **expected
to expose that gap** — TV emits a forced-liquidation exit, the engine does not.
The divergence is the point of the probe, not a bug to mask. `inputs.json` records
`expect_tv_match: false` accordingly.

In the reference trades the forced exit is labeled explicitly as **Margin Call**
in the Type / Signal column.

## Feed

This probe is **not** runnable against the corpus default feed unattended (it is
filed as a different-feed / instrument probe). The maintainer who holds
`tv_trades.csv` supplies the matching **BINANCE:ETHUSDT.P** (Binance USDT-M
perpetual) **15m** OHLCV CSV and points `ohlcv_csv` in `inputs.json` at it. Use
the same 15m bars the reference trades ran on, so the adverse move that
triggers the Margin Call is reproduced bar-for-bar. The corpus
`ohlcv_ETH-USDT-USDT_15m*.csv` feeds are the same instrument family and are the
recommended source.

## Case settings and next steps

The case runs on the 15m chart of the instrument named in the Feed section
above, with chart timezone `Asia/Taipei (UTC+8)` — the corpus default. The
verifier parses the reference trade timestamps as UTC+8 wall time and engine
timestamps as UTC. `inputs.json` holds `engine_chart_timezone: "Asia/Taipei"`
and `tv_trades_csv_tz: "utc+8"`; if the reference trades use a different chart
tz, update `tv_trades_csv_tz` to match (e.g. `"utc"`).

The script header sets initial capital 1,000,000, `commission_value=0`,
`slippage=0`, `default_qty_value=1`, `pyramiding=1`,
`process_orders_on_close=false`, and crucially `margin_long=20, margin_short=20`
(**5x leverage**). The 20% long / 20% short margin is what enables the Margin
Call; everything else stays at the script-declared values.

The reference trades are in `tv_trades.csv` in this directory and include the
**Margin Call** row(s) — that forced-liquidation exit is the whole point of the
probe.

1. Move this directory into `corpus/validation/` and run `./scripts/run_corpus.sh`
   (or `scripts/verify_corpus.py`). The expected result is a documented
   divergence: TV has a Margin Call exit, the engine holds the position open.
