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
    pineforge::source::PineEma _ta_ema_1;
    std::vector<double> _precalc__ta_ema_1;
    pineforge::source::PineEma _ta_ema_2;
    std::vector<double> _precalc__ta_ema_2;
    pineforge::source::PineEma _ta_ema_3;
    std::vector<double> _precalc__ta_ema_3;
    pineforge::source::PineEma _ta_ema_4;
    std::vector<double> _precalc__ta_ema_4;
    pineforge::source::PineEma _ta_ema_5;
    std::vector<double> _precalc__ta_ema_5;
    pineforge::source::PineEma _ta_ema_6;
    std::vector<double> _precalc__ta_ema_6;
    pineforge::source::PineEma _ta_ema_7;
    std::vector<double> _precalc__ta_ema_7;
    pineforge::source::PineEma _ta_ema_8;
    std::vector<double> _precalc__ta_ema_8;
    pineforge::source::PineFixedAtr _ta_atr_9;
    std::vector<double> _precalc__ta_atr_9;
    ta::Crossover _ta_crossover_10;
    ta::Crossunder _ta_crossunder_11;
    bool _use_precalc = false;
    int fiveFast = 0;
    int fiveSlow = 0;
    int fifteenFast = 0;
    int fifteenSlow = 0;
    int hourFast = 0;
    int hourSlow = 0;
    int fourHourFast = 0;
    int fourHourSlow = 0;
    int atrLength = 0;
    double maximumAtrLoss = 0.0;
    double fast5 = 0.0;
    double slow5 = 0.0;
    double fast15 = 0.0;
    double slow15 = 0.0;
    double fast60 = 0.0;
    double slow60 = 0.0;
    double fast240 = 0.0;
    double slow240 = 0.0;
    double fastLine = 0.0;
    double slowLine = 0.0;
    int selectedSlowLength = 0;
    double atrValue = 0.0;
    bool enterLong = false;
    bool trendEnded = false;
    bool riskExceeded = false;
    bool _ta_initialized_ = false;
    bool _inputs_initialized_ = false;

    struct _PFScriptState {
        decltype(GeneratedStrategy::_ta_ema_1) _pf_value_0;
        decltype(GeneratedStrategy::_ta_ema_2) _pf_value_1;
        decltype(GeneratedStrategy::_ta_ema_3) _pf_value_2;
        decltype(GeneratedStrategy::_ta_ema_4) _pf_value_3;
        decltype(GeneratedStrategy::_ta_ema_5) _pf_value_4;
        decltype(GeneratedStrategy::_ta_ema_6) _pf_value_5;
        decltype(GeneratedStrategy::_ta_ema_7) _pf_value_6;
        decltype(GeneratedStrategy::_ta_ema_8) _pf_value_7;
        decltype(GeneratedStrategy::_ta_atr_9) _pf_value_8;
        decltype(GeneratedStrategy::_ta_crossover_10) _pf_value_9;
        decltype(GeneratedStrategy::_ta_crossunder_11) _pf_value_10;
        decltype(GeneratedStrategy::fiveFast) _pf_value_11;
        decltype(GeneratedStrategy::fiveSlow) _pf_value_12;
        decltype(GeneratedStrategy::fifteenFast) _pf_value_13;
        decltype(GeneratedStrategy::fifteenSlow) _pf_value_14;
        decltype(GeneratedStrategy::hourFast) _pf_value_15;
        decltype(GeneratedStrategy::hourSlow) _pf_value_16;
        decltype(GeneratedStrategy::fourHourFast) _pf_value_17;
        decltype(GeneratedStrategy::fourHourSlow) _pf_value_18;
        decltype(GeneratedStrategy::atrLength) _pf_value_19;
        decltype(GeneratedStrategy::maximumAtrLoss) _pf_value_20;
        decltype(GeneratedStrategy::fast5) _pf_value_21;
        decltype(GeneratedStrategy::slow5) _pf_value_22;
        decltype(GeneratedStrategy::fast15) _pf_value_23;
        decltype(GeneratedStrategy::slow15) _pf_value_24;
        decltype(GeneratedStrategy::fast60) _pf_value_25;
        decltype(GeneratedStrategy::slow60) _pf_value_26;
        decltype(GeneratedStrategy::fast240) _pf_value_27;
        decltype(GeneratedStrategy::slow240) _pf_value_28;
        decltype(GeneratedStrategy::fastLine) _pf_value_29;
        decltype(GeneratedStrategy::slowLine) _pf_value_30;
        decltype(GeneratedStrategy::selectedSlowLength) _pf_value_31;
        decltype(GeneratedStrategy::atrValue) _pf_value_32;
        decltype(GeneratedStrategy::enterLong) _pf_value_33;
        decltype(GeneratedStrategy::trendEnded) _pf_value_34;
        decltype(GeneratedStrategy::riskExceeded) _pf_value_35;
        decltype(GeneratedStrategy::_ta_initialized_) _pf_value_36;
        decltype(GeneratedStrategy::_inputs_initialized_) _pf_value_37;
    };
    static_assert(std::is_copy_constructible_v<_PFScriptState>, "generated Pine state must be deep-copy constructible");
    static_assert(std::is_copy_assignable_v<_PFScriptState>, "generated Pine state must be deep-copy assignable");
    std::optional<_PFScriptState> _pf_script_state_checkpoint_;

    void snapshot_script_state() override {
        _pf_script_state_checkpoint_.emplace(_PFScriptState{
            _ta_ema_1,
            _ta_ema_2,
            _ta_ema_3,
            _ta_ema_4,
            _ta_ema_5,
            _ta_ema_6,
            _ta_ema_7,
            _ta_ema_8,
            _ta_atr_9,
            _ta_crossover_10,
            _ta_crossunder_11,
            fiveFast,
            fiveSlow,
            fifteenFast,
            fifteenSlow,
            hourFast,
            hourSlow,
            fourHourFast,
            fourHourSlow,
            atrLength,
            maximumAtrLoss,
            fast5,
            slow5,
            fast15,
            slow15,
            fast60,
            slow60,
            fast240,
            slow240,
            fastLine,
            slowLine,
            selectedSlowLength,
            atrValue,
            enterLong,
            trendEnded,
            riskExceeded,
            _ta_initialized_,
            _inputs_initialized_,
        });
    }

    void restore_script_state() override {
        if (!_pf_script_state_checkpoint_) return;
        this->_ta_ema_1 = _pf_script_state_checkpoint_->_pf_value_0;
        this->_ta_ema_2 = _pf_script_state_checkpoint_->_pf_value_1;
        this->_ta_ema_3 = _pf_script_state_checkpoint_->_pf_value_2;
        this->_ta_ema_4 = _pf_script_state_checkpoint_->_pf_value_3;
        this->_ta_ema_5 = _pf_script_state_checkpoint_->_pf_value_4;
        this->_ta_ema_6 = _pf_script_state_checkpoint_->_pf_value_5;
        this->_ta_ema_7 = _pf_script_state_checkpoint_->_pf_value_6;
        this->_ta_ema_8 = _pf_script_state_checkpoint_->_pf_value_7;
        this->_ta_atr_9 = _pf_script_state_checkpoint_->_pf_value_8;
        this->_ta_crossover_10 = _pf_script_state_checkpoint_->_pf_value_9;
        this->_ta_crossunder_11 = _pf_script_state_checkpoint_->_pf_value_10;
        this->fiveFast = _pf_script_state_checkpoint_->_pf_value_11;
        this->fiveSlow = _pf_script_state_checkpoint_->_pf_value_12;
        this->fifteenFast = _pf_script_state_checkpoint_->_pf_value_13;
        this->fifteenSlow = _pf_script_state_checkpoint_->_pf_value_14;
        this->hourFast = _pf_script_state_checkpoint_->_pf_value_15;
        this->hourSlow = _pf_script_state_checkpoint_->_pf_value_16;
        this->fourHourFast = _pf_script_state_checkpoint_->_pf_value_17;
        this->fourHourSlow = _pf_script_state_checkpoint_->_pf_value_18;
        this->atrLength = _pf_script_state_checkpoint_->_pf_value_19;
        this->maximumAtrLoss = _pf_script_state_checkpoint_->_pf_value_20;
        this->fast5 = _pf_script_state_checkpoint_->_pf_value_21;
        this->slow5 = _pf_script_state_checkpoint_->_pf_value_22;
        this->fast15 = _pf_script_state_checkpoint_->_pf_value_23;
        this->slow15 = _pf_script_state_checkpoint_->_pf_value_24;
        this->fast60 = _pf_script_state_checkpoint_->_pf_value_25;
        this->slow60 = _pf_script_state_checkpoint_->_pf_value_26;
        this->fast240 = _pf_script_state_checkpoint_->_pf_value_27;
        this->slow240 = _pf_script_state_checkpoint_->_pf_value_28;
        this->fastLine = _pf_script_state_checkpoint_->_pf_value_29;
        this->slowLine = _pf_script_state_checkpoint_->_pf_value_30;
        this->selectedSlowLength = _pf_script_state_checkpoint_->_pf_value_31;
        this->atrValue = _pf_script_state_checkpoint_->_pf_value_32;
        this->enterLong = _pf_script_state_checkpoint_->_pf_value_33;
        this->trendEnded = _pf_script_state_checkpoint_->_pf_value_34;
        this->riskExceeded = _pf_script_state_checkpoint_->_pf_value_35;
        this->_ta_initialized_ = _pf_script_state_checkpoint_->_pf_value_36;
        this->_inputs_initialized_ = _pf_script_state_checkpoint_->_pf_value_37;
    }

    void commit_script_state() override {
        snapshot_script_state();
    }

    explicit GeneratedStrategy() : _ta_ema_1(43), _ta_ema_2(96), _ta_ema_3(20), _ta_ema_4(44), _ta_ema_5(11), _ta_ema_6(24), _ta_ema_7(6), _ta_ema_8(14), _ta_atr_9(15) {
#if defined(PINEFORGE_HAS_EXPLICIT_PINE_EXECUTION_ADAPTER_V1)
        pineforge::source::PineStrategyHost::attach_pine_execution_adapter();
#elif defined(PINEFORGE_HAS_EXPLICIT_PINE_CAP_V1)
        pineforge::source::PineStrategyHost::enable_pine_intraday_cap();
#endif
        pineforge::source::PineStrategyConfig cfg{};
        cfg.initial_capital = 100000.0;
        cfg.default_qty_type = static_cast<int>(QtyType::FIXED);
        cfg.default_qty_value = 2.0;
        cfg.pyramiding = 0;
        cfg.commission_type = static_cast<int>(CommissionType::PERCENT);
        cfg.commission_value = 0.05;
        cfg.slippage = 1;
        cfg.margin_long = 100.0;
        cfg.margin_short = 100.0;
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
        cfg.initial_capital = 100000.0;
        cfg.default_qty_type = static_cast<int>(QtyType::FIXED);
        cfg.default_qty_value = 2.0;
        cfg.pyramiding = 0;
        cfg.commission_type = static_cast<int>(CommissionType::PERCENT);
        cfg.commission_value = 0.05;
        cfg.slippage = 1;
        cfg.margin_long = 100.0;
        cfg.margin_short = 100.0;
        return cfg;
    }
    std::vector<::pineforge::checked_settings::Setting> _pf_settings_inputs() const {
        return {
            {"5m Fast EMA", "int", ::pineforge::checked_settings::number(43), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"5m Slow EMA", "int", ::pineforge::checked_settings::number(96), {}, 5, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"15m Fast EMA", "int", ::pineforge::checked_settings::number(20), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"15m Slow EMA", "int", ::pineforge::checked_settings::number(44), {}, 5, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"60m Fast EMA", "int", ::pineforge::checked_settings::number(11), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"60m Slow EMA", "int", ::pineforge::checked_settings::number(24), {}, 5, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"240m Fast EMA", "int", ::pineforge::checked_settings::number(6), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"240m Slow EMA", "int", ::pineforge::checked_settings::number(14), {}, 5, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"ATR Length", "int", ::pineforge::checked_settings::number(15), {}, 2, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Maximum ATR Loss", "float", ::pineforge::checked_settings::number(2.4), {}, 0.5, std::numeric_limits<double>::quiet_NaN(), 0.1, 32, true, {}, "float"},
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
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[0], ::pineforge::checked_settings::number(get_input_int("5m Fast EMA", 43)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[1], ::pineforge::checked_settings::number(get_input_int("5m Slow EMA", 96)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[2], ::pineforge::checked_settings::number(get_input_int("15m Fast EMA", 20)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[3], ::pineforge::checked_settings::number(get_input_int("15m Slow EMA", 44)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[4], ::pineforge::checked_settings::number(get_input_int("60m Fast EMA", 11)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[5], ::pineforge::checked_settings::number(get_input_int("60m Slow EMA", 24)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[6], ::pineforge::checked_settings::number(get_input_int("240m Fast EMA", 6)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[7], ::pineforge::checked_settings::number(get_input_int("240m Slow EMA", 14)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[8], ::pineforge::checked_settings::number(get_input_int("ATR Length", 15)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[9], ::pineforge::checked_settings::number(get_input_double("Maximum ATR Loss", 2.4)));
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
        this->_ta_ema_1 = decltype(this->_ta_ema_1)(43);
        this->_precalc__ta_ema_1 = decltype(this->_precalc__ta_ema_1){};
        this->_ta_ema_2 = decltype(this->_ta_ema_2)(96);
        this->_precalc__ta_ema_2 = decltype(this->_precalc__ta_ema_2){};
        this->_ta_ema_3 = decltype(this->_ta_ema_3)(20);
        this->_precalc__ta_ema_3 = decltype(this->_precalc__ta_ema_3){};
        this->_ta_ema_4 = decltype(this->_ta_ema_4)(44);
        this->_precalc__ta_ema_4 = decltype(this->_precalc__ta_ema_4){};
        this->_ta_ema_5 = decltype(this->_ta_ema_5)(11);
        this->_precalc__ta_ema_5 = decltype(this->_precalc__ta_ema_5){};
        this->_ta_ema_6 = decltype(this->_ta_ema_6)(24);
        this->_precalc__ta_ema_6 = decltype(this->_precalc__ta_ema_6){};
        this->_ta_ema_7 = decltype(this->_ta_ema_7)(6);
        this->_precalc__ta_ema_7 = decltype(this->_precalc__ta_ema_7){};
        this->_ta_ema_8 = decltype(this->_ta_ema_8)(14);
        this->_precalc__ta_ema_8 = decltype(this->_precalc__ta_ema_8){};
        this->_ta_atr_9 = decltype(this->_ta_atr_9)(15);
        this->_precalc__ta_atr_9 = decltype(this->_precalc__ta_atr_9){};
        this->_ta_crossover_10 = decltype(this->_ta_crossover_10){};
        this->_ta_crossunder_11 = decltype(this->_ta_crossunder_11){};
        this->_use_precalc = false;
        this->fiveFast = 0;
        this->fiveSlow = 0;
        this->fifteenFast = 0;
        this->fifteenSlow = 0;
        this->hourFast = 0;
        this->hourSlow = 0;
        this->fourHourFast = 0;
        this->fourHourSlow = 0;
        this->atrLength = 0;
        this->maximumAtrLoss = 0.0;
        this->fast5 = 0.0;
        this->slow5 = 0.0;
        this->fast15 = 0.0;
        this->slow15 = 0.0;
        this->fast60 = 0.0;
        this->slow60 = 0.0;
        this->fast240 = 0.0;
        this->slow240 = 0.0;
        this->fastLine = 0.0;
        this->slowLine = 0.0;
        this->selectedSlowLength = 0;
        this->atrValue = 0.0;
        this->enterLong = false;
        this->trendEnded = false;
        this->riskExceeded = false;
        this->_ta_initialized_ = false;
        this->_inputs_initialized_ = false;
        if (allow_precalculation) precalculate(bars, n);
    }

    void on_source_bar(const Bar& bar) override {
        if (!_inputs_initialized_) {
            fiveFast = get_input_int("5m Fast EMA", 43);
            fiveSlow = get_input_int("5m Slow EMA", 96);
            fifteenFast = get_input_int("15m Fast EMA", 20);
            fifteenSlow = get_input_int("15m Slow EMA", 44);
            hourFast = get_input_int("60m Fast EMA", 11);
            hourSlow = get_input_int("60m Slow EMA", 24);
            fourHourFast = get_input_int("240m Fast EMA", 6);
            fourHourSlow = get_input_int("240m Slow EMA", 14);
            atrLength = get_input_int("ATR Length", 15);
            maximumAtrLoss = get_input_double("Maximum ATR Loss", 2.4);
            _inputs_initialized_ = true;
        }
        if (!_ta_initialized_) {
            _ta_ema_1 = pineforge::source::PineEma(get_input_int("5m Fast EMA", 43));
            _ta_ema_2 = pineforge::source::PineEma(get_input_int("5m Slow EMA", 96));
            _ta_ema_3 = pineforge::source::PineEma(get_input_int("15m Fast EMA", 20));
            _ta_ema_4 = pineforge::source::PineEma(get_input_int("15m Slow EMA", 44));
            _ta_ema_5 = pineforge::source::PineEma(get_input_int("60m Fast EMA", 11));
            _ta_ema_6 = pineforge::source::PineEma(get_input_int("60m Slow EMA", 24));
            _ta_ema_7 = pineforge::source::PineEma(get_input_int("240m Fast EMA", 6));
            _ta_ema_8 = pineforge::source::PineEma(get_input_int("240m Slow EMA", 14));
            _ta_atr_9 = pineforge::source::PineFixedAtr(get_input_int("ATR Length", 15));
            _ta_initialized_ = true;
        }
        fast5 = (history_advances_new_bar() ? _ta_ema_1.compute(current_bar_.close) : _ta_ema_1.recompute(current_bar_.close));
        slow5 = (history_advances_new_bar() ? _ta_ema_2.compute(current_bar_.close) : _ta_ema_2.recompute(current_bar_.close));
        fast15 = (history_advances_new_bar() ? _ta_ema_3.compute(current_bar_.close) : _ta_ema_3.recompute(current_bar_.close));
        slow15 = (history_advances_new_bar() ? _ta_ema_4.compute(current_bar_.close) : _ta_ema_4.recompute(current_bar_.close));
        fast60 = (history_advances_new_bar() ? _ta_ema_5.compute(current_bar_.close) : _ta_ema_5.recompute(current_bar_.close));
        slow60 = (history_advances_new_bar() ? _ta_ema_6.compute(current_bar_.close) : _ta_ema_6.recompute(current_bar_.close));
        fast240 = (history_advances_new_bar() ? _ta_ema_7.compute(current_bar_.close) : _ta_ema_7.recompute(current_bar_.close));
        slow240 = (history_advances_new_bar() ? _ta_ema_8.compute(current_bar_.close) : _ta_ema_8.recompute(current_bar_.close));
        auto __switch_val_0 = main_period();
        if (__switch_val_0 == std::string("5")) {
            fastLine = fast5;
        }
        else if (__switch_val_0 == std::string("15")) {
            fastLine = fast15;
        }
        else if (__switch_val_0 == std::string("60")) {
            fastLine = fast60;
        }
        else if (__switch_val_0 == std::string("240")) {
            fastLine = fast240;
        }
        else {
            fastLine = fast15;
        }
        auto __switch_val_1 = main_period();
        if (__switch_val_1 == std::string("5")) {
            slowLine = slow5;
        }
        else if (__switch_val_1 == std::string("15")) {
            slowLine = slow15;
        }
        else if (__switch_val_1 == std::string("60")) {
            slowLine = slow60;
        }
        else if (__switch_val_1 == std::string("240")) {
            slowLine = slow240;
        }
        else {
            slowLine = slow15;
        }
        auto __switch_val_2 = main_period();
        if (__switch_val_2 == std::string("5")) {
            selectedSlowLength = fiveSlow;
        }
        else if (__switch_val_2 == std::string("15")) {
            selectedSlowLength = fifteenSlow;
        }
        else if (__switch_val_2 == std::string("60")) {
            selectedSlowLength = hourSlow;
        }
        else if (__switch_val_2 == std::string("240")) {
            selectedSlowLength = fourHourSlow;
        }
        else {
            selectedSlowLength = fifteenSlow;
        }
        atrValue = (history_advances_new_bar() ? _ta_atr_9.compute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()) : _ta_atr_9.recompute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()));
        enterLong = (history_advances_new_bar() ? _ta_crossover_10.compute(fastLine, slowLine) : _ta_crossover_10.recompute(fastLine, slowLine));
        trendEnded = (history_advances_new_bar() ? _ta_crossunder_11.compute(fastLine, slowLine) : _ta_crossunder_11.recompute(fastLine, slowLine));
        riskExceeded = (([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (((signed_position_size() == 0.0 ? na<double>() : position_entry_price_) - (atrValue * maximumAtrLoss))); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        if ((([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && (_pfc_eq); }()) && [&](){ auto _pf_bool_v = (enterLong); using _pf_bool_t = std::decay_t<decltype(_pf_bool_v)>; if constexpr (std::is_same_v<_pf_bool_t, bool>) { return _pf_bool_v; } else if constexpr (std::is_floating_point_v<_pf_bool_t> || std::is_integral_v<_pf_bool_t>) { return is_na(_pf_bool_v) ? false : (_pf_bool_v != 0); } else { return static_cast<bool>(_pf_bool_v); } }())) {
            strategy_entry(std::string("Dial Long"), true, na<double>(), na<double>(), na<double>(), "");
        } else
        if ((([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&](){ auto _pf_bool_v = (trendEnded); using _pf_bool_t = std::decay_t<decltype(_pf_bool_v)>; if constexpr (std::is_same_v<_pf_bool_t, bool>) { return _pf_bool_v; } else if constexpr (std::is_floating_point_v<_pf_bool_t> || std::is_integral_v<_pf_bool_t>) { return is_na(_pf_bool_v) ? false : (_pf_bool_v != 0); } else { return static_cast<bool>(_pf_bool_v); } }() || riskExceeded))) {
            strategy_close(std::string("Dial Long"), ((riskExceeded) ? (std::string("ATR risk")) : (std::string("Period trend"))), na<double>(), na<double>(), false, 257698037779ULL);
        }
    }

    void precalculate(const Bar* bars, int n) {
        _use_precalc = false;
        if (n <= 0 || bars == nullptr) return;

        _precalc__ta_ema_1.resize(n);
        _precalc__ta_ema_2.resize(n);
        _precalc__ta_ema_3.resize(n);
        _precalc__ta_ema_4.resize(n);
        _precalc__ta_ema_5.resize(n);
        _precalc__ta_ema_6.resize(n);
        _precalc__ta_ema_7.resize(n);
        _precalc__ta_ema_8.resize(n);
        _precalc__ta_atr_9.resize(n);

        _ta_ema_1 = pineforge::source::PineEma(get_input_int("5m Fast EMA", 43));
        _ta_ema_2 = pineforge::source::PineEma(get_input_int("5m Slow EMA", 96));
        _ta_ema_3 = pineforge::source::PineEma(get_input_int("15m Fast EMA", 20));
        _ta_ema_4 = pineforge::source::PineEma(get_input_int("15m Slow EMA", 44));
        _ta_ema_5 = pineforge::source::PineEma(get_input_int("60m Fast EMA", 11));
        _ta_ema_6 = pineforge::source::PineEma(get_input_int("60m Slow EMA", 24));
        _ta_ema_7 = pineforge::source::PineEma(get_input_int("240m Fast EMA", 6));
        _ta_ema_8 = pineforge::source::PineEma(get_input_int("240m Slow EMA", 14));
        _ta_atr_9 = pineforge::source::PineFixedAtr(get_input_int("ATR Length", 15));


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
                _precalc__ta_ema_1[i] = _ta_ema_1.compute(bars[i].close);
                _precalc__ta_ema_2[i] = _ta_ema_2.compute(bars[i].close);
                _precalc__ta_ema_3[i] = _ta_ema_3.compute(bars[i].close);
                _precalc__ta_ema_4[i] = _ta_ema_4.compute(bars[i].close);
                _precalc__ta_ema_5[i] = _ta_ema_5.compute(bars[i].close);
                _precalc__ta_ema_6[i] = _ta_ema_6.compute(bars[i].close);
                _precalc__ta_ema_7[i] = _ta_ema_7.compute(bars[i].close);
                _precalc__ta_ema_8[i] = _ta_ema_8.compute(bars[i].close);
                _precalc__ta_atr_9[i] = _ta_atr_9.compute(bars[i].high, bars[i].low, bars[i].close, (i > 0 ? bars[i - 1].close : na<double>()));
            }
            _use_precalc = true;
        } catch (const std::exception& _pf_precalc_error) {
            const auto* _pf_precalc_failure =
                dynamic_cast<const pineforge::RunFailureInfo*>(&_pf_precalc_error);
            if (!_pf_precalc_failure ||
                _pf_precalc_failure->run_failure_code() !=
                    pineforge::RunFailureCode::pine_invalid_argument) throw;
            // The real bar path checks the length at the original call.
            _precalc__ta_ema_1.clear();
            _precalc__ta_ema_2.clear();
            _precalc__ta_ema_3.clear();
            _precalc__ta_ema_4.clear();
            _precalc__ta_ema_5.clear();
            _precalc__ta_ema_6.clear();
            _precalc__ta_ema_7.clear();
            _precalc__ta_ema_8.clear();
            _precalc__ta_atr_9.clear();
        }

        _ta_ema_1 = pineforge::source::PineEma(get_input_int("5m Fast EMA", 43));
        _ta_ema_2 = pineforge::source::PineEma(get_input_int("5m Slow EMA", 96));
        _ta_ema_3 = pineforge::source::PineEma(get_input_int("15m Fast EMA", 20));
        _ta_ema_4 = pineforge::source::PineEma(get_input_int("15m Slow EMA", 44));
        _ta_ema_5 = pineforge::source::PineEma(get_input_int("60m Fast EMA", 11));
        _ta_ema_6 = pineforge::source::PineEma(get_input_int("60m Slow EMA", 24));
        _ta_ema_7 = pineforge::source::PineEma(get_input_int("240m Fast EMA", 6));
        _ta_ema_8 = pineforge::source::PineEma(get_input_int("240m Slow EMA", 14));
        _ta_atr_9 = pineforge::source::PineFixedAtr(get_input_int("ATR Length", 15));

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
            ::pineforge::checked_settings::receipt("{\"intrabar_persistence\":false,\"orders\":[\"entry:market\",\"strategy.close (unproven order shape)\"],\"requests\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_order_shapes_api_version(void) { return 1u; }
    int strategy_order_shapes_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"calls\":[{\"call\":\"entry\",\"comment\":\"absent\",\"context\":\"straight\",\"direction\":\"long\",\"id\":\"literal\",\"limit\":\"absent\",\"oca_name\":\"absent\",\"oca_type\":\"absent\",\"qty\":\"absent\",\"qty_type\":\"absent\",\"site\":0,\"stop\":\"absent\"},{\"call\":\"close\",\"comment\":\"dynamic\",\"context\":\"straight\",\"id\":\"literal\",\"immediately\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":1,\"target\":\"long\"}],\"entry_ids\":{\"long\":1,\"multi_site\":0,\"shared\":0,\"short\":0},\"host_reads\":[\"StreamPhase\",\"_src_close_\",\"_src_high_\",\"_src_hl2_\",\"_src_hlc3_\",\"_src_hlcc4_\",\"_src_low_\",\"_src_ohlc4_\",\"_src_open_\",\"_src_series_active_\",\"_src_volume_\",\"commit_script_state\",\"config_\",\"configure_pine_strategy\",\"current_bar_\",\"fill_report\",\"get_input_double\",\"get_input_int\",\"history_advances_new_bar\",\"inputs_\",\"last_error\",\"last_error_\",\"main_period\",\"on_source_bar\",\"override_\",\"position_entry_price_\",\"prepare_script_run\",\"prev_chart_close\",\"restore_script_state\",\"run\",\"script_bars_processed\",\"set_input\",\"set_magnifier_volume_weighted\",\"set_strategy_override\",\"set_trade_history_streamable\",\"signed_position_size\",\"snapshot_script_state\",\"strategy_close\",\"strategy_entry\",\"stream_phase_\"],\"process_orders_on_close\":false,\"settings\":{\"close_entries_rule\":\"FIFO\",\"commission_type\":\"percent\",\"commission_value\":0.05,\"default_qty_type\":\"fixed\",\"default_qty_value\":2.0,\"initial_capital\":100000.0,\"margin_long\":100.0,\"margin_short\":100.0,\"pyramiding\":0,\"slippage\":1},\"unmodeled\":[],\"version\":1}", json, capacity, required);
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
