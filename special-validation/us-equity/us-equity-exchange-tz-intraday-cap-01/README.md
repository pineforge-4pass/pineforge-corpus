> Moved into `special-validation/us-equity/` (categorized layout). Build via
> `bash special-validation/build_specials.sh`; `make_feed.py` lives at the
> special-validation root (`../../make_feed.py`).

# us-equity-exchange-tz-intraday-cap  (SPECIAL — in corpus, outside the sweep)

A standalone TV-parity probe that validates **intraday-cap day rollover on a
real US-equity session viewed on a non-UTC chart**. It lives in the corpus at
`corpus/special-validation/` — one level deep, so the `corpus/*/*/` glob in
`run_corpus.sh` (and the corpus CMake build, and `verify_corpus.py --all`)
does **not** pick it up. Different instrument, its own OHLCV feed, different
topic.

## ⚠️ Data is not committed (S&P/CBOE licensing)

Unlike the crypto probes, this uses **SPX** (S&P 500 index) data, which is
licensed market data that must not be redistributed in the public corpus. So
`ohlcv_SPX_5m.csv` and `tv_trades.csv` are **git-ignored** — you reproduce
them locally. Tracked here: `strategy.pine`,
`generated.cpp`, `inputs.json`, `build.sh`, `make_feed.py`, this README.

## Result (when reproduced)
`-> excellent`, **920 / 920 trades matched, 0% entry/exit/PnL delta** vs the
TradingView export. (TV raw 921 includes one trailing open position at the data
edge; 920 closed trades match.)

## What it proves
- Symbol `SP:SPX`, 5m, RTH `0930-1600` America/New_York, charted in **UTC+8**.
- In UTC+8 the RTH session spans ~21:30→04:00, **crossing chart-local midnight
  (00:00 Asia/Taipei = 16:00 UTC) mid-session** — exactly where the intraday-cap
  day-rollover timezone choice matters.
- `strategy.risk.max_intraday_filled_orders(5)` resets on the **chart** timezone
  (`engine_chart_timezone = Asia/Taipei`), and the engine matches TV bit-for-bit.
- => TradingView rolls the intraday cap on the **chart timezone**, not the
  exchange trading day — generalizing the probe-97 (crypto/UTC+8) finding to a
  real US-equity session. Confirms the deliberate decision to keep the intraday
  gates on `chart_timezone_` (NOT `syminfo_.timezone`); an exchange-tz gate would
  have diverged here. Resolves the exchange-tz-validation item of engine #26.

---

## Reproduce on SPX (step by step)

### 1. Build the engine feed
Each raw input file has the columns `time,open,high,low,close,Volume`, with
`time` in unix **seconds**.
From this directory:
```bash
python make_feed.py ohlcv_SPX_5m.csv \
    raw_a.csv raw_b.csv
```
This merges → de-dupes by timestamp → sorts → converts seconds→ms and writes
`ohlcv_SPX_5m.csv` in engine format (`timestamp,open,high,low,close,volume`).
Reference feed used for the validated result: 20,365 unique bars,
2025-05-19 → 2026-05-29 UTC.

The reference trades are in `tv_trades.csv` in this directory, and every trade
falls inside the window of that feed.

### 2. Build, run, verify
```bash
# engine must be built first (build/lib/libpineforge.a):
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -DPINEFORGE_BUILD_TESTS=ON && cmake --build build -j

./corpus/special-validation/build.sh
python scripts/run_strategy.py corpus/special-validation --so-name strategy.dylib
python scripts/verify_corpus.py corpus/special-validation
# expect: -> excellent
```

`inputs.json` already pins the tz wiring: `ohlcv_csv = ohlcv_SPX_5m.csv`,
`engine_chart_timezone = Asia/Taipei`, `tv_trades_csv_tz = utc_plus_8`,
syminfo session `0930-1600:23456` / timezone `America/New_York`. If the
reference trades use a different chart tz, update all three to match.

### Regenerating generated.cpp (private codegen)
`generated.cpp` is committed so the probe builds without the transpiler. To
re-emit after a `strategy.pine` edit, run the private codegen's
`scripts/regen_corpus_cpp.py` (or `transpile(strategy.pine)`).
