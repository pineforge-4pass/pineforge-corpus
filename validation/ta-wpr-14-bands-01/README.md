# ta-wpr-14-bands-01

## Purpose

Isolates `ta.wpr(length)` — Williams %R(14) — against TradingView. Williams %R is the
oscillator `(ta.highest(high, len) - close) / (ta.highest(high, len) - ta.lowest(low, len)) * -100`,
ranging from -100 (most oversold) to 0 (most overbought), with close/high/low taken as
implicit native sources. The strategy goes long when %R crosses up through the -80
oversold band and short when %R crosses down through the -20 overbought band, so the
reference trades adjudicate the engine's %R sign, range, and the rolling highest/lowest(14) window
alignment in a single probe.

## Case settings and next steps

The case runs on the 15m chart of the corpus default feed's instrument, with
chart timezone **UTC**. Every `strategy()` setting stays at the value declared
in the script (initial capital 1,000,000, commission 0, slippage 0,
qty_type=fixed, qty_value=1, pyramiding=1, process_orders_on_close=false). The
reference trades are in **tv_trades.csv** in this directory.

1. Move this whole directory into `corpus/validation/` to register it in the parity sweep.

## Engine run

- Feed: ETH-USDT-USDT 15m, 6-month warmup (corpus default).
- Result: 1767 trades, net_profit ~= -3624.54 over 53929 bars.
- Reproduce:
  ```bash
  EIGEN=/opt/homebrew/include/eigen3
  clang++ -std=c++17 -O2 -ffp-contract=off -fPIC -shared -I include -I "$EIGEN" \
    proposed-probes/ta-wpr-14-bands-01/generated.cpp \
    -Wl,-force_load,build/lib/libpineforge.a \
    -o proposed-probes/ta-wpr-14-bands-01/strategy.dylib
  python3 scripts/run_strategy.py proposed-probes/ta-wpr-14-bands-01 --so-name strategy.dylib
  ```
