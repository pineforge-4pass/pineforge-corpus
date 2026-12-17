# pyramid-carry-probe-01-deferred-flip

**Gap addressed**: X5 / Pine#10 / C++#7 — pyramiding>1 with deferred-flip entries surviving `strategy.close_all`.

**Expected behavior**: excellent. Pending stop-flip entries queued before `close_all` must either be cancelled or correctly resequenced (close-then-flip) per TV semantics.

**Risk**: carry capture order in single `on_bar`, stale stop-entry leftover after flat reset, pyramiding stack reset boundary.

**Reference trades**: held in `tv_trades.csv`. Same window as the corpus 15m bar feed.
