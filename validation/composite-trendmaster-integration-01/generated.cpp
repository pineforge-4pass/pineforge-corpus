#include <pineforge/source/pine_strategy_host.hpp>
#include <pineforge/ta.hpp>
#if __has_include(<pineforge/checked_settings.hpp>)
#include <pineforge/checked_settings.hpp>
#endif
#include <pineforge/source/pine_ta_length.hpp>
#ifndef PINEFORGE_HAS_PINE_FIXED_LENGTH
#error "generated code requires the paired pineforge-engine fixed-length adapters (PINEFORGE_HAS_PINE_FIXED_LENGTH)"
#endif
#include <pineforge/run_failure.hpp>
#include <exception>
#include <pineforge/math.hpp>
#include <pineforge/series.hpp>
#include <pineforge/na.hpp>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <string>
#include <vector>
#include <tuple>
#include <optional>
#include <type_traits>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_map>
#include <pineforge/color.hpp>
#include <pineforge/log.hpp>
#include <pineforge/str_utils.hpp>
#include <pineforge/session_time.hpp>
#include <pineforge/drawing.hpp>
#ifndef PINEFORGE_HAS_NATIVE_LOWERING_V1
#error "generated code requires pineforge-engine native lowering v1 (PINEFORGE_HAS_NATIVE_LOWERING_V1)"
#endif

using namespace pineforge;


#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
#define _PF_NO_DATA_STOP(function, call, line, english) ::pineforge::pine_no_data_stop(function, call, line, english)
#define _PF_OTHER_SYMBOL_STOP(function, symbol, call, line, english) ::pineforge::pine_other_symbol_stop(function, symbol, call, line, english)
#define _PF_ARRAY_STOP(reason, method, english) ::pineforge::pine_array_stop(reason, method, std::string(english).c_str())
#define _PF_COLLECTION_STOP(reason, object, english) ::pineforge::pine_collection_stop(object, reason, english)
#define _PF_NA_STOP(object, english) ::pineforge::pine_na_stop(object, english)
#define _PF_LIMIT_STOP(limit, max, english) ::pineforge::pine_limit_stop(limit, max, english)
#define _PF_UNSUPPORTED_STOP(reason, line, english) ::pineforge::pine_unsupported_stop(reason, line, english)
#define _PF_STRING_STOP(reason, english) ::pineforge::pine_string_stop(reason, english)
#define _PF_ENGINE_INVARIANT(english, legacy_type) ::pineforge::pine_engine_invariant(english)
#define _PF_INVARIANT_AT(container, index) _pf_invariant_at(container, index)
#define _PF_SETTING_FAILURE(strategy, entrypoint, message, reason) (strategy)->_pf_record_setting_failure(entrypoint, message, [] { return reason ? ::pineforge::RunFailureInfo(::pineforge::RunFailureCode::setting_rejected, {{"entrypoint", entrypoint}, {"reason", reason}}) : ::pineforge::RunFailureInfo(::pineforge::RunFailureCode::setting_rejected, {{"entrypoint", entrypoint}}); })
template <typename Container, typename Index>
decltype(auto) _pf_invariant_at(Container& container, Index index) {
    try { return container.at(index); }
    catch (const std::out_of_range& error) { ::pineforge::pine_engine_invariant(error.what()); }
}
#else
#define _PF_NO_DATA_STOP(function, call, line, english) pine_runtime_error(std::string(english))
#define _PF_OTHER_SYMBOL_STOP(function, symbol, call, line, english) pine_runtime_error(std::string(english))
#define _PF_ARRAY_STOP(reason, method, english) pine_runtime_error(english)
#define _PF_COLLECTION_STOP(reason, object, english) pine_runtime_error(english)
#define _PF_NA_STOP(object, english) throw std::runtime_error(english)
#define _PF_LIMIT_STOP(limit, max, english) throw std::length_error(english)
#define _PF_UNSUPPORTED_STOP(reason, line, english) pine_runtime_error(std::string(english))
#define _PF_STRING_STOP(reason, english) pine_runtime_error(std::string(english))
#define _PF_ENGINE_INVARIANT(english, legacy_type) throw legacy_type(english)
#define _PF_INVARIANT_AT(container, index) (container).at(index)
#define _PF_SETTING_FAILURE(strategy, entrypoint, message, reason) (strategy)->_pf_record_setting_failure(entrypoint, message)
#endif

// TradingView's drawing lifetime. A deleted or collected drawing reads like a
// na handle: every getter returns na, every setter does nothing and na() is
// true. A new line, box or label that makes its kind's live count reach
// max_<kind>_count + 6 deletes the oldest drawings of that kind that no var,
// varip or history-read variable holds, until max_<kind>_count remain; one
// held only by an array, a map, an object field, a local or a plain non-var
// variable is collectable. Linefills are never collected.
constexpr int _PF_DRAWING_UNBOUNDED = 2147483647;
template <class T> struct _PFDrawingArg { using type = T; };
template <class R, class Rec, class H, class... A>
inline R _pf_drawing_get(R (*get)(DrawingArena<Rec>&, H, A...),
                         typename _PFDrawingArg<DrawingArena<Rec>&>::type arena,
                         typename _PFDrawingArg<H>::type h,
                         typename _PFDrawingArg<A>::type... args) {
    return arena.alive(h.id) ? get(arena, h, args...) : na<R>();
}
template <class Rec, class H, class... A>
inline void _pf_drawing_set(void (*set)(DrawingArena<Rec>&, H, A...),
                            typename _PFDrawingArg<DrawingArena<Rec>&>::type arena,
                            typename _PFDrawingArg<H>::type h,
                            typename _PFDrawingArg<A>::type... args) {
    if (arena.alive(h.id)) set(arena, h, args...);
}
template <class Rec, class H>
inline bool _pf_drawing_na(const DrawingArena<Rec>& arena, H h) {
    return !arena.alive(h.id);
}
template <class Rec>
inline void _pf_collect_drawings(DrawingArena<Rec>& arena, int keep,
                                 const int32_t* pins, std::size_t pin_count) {
    const std::size_t excess = arena.order().size() - static_cast<std::size_t>(keep);
    std::vector<int32_t> doomed;
    for (int32_t id : arena.order()) {
        if (doomed.size() == excess) break;
        if (std::find(pins, pins + pin_count, id) == pins + pin_count) doomed.push_back(id);
    }
    for (int32_t id : doomed) arena.erase(id);
}

// --- syminfo derivation helpers (PineForge G2) ---
static inline std::string _pf_derive_prefix(const std::string& tickerid) {
    std::size_t colon = tickerid.find(':');
    return (colon == std::string::npos) ? tickerid : tickerid.substr(0, colon);
}

static inline std::string _pf_derive_main_tickerid(const std::string& tickerid) {
    // Strip trailing digits (optionally followed by '!') from the symbol part.
    // e.g. "CME_MINI:ES1!" -> "CME_MINI:ES", "NYMEX:CL2!" -> "NYMEX:CL"
    std::string result = tickerid;
    std::size_t colon = result.find(':');
    std::size_t start = (colon == std::string::npos) ? 0 : colon + 1;
    // Find end of base symbol (strip trailing digits + optional '!')
    std::size_t end = result.size();
    if (end > start && result[end - 1] == '!') {
        --end;
    }
    while (end > start && std::isdigit((unsigned char)result[end - 1])) {
        --end;
    }
    return result.substr(0, end);
}

static inline std::string _pf_derive_country(const std::string& tickerid) {
    // Lookup country by exchange prefix (text before ':').
    std::size_t colon = tickerid.find(':');
    std::string prefix = (colon == std::string::npos)
        ? tickerid : tickerid.substr(0, colon);
    static const std::unordered_map<std::string, std::string> _tbl = {
        {"AMEX", "US"},
        {"AQUIS", "GB"},
        {"ARCA", "US"},
        {"ASX", "AU"},
        {"B3", "BR"},
        {"BMF", "BR"},
        {"BMFBOVESPA", "BR"},
        {"BSE", "IN"},
        {"CBOE", "US"},
        {"CBOT", "US"},
        {"CME", "US"},
        {"CME_MINI", "US"},
        {"COINBASE", "US"},
        {"COMEX", "US"},
        {"HKEX", "HK"},
        {"JSE", "ZA"},
        {"KOSPI", "KR"},
        {"KRX", "KR"},
        {"LSE", "GB"},
        {"MOEX", "RU"},
        {"NASDAQ", "US"},
        {"NSE", "IN"},
        {"NYMEX", "US"},
        {"NYSE", "US"},
        {"OSE", "JP"},
        {"OTC", "US"},
        {"SGX", "SG"},
        {"SIX", "CH"},
        {"SSE", "CN"},
        {"SZSE", "CN"},
        {"TSE", "JP"},
        {"TSX", "CA"},
        {"UPBIT", "KR"},
        {"VENTURE", "CA"},
        {"XETRA", "DE"}
    };
    auto it = _tbl.find(prefix);
    return (it != _tbl.end()) ? it->second : na<std::string>();
}
// --- end syminfo derivation helpers ---

class GeneratedStrategy : public pineforge::source::PineStrategyHost {
public:
    ta::PivotHigh _ta_pivothigh_1;
    std::vector<double> _precalc__ta_pivothigh_1;
    ta::PivotLow _ta_pivotlow_2;
    std::vector<double> _precalc__ta_pivotlow_2;
    pineforge::source::PineEma _ta_ema_3;
    std::vector<double> _precalc__ta_ema_3;
    pineforge::source::PineEma _ta_ema_4;
    std::vector<double> _precalc__ta_ema_4;
    pineforge::source::PineEma _ta_ema_5;
    std::vector<double> _precalc__ta_ema_5;
    pineforge::source::PineFixedRsi _ta_rsi_6;
    std::vector<double> _precalc__ta_rsi_6;
    pineforge::source::PineFixedHighest _ta_highest_7;
    std::vector<double> _precalc__ta_highest_7;
    pineforge::source::PineFixedLowest _ta_lowest_8;
    std::vector<double> _precalc__ta_lowest_8;
    bool _use_precalc = false;
    double last_ph;
    double last_pl;
    int last_ph_x;
    int last_pl_x;
    double prev_ph_y;
    int prev_ph_x;
    double prev_pl_y;
    int prev_pl_x;
    Series<double> hi_now;
    Series<double> lo_now;
    int i_pivot = 0;
    int i_ema_fast = 0;
    int i_ema_mid = 0;
    int i_ema_slow = 0;
    int i_rsi_len = 0;
    double i_rsi_lo = 0.0;
    double i_rsi_hi = 0.0;
    int i_break_len = 0;
    double i_rr = 0.0;
    double ph = 0.0;
    double pl = 0.0;
    double cur_x = 0.0;
    double ema_fast = 0.0;
    double ema_mid = 0.0;
    double ema_slow = 0.0;
    bool stack_bull = false;
    bool stack_bear = false;
    bool trend_bull = false;
    bool trend_bear = false;
    double r = 0.0;
    bool mom_bull = false;
    bool mom_bear = false;
    double break_hi = 0.0;
    double break_lo = 0.0;
    bool struct_bull = false;
    bool struct_bear = false;
    bool gate_long = false;
    bool gate_short = false;
    bool go_long = false;
    bool go_short = false;
    double entry_px = 0.0;
    double sl_px = 0.0;
    double tp_px = 0.0;
    DrawingArena<LineRec> _pf_lines_{_PF_DRAWING_UNBOUNDED};
    DrawingArena<BoxRec> _pf_boxes_{_PF_DRAWING_UNBOUNDED};
    DrawingArena<LabelRec> _pf_labels_{_PF_DRAWING_UNBOUNDED};
    DrawingArena<LinefillRec> _pf_linefills_{_PF_DRAWING_UNBOUNDED};
    bool _var_initialized = false;
    bool _ta_initialized_ = false;
    bool _inputs_initialized_ = false;

    struct _PFScriptState {
        decltype(GeneratedStrategy::_ta_pivothigh_1) _pf_value_0;
        decltype(GeneratedStrategy::_ta_pivotlow_2) _pf_value_1;
        decltype(GeneratedStrategy::_ta_ema_3) _pf_value_2;
        decltype(GeneratedStrategy::_ta_ema_4) _pf_value_3;
        decltype(GeneratedStrategy::_ta_ema_5) _pf_value_4;
        decltype(GeneratedStrategy::_ta_rsi_6) _pf_value_5;
        decltype(GeneratedStrategy::_ta_highest_7) _pf_value_6;
        decltype(GeneratedStrategy::_ta_lowest_8) _pf_value_7;
        decltype(GeneratedStrategy::last_ph) _pf_value_8;
        decltype(GeneratedStrategy::last_pl) _pf_value_9;
        decltype(GeneratedStrategy::last_ph_x) _pf_value_10;
        decltype(GeneratedStrategy::last_pl_x) _pf_value_11;
        decltype(GeneratedStrategy::prev_ph_y) _pf_value_12;
        decltype(GeneratedStrategy::prev_ph_x) _pf_value_13;
        decltype(GeneratedStrategy::prev_pl_y) _pf_value_14;
        decltype(GeneratedStrategy::prev_pl_x) _pf_value_15;
        decltype(GeneratedStrategy::hi_now) _pf_value_16;
        decltype(GeneratedStrategy::lo_now) _pf_value_17;
        decltype(GeneratedStrategy::i_pivot) _pf_value_18;
        decltype(GeneratedStrategy::i_ema_fast) _pf_value_19;
        decltype(GeneratedStrategy::i_ema_mid) _pf_value_20;
        decltype(GeneratedStrategy::i_ema_slow) _pf_value_21;
        decltype(GeneratedStrategy::i_rsi_len) _pf_value_22;
        decltype(GeneratedStrategy::i_rsi_lo) _pf_value_23;
        decltype(GeneratedStrategy::i_rsi_hi) _pf_value_24;
        decltype(GeneratedStrategy::i_break_len) _pf_value_25;
        decltype(GeneratedStrategy::i_rr) _pf_value_26;
        decltype(GeneratedStrategy::ph) _pf_value_27;
        decltype(GeneratedStrategy::pl) _pf_value_28;
        decltype(GeneratedStrategy::cur_x) _pf_value_29;
        decltype(GeneratedStrategy::ema_fast) _pf_value_30;
        decltype(GeneratedStrategy::ema_mid) _pf_value_31;
        decltype(GeneratedStrategy::ema_slow) _pf_value_32;
        decltype(GeneratedStrategy::stack_bull) _pf_value_33;
        decltype(GeneratedStrategy::stack_bear) _pf_value_34;
        decltype(GeneratedStrategy::trend_bull) _pf_value_35;
        decltype(GeneratedStrategy::trend_bear) _pf_value_36;
        decltype(GeneratedStrategy::r) _pf_value_37;
        decltype(GeneratedStrategy::mom_bull) _pf_value_38;
        decltype(GeneratedStrategy::mom_bear) _pf_value_39;
        decltype(GeneratedStrategy::break_hi) _pf_value_40;
        decltype(GeneratedStrategy::break_lo) _pf_value_41;
        decltype(GeneratedStrategy::struct_bull) _pf_value_42;
        decltype(GeneratedStrategy::struct_bear) _pf_value_43;
        decltype(GeneratedStrategy::gate_long) _pf_value_44;
        decltype(GeneratedStrategy::gate_short) _pf_value_45;
        decltype(GeneratedStrategy::go_long) _pf_value_46;
        decltype(GeneratedStrategy::go_short) _pf_value_47;
        decltype(GeneratedStrategy::entry_px) _pf_value_48;
        decltype(GeneratedStrategy::sl_px) _pf_value_49;
        decltype(GeneratedStrategy::tp_px) _pf_value_50;
        decltype(GeneratedStrategy::_pf_lines_) _pf_value_51;
        decltype(GeneratedStrategy::_pf_boxes_) _pf_value_52;
        decltype(GeneratedStrategy::_pf_labels_) _pf_value_53;
        decltype(GeneratedStrategy::_pf_linefills_) _pf_value_54;
        decltype(GeneratedStrategy::_var_initialized) _pf_value_55;
        decltype(GeneratedStrategy::_ta_initialized_) _pf_value_56;
        decltype(GeneratedStrategy::_inputs_initialized_) _pf_value_57;
    };
    static_assert(std::is_copy_constructible_v<_PFScriptState>, "generated Pine state must be deep-copy constructible");
    static_assert(std::is_copy_assignable_v<_PFScriptState>, "generated Pine state must be deep-copy assignable");
    std::optional<_PFScriptState> _pf_script_state_checkpoint_;

    void snapshot_script_state() override {
        _pf_script_state_checkpoint_.emplace(_PFScriptState{
            _ta_pivothigh_1,
            _ta_pivotlow_2,
            _ta_ema_3,
            _ta_ema_4,
            _ta_ema_5,
            _ta_rsi_6,
            _ta_highest_7,
            _ta_lowest_8,
            last_ph,
            last_pl,
            last_ph_x,
            last_pl_x,
            prev_ph_y,
            prev_ph_x,
            prev_pl_y,
            prev_pl_x,
            hi_now,
            lo_now,
            i_pivot,
            i_ema_fast,
            i_ema_mid,
            i_ema_slow,
            i_rsi_len,
            i_rsi_lo,
            i_rsi_hi,
            i_break_len,
            i_rr,
            ph,
            pl,
            cur_x,
            ema_fast,
            ema_mid,
            ema_slow,
            stack_bull,
            stack_bear,
            trend_bull,
            trend_bear,
            r,
            mom_bull,
            mom_bear,
            break_hi,
            break_lo,
            struct_bull,
            struct_bear,
            gate_long,
            gate_short,
            go_long,
            go_short,
            entry_px,
            sl_px,
            tp_px,
            _pf_lines_,
            _pf_boxes_,
            _pf_labels_,
            _pf_linefills_,
            _var_initialized,
            _ta_initialized_,
            _inputs_initialized_,
        });
    }

    void restore_script_state() override {
        if (!_pf_script_state_checkpoint_) return;
        this->_ta_pivothigh_1 = _pf_script_state_checkpoint_->_pf_value_0;
        this->_ta_pivotlow_2 = _pf_script_state_checkpoint_->_pf_value_1;
        this->_ta_ema_3 = _pf_script_state_checkpoint_->_pf_value_2;
        this->_ta_ema_4 = _pf_script_state_checkpoint_->_pf_value_3;
        this->_ta_ema_5 = _pf_script_state_checkpoint_->_pf_value_4;
        this->_ta_rsi_6 = _pf_script_state_checkpoint_->_pf_value_5;
        this->_ta_highest_7 = _pf_script_state_checkpoint_->_pf_value_6;
        this->_ta_lowest_8 = _pf_script_state_checkpoint_->_pf_value_7;
        this->last_ph = _pf_script_state_checkpoint_->_pf_value_8;
        this->last_pl = _pf_script_state_checkpoint_->_pf_value_9;
        this->last_ph_x = _pf_script_state_checkpoint_->_pf_value_10;
        this->last_pl_x = _pf_script_state_checkpoint_->_pf_value_11;
        this->prev_ph_y = _pf_script_state_checkpoint_->_pf_value_12;
        this->prev_ph_x = _pf_script_state_checkpoint_->_pf_value_13;
        this->prev_pl_y = _pf_script_state_checkpoint_->_pf_value_14;
        this->prev_pl_x = _pf_script_state_checkpoint_->_pf_value_15;
        this->hi_now = _pf_script_state_checkpoint_->_pf_value_16;
        this->lo_now = _pf_script_state_checkpoint_->_pf_value_17;
        this->i_pivot = _pf_script_state_checkpoint_->_pf_value_18;
        this->i_ema_fast = _pf_script_state_checkpoint_->_pf_value_19;
        this->i_ema_mid = _pf_script_state_checkpoint_->_pf_value_20;
        this->i_ema_slow = _pf_script_state_checkpoint_->_pf_value_21;
        this->i_rsi_len = _pf_script_state_checkpoint_->_pf_value_22;
        this->i_rsi_lo = _pf_script_state_checkpoint_->_pf_value_23;
        this->i_rsi_hi = _pf_script_state_checkpoint_->_pf_value_24;
        this->i_break_len = _pf_script_state_checkpoint_->_pf_value_25;
        this->i_rr = _pf_script_state_checkpoint_->_pf_value_26;
        this->ph = _pf_script_state_checkpoint_->_pf_value_27;
        this->pl = _pf_script_state_checkpoint_->_pf_value_28;
        this->cur_x = _pf_script_state_checkpoint_->_pf_value_29;
        this->ema_fast = _pf_script_state_checkpoint_->_pf_value_30;
        this->ema_mid = _pf_script_state_checkpoint_->_pf_value_31;
        this->ema_slow = _pf_script_state_checkpoint_->_pf_value_32;
        this->stack_bull = _pf_script_state_checkpoint_->_pf_value_33;
        this->stack_bear = _pf_script_state_checkpoint_->_pf_value_34;
        this->trend_bull = _pf_script_state_checkpoint_->_pf_value_35;
        this->trend_bear = _pf_script_state_checkpoint_->_pf_value_36;
        this->r = _pf_script_state_checkpoint_->_pf_value_37;
        this->mom_bull = _pf_script_state_checkpoint_->_pf_value_38;
        this->mom_bear = _pf_script_state_checkpoint_->_pf_value_39;
        this->break_hi = _pf_script_state_checkpoint_->_pf_value_40;
        this->break_lo = _pf_script_state_checkpoint_->_pf_value_41;
        this->struct_bull = _pf_script_state_checkpoint_->_pf_value_42;
        this->struct_bear = _pf_script_state_checkpoint_->_pf_value_43;
        this->gate_long = _pf_script_state_checkpoint_->_pf_value_44;
        this->gate_short = _pf_script_state_checkpoint_->_pf_value_45;
        this->go_long = _pf_script_state_checkpoint_->_pf_value_46;
        this->go_short = _pf_script_state_checkpoint_->_pf_value_47;
        this->entry_px = _pf_script_state_checkpoint_->_pf_value_48;
        this->sl_px = _pf_script_state_checkpoint_->_pf_value_49;
        this->tp_px = _pf_script_state_checkpoint_->_pf_value_50;
        this->_pf_lines_ = _pf_script_state_checkpoint_->_pf_value_51;
        this->_pf_boxes_ = _pf_script_state_checkpoint_->_pf_value_52;
        this->_pf_labels_ = _pf_script_state_checkpoint_->_pf_value_53;
        this->_pf_linefills_ = _pf_script_state_checkpoint_->_pf_value_54;
        this->_var_initialized = _pf_script_state_checkpoint_->_pf_value_55;
        this->_ta_initialized_ = _pf_script_state_checkpoint_->_pf_value_56;
        this->_inputs_initialized_ = _pf_script_state_checkpoint_->_pf_value_57;
    }

    void commit_script_state() override {
        snapshot_script_state();
    }

    explicit GeneratedStrategy() : _ta_pivothigh_1(5, 5), _ta_pivotlow_2(5, 5), _ta_ema_3(21), _ta_ema_4(55), _ta_ema_5(200), _ta_rsi_6(14), _ta_highest_7(20), _ta_lowest_8(20), last_ph(na<double>()), last_pl(na<double>()), last_ph_x(na<int>()), last_pl_x(na<int>()), prev_ph_y(na<double>()), prev_ph_x(na<int>()), prev_pl_y(na<double>()), prev_pl_x(na<int>()) {
#if defined(PINEFORGE_HAS_EXPLICIT_PINE_EXECUTION_ADAPTER_V1)
        pineforge::source::PineStrategyHost::attach_pine_execution_adapter();
#elif defined(PINEFORGE_HAS_EXPLICIT_PINE_CAP_V1)
        pineforge::source::PineStrategyHost::enable_pine_intraday_cap();
#endif
        pineforge::source::PineStrategyConfig cfg{};
        cfg.initial_capital = 1000000.0;
        cfg.default_qty_type = static_cast<int>(QtyType::FIXED);
        cfg.default_qty_value = 1.0;
        cfg.pyramiding = 1;
        cfg.commission_type = static_cast<int>(CommissionType::PERCENT);
        cfg.commission_value = 0.0;
        cfg.slippage = 0;
#if defined(PINEFORGE_HAS_TRADE_HISTORY_POLICY_V1)
        this->set_trade_history_streamable(true);
#endif
        this->configure_pine_strategy(cfg);
    }

    void set_strategy_override(const std::string& key, const std::string& value) {
        pineforge::source::StrategyOverrides overrides{};
        if (key == "initial_capital") {
            overrides.initial_capital = std::stod(value);
        } else if (key == "commission_value") {
            overrides.commission_value = std::stod(value);
        } else if (key == "default_qty_value") {
            overrides.default_qty_value = std::stod(value);
        } else if (key == "pyramiding") {
            overrides.pyramiding = std::stoi(value);
        } else if (key == "slippage") {
            overrides.slippage = std::stoi(value);
        } else if (key == "process_orders_on_close") {
            overrides.process_orders_on_close = (value == "true" || value == "1");
        } else if (key == "calc_on_order_fills") {
            overrides.calc_on_order_fills = (value == "true" || value == "1");
        } else if (key == "close_entries_rule") {
            overrides.close_entries_rule = (value == "ANY" || value == "any" || value == "1");
        } else if (key == "default_qty_type") {
            if (value == "fixed" || value == "strategy.fixed" || value == "0") overrides.default_qty_type = static_cast<int>(QtyType::FIXED);
            else if (value == "percent_of_equity" || value == "strategy.percent_of_equity" || value == "1") overrides.default_qty_type = static_cast<int>(QtyType::PERCENT_OF_EQUITY);
            else if (value == "cash" || value == "strategy.cash" || value == "2") overrides.default_qty_type = static_cast<int>(QtyType::CASH);
            else return;
        } else if (key == "commission_type") {
            if (value == "percent" || value == "strategy.commission.percent" || value == "0") overrides.commission_type = static_cast<int>(CommissionType::PERCENT);
            else if (value == "cash_per_order" || value == "strategy.commission.cash_per_order" || value == "1") overrides.commission_type = static_cast<int>(CommissionType::CASH_PER_ORDER);
            else if (value == "cash_per_contract" || value == "strategy.commission.cash_per_contract" || value == "2") overrides.commission_type = static_cast<int>(CommissionType::CASH_PER_CONTRACT);
            else return;
        } else {
            return;
        }
        pineforge::source::PineStrategyHost::set_strategy_override(overrides);
    }
    bool _pf_setting_failed_ = false;
    std::string _pf_setting_failure_;
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
    ::pineforge::RunFailureInfo _pf_setting_failure_info_{::pineforge::RunFailureCode::none, {}};
#ifdef PF_SETTINGS_API_VERSION
    using _pf_setting_error_base = ::pineforge::checked_settings::LatchedSettingsFailure;
#else
    using _pf_setting_error_base = std::runtime_error;
#endif
    struct _pf_latched_setting_error : _pf_setting_error_base, ::pineforge::RunFailureInfo {
        _pf_latched_setting_error(const std::string& text, const ::pineforge::RunFailureInfo& info)
            : _pf_setting_error_base(text), ::pineforge::RunFailureInfo(info) {}
    };
#endif
    void _pf_record_failure(const char* entrypoint, const char* message) noexcept {
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        try { ::pineforge::note_run_failure_unknown(*this, entrypoint); } catch (...) {}
#else
        try { last_error_ = entrypoint; last_error_ += ": "; last_error_ += message; } catch (...) {}
#endif
    }
    void _pf_record_failure(const char* entrypoint, const std::exception& error) noexcept {
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        try { ::pineforge::note_run_failure(*this, entrypoint, error); } catch (...) {}
#else
        _pf_record_failure(entrypoint, error.what());
#endif
    }
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
    template <typename FailureInfo>
    void _pf_record_setting_failure(const char* entrypoint, const char* message, FailureInfo failure_info) noexcept {
#else
    void _pf_record_setting_failure(const char* entrypoint, const char* message) noexcept {
#endif
        if (!_pf_setting_failed_) {
            _pf_setting_failed_ = true;
            try { _pf_setting_failure_ = entrypoint; _pf_setting_failure_ += ": "; _pf_setting_failure_ += message; } catch (...) {}
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
            try { _pf_setting_failure_info_ = failure_info(); }
            catch (...) { _pf_setting_failure_info_ = ::pineforge::RunFailureInfo(::pineforge::RunFailureCode::out_of_memory, {}); }
#endif
        }
        _pf_refuse_failed_setting(nullptr);
    }
    void _pf_require_settings_ok() const {
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        if (_pf_setting_failed_) throw _pf_latched_setting_error(_pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_, _pf_setting_failure_info_);
#elif defined(PF_SETTINGS_API_VERSION)
        if (_pf_setting_failed_) throw ::pineforge::checked_settings::LatchedSettingsFailure(_pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_);
#else
        if (_pf_setting_failed_) throw std::runtime_error(_pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_);
#endif
    }
    bool _pf_refuse_failed_setting(ReportC* out) noexcept {
        if (!_pf_setting_failed_) return false;
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        try { ::pineforge::note_run_failure(*this, _pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_, _pf_setting_failure_info_.run_failure()); } catch (...) {}
#else
        try { last_error_ = _pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_; } catch (...) {}
#endif
        if (out) *out = ReportC{};
        return true;
    }
#ifdef PF_SETTINGS_API_VERSION
    static pineforge::source::PineStrategyConfig _pf_settings_declared_config() {
        pineforge::source::PineStrategyConfig cfg{};
        cfg.initial_capital = 1000000.0;
        cfg.default_qty_type = static_cast<int>(QtyType::FIXED);
        cfg.default_qty_value = 1.0;
        cfg.pyramiding = 1;
        cfg.commission_type = static_cast<int>(CommissionType::PERCENT);
        cfg.commission_value = 0.0;
        cfg.slippage = 0;
        return cfg;
    }
    std::vector<::pineforge::checked_settings::Setting> _pf_settings_inputs() const {
        return {
            {"Pivot strength", "int", ::pineforge::checked_settings::number(5), {}, 2, 20, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"EMA fast", "int", ::pineforge::checked_settings::number(21), {}, 3, 100, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"EMA mid", "int", ::pineforge::checked_settings::number(55), {}, 10, 200, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"EMA slow", "int", ::pineforge::checked_settings::number(200), {}, 50, 500, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"RSI length", "int", ::pineforge::checked_settings::number(14), {}, 2, 50, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"RSI long threshold", "float", ::pineforge::checked_settings::number(55), {}, 50, 80, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "float"},
            {"RSI short threshold", "float", ::pineforge::checked_settings::number(45), {}, 20, 50, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "float"},
            {"Breakout window", "int", ::pineforge::checked_settings::number(20), {}, 5, 200, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Reward:risk ratio", "float", ::pineforge::checked_settings::number(2.0), {}, 0.5, 10.0, 0.5, 32, true, {}, "float"},
        };
    }
    std::vector<::pineforge::checked_settings::Setting> _pf_settings_overrides() const {
        const double _pf_nan = std::numeric_limits<double>::quiet_NaN();
        const auto _pf_defaults = _pf_settings_declared_config();
        return {
            {"initial_capital", "float", ::pineforge::checked_settings::number(_pf_defaults.initial_capital), {}, 0.0},
            {"commission_value", "float", ::pineforge::checked_settings::number(_pf_defaults.commission_value), {}, 0.0},
            {"default_qty_value", "float", ::pineforge::checked_settings::number(_pf_defaults.default_qty_value), {}, 0.0},
            {"pyramiding", "int", ::pineforge::checked_settings::number(_pf_defaults.pyramiding), {}, 0.0},
            {"slippage", "int", ::pineforge::checked_settings::number(_pf_defaults.slippage), {}, 0.0},
            {"process_orders_on_close", "bool", ::pineforge::checked_settings::number(_pf_defaults.process_orders_on_close), {}, _pf_nan},
            {"calc_on_order_fills", "bool", ::pineforge::checked_settings::number(_pf_defaults.calc_on_order_fills), {}, _pf_nan},
            {"close_entries_rule", "string", _pf_close_entries_rule_word(_pf_defaults.close_entries_rule_any), {"FIFO", "ANY"}, _pf_nan},
            {"default_qty_type", "string", _pf_default_qty_type_word(_pf_defaults.default_qty_type), {"fixed", "percent_of_equity", "cash"}, _pf_nan},
            {"commission_type", "string", _pf_commission_type_word(_pf_defaults.commission_type), {"percent", "cash_per_order", "cash_per_contract"}, _pf_nan},
        };
    }
    static std::string _pf_close_entries_rule_word(int _pf_value) {
        if (_pf_value == 0) return "FIFO";
        if (_pf_value == 1) return "ANY";
        return "invalid";
    }
    static std::string _pf_default_qty_type_word(int _pf_value) {
        if (_pf_value == 0) return "fixed";
        if (_pf_value == 1) return "percent_of_equity";
        if (_pf_value == 2) return "cash";
        return "invalid";
    }
    static std::string _pf_commission_type_word(int _pf_value) {
        if (_pf_value == 0) return "percent";
        if (_pf_value == 1) return "cash_per_order";
        if (_pf_value == 2) return "cash_per_contract";
        return "invalid";
    }
    void _pf_set_input_checked(const std::string& _pf_key, const std::string& _pf_value) {
        if (_pf_refuse_failed_setting(nullptr)) throw ::pineforge::checked_settings::Error{PF_SETTINGS_RUN_FAILED, last_error_.c_str()};
        ::pineforge::checked_settings::require(script_bars_processed() == 0 && stream_phase_ == StreamPhase::IDLE, "settings are frozen after execution begins", PF_SETTINGS_UNSUPPORTED);
        const auto _pf_inputs = _pf_settings_inputs();
        const ::pineforge::checked_settings::Setting* _pf_match = nullptr;
        for (const auto& _pf_input : _pf_inputs) {
            if (_pf_input.name != _pf_key) continue;
            ::pineforge::checked_settings::require(_pf_match == nullptr, "ambiguous input key", PF_SETTINGS_UNSUPPORTED);
            _pf_match = &_pf_input;
        }
        ::pineforge::checked_settings::require(_pf_match != nullptr, "unknown input key");
        const auto _pf_canonical = ::pineforge::checked_settings::validate(*_pf_match, _pf_value);
        set_input(_pf_key, _pf_canonical);
        ::pineforge::checked_settings::require(inputs_.count(_pf_key) && inputs_.at(_pf_key) == _pf_canonical, "input was not installed", PF_SETTINGS_UNSUPPORTED);
    }
    void _pf_set_override_checked(const std::string& _pf_key, const std::string& _pf_value) {
        if (_pf_refuse_failed_setting(nullptr)) throw ::pineforge::checked_settings::Error{PF_SETTINGS_RUN_FAILED, last_error_.c_str()};
        ::pineforge::checked_settings::require(script_bars_processed() == 0 && stream_phase_ == StreamPhase::IDLE, "settings are frozen after execution begins", PF_SETTINGS_UNSUPPORTED);
        for (const auto& _pf_override : _pf_settings_overrides()) {
            if (_pf_override.name != _pf_key) continue;
            auto _pf_alias = _pf_value;
            if (_pf_key == "close_entries_rule") {
                if (_pf_value == "0" || _pf_value == "fifo") _pf_alias = "FIFO";
                if (_pf_value == "1" || _pf_value == "any") _pf_alias = "ANY";
            }
            if (_pf_key == "default_qty_type") {
                if (_pf_value == "0" || _pf_value == "strategy.fixed") _pf_alias = "fixed";
                if (_pf_value == "1" || _pf_value == "strategy.percent_of_equity") _pf_alias = "percent_of_equity";
                if (_pf_value == "2" || _pf_value == "strategy.cash") _pf_alias = "cash";
            }
            if (_pf_key == "commission_type") {
                if (_pf_value == "0" || _pf_value == "strategy.commission.percent") _pf_alias = "percent";
                if (_pf_value == "1" || _pf_value == "strategy.commission.cash_per_order") _pf_alias = "cash_per_order";
                if (_pf_value == "2" || _pf_value == "strategy.commission.cash_per_contract") _pf_alias = "cash_per_contract";
            }
            const auto _pf_canonical = ::pineforge::checked_settings::validate(_pf_override, _pf_alias);
            set_strategy_override(_pf_key, _pf_canonical);
            return;
        }
        throw ::pineforge::checked_settings::Error{PF_SETTINGS_INVALID_ARGUMENT, "unknown override key"};
    }
    std::string _pf_settings_receipt() const {
        ::pineforge::checked_settings::require(!_pf_setting_failed_, _pf_setting_failure_.empty() ? "legacy strategy setter failed" : _pf_setting_failure_.c_str(), PF_SETTINGS_RUN_FAILED);
        std::string _pf_document = "{\"version\":1,\"inputs\":[";
        const auto _pf_inputs = _pf_settings_inputs();
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[0], ::pineforge::checked_settings::number(get_input_int("Pivot strength", 5)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[1], ::pineforge::checked_settings::number(get_input_int("EMA fast", 21)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[2], ::pineforge::checked_settings::number(get_input_int("EMA mid", 55)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[3], ::pineforge::checked_settings::number(get_input_int("EMA slow", 200)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[4], ::pineforge::checked_settings::number(get_input_int("RSI length", 14)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[5], ::pineforge::checked_settings::number(get_input_double("RSI long threshold", 55)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[6], ::pineforge::checked_settings::number(get_input_double("RSI short threshold", 45)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[7], ::pineforge::checked_settings::number(get_input_int("Breakout window", 20)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[8], ::pineforge::checked_settings::number(get_input_double("Reward:risk ratio", 2.0)));
        _pf_document += "],\"overrides\":[";
        const auto _pf_overrides = _pf_settings_overrides();
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[0], ::pineforge::checked_settings::number((std::isnan(override_.initial_capital) ? config_.initial_capital : override_.initial_capital)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[1], ::pineforge::checked_settings::number((std::isnan(override_.commission_value) ? config_.commission_value : override_.commission_value)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[2], ::pineforge::checked_settings::number((std::isnan(override_.default_qty_value) ? config_.default_qty_value : override_.default_qty_value)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[3], ::pineforge::checked_settings::number((override_.pyramiding < 0 ? config_.pyramiding : override_.pyramiding)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[4], ::pineforge::checked_settings::number((override_.slippage < 0 ? config_.slippage : override_.slippage)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[5], ::pineforge::checked_settings::number(static_cast<bool>((override_.process_orders_on_close < 0 ? config_.process_orders_on_close : override_.process_orders_on_close))));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[6], ::pineforge::checked_settings::number(static_cast<bool>((override_.calc_on_order_fills < 0 ? config_.calc_on_order_fills : override_.calc_on_order_fills))));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[7], _pf_close_entries_rule_word((override_.close_entries_rule < 0 ? config_.close_entries_rule_any : override_.close_entries_rule)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[8], _pf_default_qty_type_word((override_.default_qty_type < 0 ? config_.default_qty_type : override_.default_qty_type)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_overrides[9], _pf_commission_type_word((override_.commission_type < 0 ? config_.commission_type : override_.commission_type)));
        return _pf_document + "]}";
    }
#endif

#ifndef PINEFORGE_HAS_SCRIPT_RUN_PREPARE_V1
#error "Generated lifecycle reset requires a matching PineForge engine; rebuild with script-run preparation support"
#endif
    void prepare_script_run(const Bar* bars, int n, bool allow_precalculation) override {
        _pf_require_settings_ok();
        _pf_script_state_checkpoint_.reset();
        this->_ta_pivothigh_1 = decltype(this->_ta_pivothigh_1)(5, 5);
        this->_precalc__ta_pivothigh_1 = decltype(this->_precalc__ta_pivothigh_1){};
        this->_ta_pivotlow_2 = decltype(this->_ta_pivotlow_2)(5, 5);
        this->_precalc__ta_pivotlow_2 = decltype(this->_precalc__ta_pivotlow_2){};
        this->_ta_ema_3 = decltype(this->_ta_ema_3)(21);
        this->_precalc__ta_ema_3 = decltype(this->_precalc__ta_ema_3){};
        this->_ta_ema_4 = decltype(this->_ta_ema_4)(55);
        this->_precalc__ta_ema_4 = decltype(this->_precalc__ta_ema_4){};
        this->_ta_ema_5 = decltype(this->_ta_ema_5)(200);
        this->_precalc__ta_ema_5 = decltype(this->_precalc__ta_ema_5){};
        this->_ta_rsi_6 = decltype(this->_ta_rsi_6)(14);
        this->_precalc__ta_rsi_6 = decltype(this->_precalc__ta_rsi_6){};
        this->_ta_highest_7 = decltype(this->_ta_highest_7)(20);
        this->_precalc__ta_highest_7 = decltype(this->_precalc__ta_highest_7){};
        this->_ta_lowest_8 = decltype(this->_ta_lowest_8)(20);
        this->_precalc__ta_lowest_8 = decltype(this->_precalc__ta_lowest_8){};
        this->_use_precalc = false;
        this->last_ph = decltype(this->last_ph)(na<double>());
        this->last_pl = decltype(this->last_pl)(na<double>());
        this->last_ph_x = decltype(this->last_ph_x)(na<int>());
        this->last_pl_x = decltype(this->last_pl_x)(na<int>());
        this->prev_ph_y = decltype(this->prev_ph_y)(na<double>());
        this->prev_ph_x = decltype(this->prev_ph_x)(na<int>());
        this->prev_pl_y = decltype(this->prev_pl_y)(na<double>());
        this->prev_pl_x = decltype(this->prev_pl_x)(na<int>());
        this->hi_now = decltype(this->hi_now){};
        this->lo_now = decltype(this->lo_now){};
        this->i_pivot = 0;
        this->i_ema_fast = 0;
        this->i_ema_mid = 0;
        this->i_ema_slow = 0;
        this->i_rsi_len = 0;
        this->i_rsi_lo = 0.0;
        this->i_rsi_hi = 0.0;
        this->i_break_len = 0;
        this->i_rr = 0.0;
        this->ph = 0.0;
        this->pl = 0.0;
        this->cur_x = 0.0;
        this->ema_fast = 0.0;
        this->ema_mid = 0.0;
        this->ema_slow = 0.0;
        this->stack_bull = false;
        this->stack_bear = false;
        this->trend_bull = false;
        this->trend_bear = false;
        this->r = 0.0;
        this->mom_bull = false;
        this->mom_bear = false;
        this->break_hi = 0.0;
        this->break_lo = 0.0;
        this->struct_bull = false;
        this->struct_bear = false;
        this->gate_long = false;
        this->gate_short = false;
        this->go_long = false;
        this->go_short = false;
        this->entry_px = 0.0;
        this->sl_px = 0.0;
        this->tp_px = 0.0;
        this->_pf_lines_ = decltype(this->_pf_lines_){_PF_DRAWING_UNBOUNDED};
        this->_pf_boxes_ = decltype(this->_pf_boxes_){_PF_DRAWING_UNBOUNDED};
        this->_pf_labels_ = decltype(this->_pf_labels_){_PF_DRAWING_UNBOUNDED};
        this->_pf_linefills_ = decltype(this->_pf_linefills_){_PF_DRAWING_UNBOUNDED};
        this->_var_initialized = false;
        this->_ta_initialized_ = false;
        this->_inputs_initialized_ = false;
        if (allow_precalculation) precalculate(bars, n);
    }

    Line _pf_collect_lines_(Line _pf_new) {
        if ((int)this->_pf_lines_.order().size() >= 506) {
            const int32_t _pf_held[] = {_pf_new.id};
            _pf_collect_drawings(this->_pf_lines_, 500, _pf_held,
                                 sizeof(_pf_held) / sizeof(_pf_held[0]));
        }
        return _pf_new;
    }
    Box _pf_collect_boxes_(Box _pf_new) {
        if ((int)this->_pf_boxes_.order().size() >= 56) {
            const int32_t _pf_held[] = {_pf_new.id};
            _pf_collect_drawings(this->_pf_boxes_, 50, _pf_held,
                                 sizeof(_pf_held) / sizeof(_pf_held[0]));
        }
        return _pf_new;
    }
    Label _pf_collect_labels_(Label _pf_new) {
        if ((int)this->_pf_labels_.order().size() >= 56) {
            const int32_t _pf_held[] = {_pf_new.id};
            _pf_collect_drawings(this->_pf_labels_, 50, _pf_held,
                                 sizeof(_pf_held) / sizeof(_pf_held[0]));
        }
        return _pf_new;
    }

    void on_source_bar(const Bar& bar) override {
        if (!_inputs_initialized_) {
            i_pivot = get_input_int("Pivot strength", 5);
            i_ema_fast = get_input_int("EMA fast", 21);
            i_ema_mid = get_input_int("EMA mid", 55);
            i_ema_slow = get_input_int("EMA slow", 200);
            i_rsi_len = get_input_int("RSI length", 14);
            i_rsi_lo = get_input_double("RSI long threshold", 55);
            i_rsi_hi = get_input_double("RSI short threshold", 45);
            i_break_len = get_input_int("Breakout window", 20);
            i_rr = get_input_double("Reward:risk ratio", 2.0);
            _inputs_initialized_ = true;
        }
        if (!_var_initialized) {
            _var_initialized = true;
        } else {
        }
        if (!_ta_initialized_) {
            _ta_pivothigh_1 = ta::PivotHigh(get_input_int("Pivot strength", 5), get_input_int("Pivot strength", 5));
            _ta_pivotlow_2 = ta::PivotLow(get_input_int("Pivot strength", 5), get_input_int("Pivot strength", 5));
            _ta_ema_3 = pineforge::source::PineEma(get_input_int("EMA fast", 21));
            _ta_ema_4 = pineforge::source::PineEma(get_input_int("EMA mid", 55));
            _ta_ema_5 = pineforge::source::PineEma(get_input_int("EMA slow", 200));
            _ta_rsi_6 = pineforge::source::PineFixedRsi(get_input_int("RSI length", 14));
            _ta_highest_7 = pineforge::source::PineFixedHighest(get_input_int("Breakout window", 20));
            _ta_lowest_8 = pineforge::source::PineFixedLowest(get_input_int("Breakout window", 20));
            _ta_initialized_ = true;
        }
        ph = (history_advances_new_bar() ? _ta_pivothigh_1.compute(current_bar_.high) : _ta_pivothigh_1.recompute(current_bar_.high));
        pl = (history_advances_new_bar() ? _ta_pivotlow_2.compute(current_bar_.low) : _ta_pivotlow_2.recompute(current_bar_.low));
        if (!(is_na(ph))) {
            cur_x = (pine_bar_index() - i_pivot);
            if ((!(is_na(last_ph)) && !(is_na(last_ph_x)))) {
                _pf_collect_lines_(pf_line_new(_pf_lines_, [&](){ auto _pf_v = (last_ph_x); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -9223372036854775808.0 && _pf_v < 9223372036854775808.0) ? (int64_t)_pf_v : na<int64_t>(); else return is_na(_pf_v) ? na<int64_t>() : (int64_t)_pf_v; }(), (double)(last_ph), [&](){ auto _pf_v = (cur_x); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -9223372036854775808.0 && _pf_v < 9223372036854775808.0) ? (int64_t)_pf_v : na<int64_t>(); else return is_na(_pf_v) ? na<int64_t>() : (int64_t)_pf_v; }(), (double)(ph), XLoc::bar_index, false, false));
            }
            prev_ph_y = last_ph;
            prev_ph_x = last_ph_x;
            last_ph = ph;
            last_ph_x = [&](){ auto _pf_v = (cur_x); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (!(is_na(pl))) {
            cur_x = (pine_bar_index() - i_pivot);
            if ((!(is_na(last_pl)) && !(is_na(last_pl_x)))) {
                _pf_collect_lines_(pf_line_new(_pf_lines_, [&](){ auto _pf_v = (last_pl_x); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -9223372036854775808.0 && _pf_v < 9223372036854775808.0) ? (int64_t)_pf_v : na<int64_t>(); else return is_na(_pf_v) ? na<int64_t>() : (int64_t)_pf_v; }(), (double)(last_pl), [&](){ auto _pf_v = (cur_x); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -9223372036854775808.0 && _pf_v < 9223372036854775808.0) ? (int64_t)_pf_v : na<int64_t>(); else return is_na(_pf_v) ? na<int64_t>() : (int64_t)_pf_v; }(), (double)(pl), XLoc::bar_index, false, false));
            }
            prev_pl_y = last_pl;
            prev_pl_x = last_pl_x;
            last_pl = pl;
            last_pl_x = [&](){ auto _pf_v = (cur_x); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        ema_fast = (history_advances_new_bar() ? _ta_ema_3.compute(current_bar_.close) : _ta_ema_3.recompute(current_bar_.close));
        ema_mid = (history_advances_new_bar() ? _ta_ema_4.compute(current_bar_.close) : _ta_ema_4.recompute(current_bar_.close));
        ema_slow = (history_advances_new_bar() ? _ta_ema_5.compute(current_bar_.close) : _ta_ema_5.recompute(current_bar_.close));
        stack_bull = (([&]{ auto _pna_l = (ema_fast); auto _pna_r = (ema_mid); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (ema_mid); auto _pna_r = (ema_slow); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()));
        stack_bear = (([&]{ auto _pna_l = (ema_fast); auto _pna_r = (ema_mid); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (ema_mid); auto _pna_r = (ema_slow); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        trend_bull = ([&]{ auto _pna_l = (ema_fast); auto _pna_r = (ema_mid); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        trend_bear = ([&]{ auto _pna_l = (ema_fast); auto _pna_r = (ema_mid); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }());
        r = (history_advances_new_bar() ? _ta_rsi_6.compute(current_bar_.close) : _ta_rsi_6.recompute(current_bar_.close));
        mom_bull = ([&]{ auto _pna_l = (r); auto _pna_r = (i_rsi_lo); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        mom_bear = ([&]{ auto _pna_l = (r); auto _pna_r = (i_rsi_hi); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }());
        if (history_advances_new_bar()) hi_now.push((history_advances_new_bar() ? _ta_highest_7.compute(current_bar_.high) : _ta_highest_7.recompute(current_bar_.high)));
        else hi_now.update((history_advances_new_bar() ? _ta_highest_7.compute(current_bar_.high) : _ta_highest_7.recompute(current_bar_.high)));
        if (history_advances_new_bar()) lo_now.push((history_advances_new_bar() ? _ta_lowest_8.compute(current_bar_.low) : _ta_lowest_8.recompute(current_bar_.low)));
        else lo_now.update((history_advances_new_bar() ? _ta_lowest_8.compute(current_bar_.low) : _ta_lowest_8.recompute(current_bar_.low)));
        break_hi = hi_now[1];
        break_lo = lo_now[1];
        struct_bull = ([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (break_hi); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        struct_bear = ([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (break_lo); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }());
        gate_long = ((trend_bull && mom_bull) && struct_bull);
        gate_short = ((trend_bear && mom_bear) && struct_bear);
        go_long = ((stack_bull && gate_long) && !(is_na(last_pl)));
        go_short = ((stack_bear && gate_short) && !(is_na(last_ph)));
        if ((go_long && ([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) || _pfc_eq); }()))) {
            strategy_entry(std::string("L"), true, na<double>(), na<double>(), 1, std::string("integ trend long"), "", 0, -1);
        }
        if ((go_short && ([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) || _pfc_eq); }()))) {
            strategy_entry(std::string("S"), false, na<double>(), na<double>(), 1, std::string("integ trend short"), "", 0, -1);
        }
        entry_px = (signed_position_size() == 0.0 ? na<double>() : position_entry_price_);
        if ((([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && !(is_na(last_pl)))) {
            sl_px = last_pl;
            tp_px = (entry_px + ((entry_px - last_pl) * i_rr));
            strategy_exit(std::string("Brk"), std::string("L"), tp_px, sl_px, na<double>(), na<double>(), na<double>(), 100.0, "", na<double>(), "", na<double>(), na<double>());
        }
        if ((([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()) && !(is_na(last_ph)))) {
            sl_px = last_ph;
            tp_px = (entry_px - ((last_ph - entry_px) * i_rr));
            strategy_exit(std::string("Brk"), std::string("S"), tp_px, sl_px, na<double>(), na<double>(), na<double>(), 100.0, "", na<double>(), "", na<double>(), na<double>());
        }
    }

    void precalculate(const Bar* bars, int n) {
        _use_precalc = false;
        if (n <= 0 || bars == nullptr) return;

        _precalc__ta_pivothigh_1.resize(n);
        _precalc__ta_pivotlow_2.resize(n);
        _precalc__ta_ema_3.resize(n);
        _precalc__ta_ema_4.resize(n);
        _precalc__ta_ema_5.resize(n);
        _precalc__ta_rsi_6.resize(n);
        _precalc__ta_highest_7.resize(n);
        _precalc__ta_lowest_8.resize(n);

        _ta_pivothigh_1 = ta::PivotHigh(get_input_int("Pivot strength", 5), get_input_int("Pivot strength", 5));
        _ta_pivotlow_2 = ta::PivotLow(get_input_int("Pivot strength", 5), get_input_int("Pivot strength", 5));
        _ta_ema_3 = pineforge::source::PineEma(get_input_int("EMA fast", 21));
        _ta_ema_4 = pineforge::source::PineEma(get_input_int("EMA mid", 55));
        _ta_ema_5 = pineforge::source::PineEma(get_input_int("EMA slow", 200));
        _ta_rsi_6 = pineforge::source::PineFixedRsi(get_input_int("RSI length", 14));
        _ta_highest_7 = pineforge::source::PineFixedHighest(get_input_int("Breakout window", 20));
        _ta_lowest_8 = pineforge::source::PineFixedLowest(get_input_int("Breakout window", 20));


        try {
            for (int i = 0; i < n; ++i) {
                if (_src_series_active_) {
                    const double _pc_o = bars[i].open;
                    const double _pc_h = bars[i].high;
                    const double _pc_l = bars[i].low;
                    const double _pc_c = bars[i].close;
                    const double _pc_v = bars[i].volume;
                    _src_open_.push(_pc_o);   _src_high_.push(_pc_h);   _src_low_.push(_pc_l);
                    _src_close_.push(_pc_c);  _src_volume_.push(_pc_v);
                    _src_hl2_.push((_pc_h + _pc_l) / 2.0);
                    _src_hlc3_.push((_pc_h + _pc_l + _pc_c) / 3.0);
                    _src_ohlc4_.push((_pc_o + _pc_h + _pc_l + _pc_c) / 4.0);
                    _src_hlcc4_.push((_pc_h + _pc_l + _pc_c + _pc_c) / 4.0);
                }
                _precalc__ta_pivothigh_1[i] = _ta_pivothigh_1.compute(bars[i].high);
                _precalc__ta_pivotlow_2[i] = _ta_pivotlow_2.compute(bars[i].low);
                _precalc__ta_ema_3[i] = _ta_ema_3.compute(bars[i].close);
                _precalc__ta_ema_4[i] = _ta_ema_4.compute(bars[i].close);
                _precalc__ta_ema_5[i] = _ta_ema_5.compute(bars[i].close);
                _precalc__ta_rsi_6[i] = _ta_rsi_6.compute(bars[i].close);
                _precalc__ta_highest_7[i] = _ta_highest_7.compute(bars[i].high);
                _precalc__ta_lowest_8[i] = _ta_lowest_8.compute(bars[i].low);
            }
            _use_precalc = true;
        } catch (const std::exception& _pf_precalc_error) {
            const auto* _pf_precalc_failure =
                dynamic_cast<const pineforge::RunFailureInfo*>(&_pf_precalc_error);
            if (!_pf_precalc_failure ||
                _pf_precalc_failure->run_failure_code() !=
                    pineforge::RunFailureCode::pine_invalid_argument) throw;
            // The real bar path checks the length at the original call.
            _precalc__ta_pivothigh_1.clear();
            _precalc__ta_pivotlow_2.clear();
            _precalc__ta_ema_3.clear();
            _precalc__ta_ema_4.clear();
            _precalc__ta_ema_5.clear();
            _precalc__ta_rsi_6.clear();
            _precalc__ta_highest_7.clear();
            _precalc__ta_lowest_8.clear();
        }

        _ta_pivothigh_1 = ta::PivotHigh(get_input_int("Pivot strength", 5), get_input_int("Pivot strength", 5));
        _ta_pivotlow_2 = ta::PivotLow(get_input_int("Pivot strength", 5), get_input_int("Pivot strength", 5));
        _ta_ema_3 = pineforge::source::PineEma(get_input_int("EMA fast", 21));
        _ta_ema_4 = pineforge::source::PineEma(get_input_int("EMA mid", 55));
        _ta_ema_5 = pineforge::source::PineEma(get_input_int("EMA slow", 200));
        _ta_rsi_6 = pineforge::source::PineFixedRsi(get_input_int("RSI length", 14));
        _ta_highest_7 = pineforge::source::PineFixedHighest(get_input_int("Breakout window", 20));
        _ta_lowest_8 = pineforge::source::PineFixedLowest(get_input_int("Breakout window", 20));

    }


};

extern "C" {
#if defined(PINEFORGE_HAS_RUN_FAILURE_CODES_V1) && defined(PF_SETTINGS_API_VERSION)
    int strategy_create_checked(const char* params_json, void** out, char* error, size_t error_capacity);
#endif
    void* strategy_create(const char* params_json) {
#if defined(PINEFORGE_HAS_RUN_FAILURE_CODES_V1) && defined(PF_SETTINGS_API_VERSION)
        void* out = nullptr;
        strategy_create_checked(nullptr, &out, nullptr, 0);
        return out;
#else
        try { return new GeneratedStrategy(); } catch (...) { return nullptr; }
#endif
    }
    void run_backtest(void* s, Bar* bars, int n, ReportC* out) {
        try {
        auto* strat = static_cast<GeneratedStrategy*>(s);
#ifndef PF_SETTINGS_API_VERSION
        if (strat->_pf_refuse_failed_setting(out)) return;
#endif
        strat->run(bars, n);
        if (!strat->_pf_refuse_failed_setting(out)) strat->fill_report(out);
        } catch (const std::exception& _pf_error) {
            if (out) *out = ReportC{};
            if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest", _pf_error);
        } catch (...) {
            if (out) *out = ReportC{};
            if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest", "unknown C++ exception");
        }
    }
    static void _pf_run_backtest_full_impl(void* s, Bar* bars, int n,
                           const char* input_tf, const char* script_tf,
                           int bar_magnifier, int magnifier_samples,
                           int magnifier_dist,
                           ReportC* out) {
        auto* strat = static_cast<GeneratedStrategy*>(s);
#ifndef PF_SETTINGS_API_VERSION
        if (strat->_pf_refuse_failed_setting(out)) return;
#endif
        std::string itf = input_tf ? input_tf : "";
        std::string stf = script_tf ? script_tf : "";
        bool needs_full_run = (bar_magnifier != 0)
            || !itf.empty() || !stf.empty();
        if (!needs_full_run) {
            strat->run(bars, n);
        } else {
            strat->run(bars, n, itf, stf, bar_magnifier != 0, magnifier_samples,
                       static_cast<MagnifierDistribution>(magnifier_dist));
        }
        if (!strat->_pf_refuse_failed_setting(out)) strat->fill_report(out);
    }
    void run_backtest_full(void* s, Bar* bars, int n, const char* input_tf, const char* script_tf,
                           int bar_magnifier, int magnifier_samples, int magnifier_dist, ReportC* out) {
        try { _pf_run_backtest_full_impl(s, bars, n, input_tf, script_tf, bar_magnifier, magnifier_samples, magnifier_dist, out); }
        catch (const std::exception& _pf_error) { if (out) *out = ReportC{}; if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest_full", _pf_error); }
        catch (...) { if (out) *out = ReportC{}; if (s) static_cast<GeneratedStrategy*>(s)->_pf_record_failure("run_backtest_full", "unknown C++ exception"); }
    }
    void strategy_free(void* s) {
        try { delete static_cast<GeneratedStrategy*>(s); } catch (...) {}
    }
    void report_free(ReportC* report) {
        try { BacktestEngine::free_report(report); } catch (...) {}
    }
    void strategy_set_input(void* s, const char* key, const char* value) {
        if (!s || !key || !value) return;
        try { static_cast<GeneratedStrategy*>(s)->set_input(key, value); }
        catch (const std::exception& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_input", _pf_error.what(), nullptr); }
        catch (...) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_input", "unknown C++ exception", nullptr); }
    }
    void strategy_set_override(void* s, const char* key, const char* value) {
        if (!s || !key || !value) return;
        try { static_cast<GeneratedStrategy*>(s)->set_strategy_override(key, value); }
#ifdef PINEFORGE_HAS_RUN_FAILURE_CODES_V1
        catch (const std::invalid_argument& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", _pf_error.what(), "unparseable_value"); }
        catch (const std::out_of_range& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", _pf_error.what(), "unparseable_value"); }
#endif
        catch (const std::exception& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", _pf_error.what(), nullptr); }
        catch (...) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_override", "unknown C++ exception", nullptr); }
    }
    void strategy_set_magnifier_volume_weighted(void* s, int on) {
        if (!s) return;
        try { static_cast<GeneratedStrategy*>(s)->set_magnifier_volume_weighted(on != 0); }
        catch (const std::exception& _pf_error) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_magnifier_volume_weighted", _pf_error.what(), nullptr); }
        catch (...) { _PF_SETTING_FAILURE(static_cast<GeneratedStrategy*>(s), "strategy_set_magnifier_volume_weighted", "unknown C++ exception", nullptr); }
    }
#ifdef PF_SETTINGS_API_VERSION
    uint32_t strategy_settings_api_version(void) { return PF_SETTINGS_API_VERSION; }
    int strategy_create_checked(const char* params_json, void** out, char* error, size_t error_capacity) {
        if (out) *out = nullptr;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(out != nullptr, "strategy output pointer is null");
            ::pineforge::checked_settings::require(!params_json || !*params_json, "params_json is reserved; use checked setters", PF_SETTINGS_UNSUPPORTED);
            *out = new GeneratedStrategy();
        });
    }
    int strategy_set_input_checked(void* s, const char* key, const char* value, char* error, size_t error_capacity) {
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s && key && value, "null strategy, key or value");
            static_cast<GeneratedStrategy*>(s)->_pf_set_input_checked(key, value);
        });
    }
    int strategy_set_override_checked(void* s, const char* key, const char* value, char* error, size_t error_capacity) {
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s && key && value, "null strategy, key or value");
            static_cast<GeneratedStrategy*>(s)->_pf_set_override_checked(key, value);
        });
    }
    int strategy_get_effective_settings(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt(static_cast<GeneratedStrategy*>(s)->_pf_settings_receipt(), json, capacity, required);
        });
    }
    int run_backtest_full_checked(void* s, Bar* bars, int n, const char* input_tf, const char* script_tf, int bar_magnifier, int magnifier_samples, int magnifier_dist, ReportC* out, char* error, size_t error_capacity) {
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s && out && n >= 0 && (n == 0 || bars), "invalid batch arguments");
            _pf_run_backtest_full_impl(s, bars, n, input_tf, script_tf, bar_magnifier, magnifier_samples, magnifier_dist, out);
            const auto& _pf_error = static_cast<GeneratedStrategy*>(s)->last_error();
            ::pineforge::checked_settings::require(_pf_error.empty(), _pf_error.c_str(), PF_SETTINGS_RUN_FAILED);
        });
    }
#endif
#ifdef PF_SETTINGS_API_VERSION
#ifdef PF_CAPABILITIES_API_VERSION
    uint32_t strategy_capabilities_api_version(void) { return PF_CAPABILITIES_API_VERSION; }
    int strategy_capabilities_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"declarations\":{\"backtest_fill_limits_assumption\":0,\"calc_on_every_history_tick\":false,\"calc_on_every_tick\":false,\"calc_on_order_fills\":false,\"currency\":\"currency.NONE\",\"dynamic_requests\":true,\"fill_orders_on_standard_ohlc\":false,\"process_orders_on_close\":false,\"timeframe\":\"\",\"timeframe_gaps\":true,\"use_bar_magnifier\":false},\"requests\":[],\"requirements\":{\"auxiliary_security_feeds\":false,\"fx_curve\":false,\"historical_probe_overrides\":false,\"intrabar_persistence\":false,\"native_security_feeds\":false,\"recorded_series\":false},\"unresolved\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_confirmed_bar_api_version(void) { return 1u; }
    int strategy_confirmed_bar_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"intrabar_persistence\":false,\"orders\":[\"strategy.entry (unproven order shape)\",\"strategy.exit (unproven order shape)\"],\"requests\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_order_shapes_api_version(void) { return 1u; }
    int strategy_order_shapes_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"calls\":[{\"call\":\"entry\",\"comment\":\"literal\",\"context\":\"straight\",\"direction\":\"long\",\"id\":\"literal\",\"limit\":\"absent\",\"oca_name\":\"absent\",\"oca_type\":\"absent\",\"qty\":\"literal\",\"qty_type\":\"absent\",\"site\":0,\"stop\":\"absent\"},{\"call\":\"entry\",\"comment\":\"literal\",\"context\":\"straight\",\"direction\":\"short\",\"id\":\"literal\",\"limit\":\"absent\",\"oca_name\":\"absent\",\"oca_type\":\"absent\",\"qty\":\"literal\",\"qty_type\":\"absent\",\"site\":1,\"stop\":\"absent\"},{\"call\":\"exit\",\"comment\":\"absent\",\"context\":\"straight\",\"form\":\"levels\",\"from_entry\":\"named\",\"id\":\"literal\",\"limit\":\"maybe_na\",\"loss_ticks\":\"absent\",\"oca_name\":\"absent\",\"order\":\"after\",\"profit_ticks\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":2,\"stop\":\"maybe_na\",\"target\":\"long\",\"trail_offset\":\"absent\",\"trail_points\":\"absent\",\"trail_price\":\"absent\"},{\"call\":\"exit\",\"comment\":\"absent\",\"context\":\"straight\",\"form\":\"levels\",\"from_entry\":\"named\",\"id\":\"literal\",\"limit\":\"maybe_na\",\"loss_ticks\":\"absent\",\"oca_name\":\"absent\",\"order\":\"after\",\"profit_ticks\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":3,\"stop\":\"maybe_na\",\"target\":\"short\",\"trail_offset\":\"absent\",\"trail_points\":\"absent\",\"trail_price\":\"absent\"}],\"entry_ids\":{\"long\":1,\"multi_site\":0,\"shared\":0,\"short\":1},\"host_reads\":[\"StreamPhase\",\"_src_close_\",\"_src_high_\",\"_src_hl2_\",\"_src_hlc3_\",\"_src_hlcc4_\",\"_src_low_\",\"_src_ohlc4_\",\"_src_open_\",\"_src_series_active_\",\"_src_volume_\",\"commit_script_state\",\"config_\",\"configure_pine_strategy\",\"current_bar_\",\"fill_report\",\"get_input_double\",\"get_input_int\",\"history_advances_new_bar\",\"inputs_\",\"last_error\",\"last_error_\",\"on_source_bar\",\"override_\",\"pine_bar_index\",\"position_entry_price_\",\"prepare_script_run\",\"restore_script_state\",\"run\",\"script_bars_processed\",\"set_input\",\"set_magnifier_volume_weighted\",\"set_strategy_override\",\"set_trade_history_streamable\",\"signed_position_size\",\"snapshot_script_state\",\"strategy_entry\",\"strategy_exit\",\"stream_phase_\"],\"process_orders_on_close\":false,\"settings\":{\"close_entries_rule\":\"FIFO\",\"commission_type\":\"percent\",\"commission_value\":0.0,\"default_qty_type\":\"fixed\",\"default_qty_value\":1.0,\"initial_capital\":1000000.0,\"margin_long\":100.0,\"margin_short\":100.0,\"pyramiding\":1,\"slippage\":0},\"unmodeled\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_id_sites_api_version(void) { return 1u; }
    int strategy_id_sites_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"strategy\":{\"ids\":{\"freshPerBar\":0}},\"version\":1}", json, capacity, required);
        });
    }
#endif
#endif
    int strategy_reads_trade_history(void) {
        return 0;
    }
}
