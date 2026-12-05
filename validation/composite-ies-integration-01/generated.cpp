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
    ta::TR _ta_tr_1;
    pineforge::source::PineFixedRma _ta_rma_2;
    pineforge::source::PineFixedRma _ta_rma_3;
    pineforge::source::PineFixedRma _ta_rma_4;
    pineforge::source::PineFixedRma _ta_rma_5;
    pineforge::source::PineFixedAtr _ta_atr_6;
    std::vector<double> _precalc__ta_atr_6;
    pineforge::source::PineFixedSma _ta_sma_7;
    pineforge::source::PineEma _ta_ema_8;
    std::vector<double> _precalc__ta_ema_8;
    pineforge::source::PineEma _ta_ema_9;
    std::vector<double> _precalc__ta_ema_9;
    pineforge::source::PineEma _ta_ema_10;
    std::vector<double> _precalc__ta_ema_10;
    pineforge::source::PineFixedRsi _ta_rsi_11;
    std::vector<double> _precalc__ta_rsi_11;
    pineforge::source::PineEma _ta_ema_12;
    std::vector<double> _precalc__ta_ema_12;
    pineforge::source::PineEma _ta_ema_13;
    std::vector<double> _precalc__ta_ema_13;
    pineforge::source::PineEma _ta_ema_14;
    pineforge::source::PineEma _ta_ema_15;
    pineforge::source::PineEma _ta_ema_16;
    bool _use_precalc = false;
    Series<double> _s_high{5000};
    Series<double> _s_low{5000};
    int bars_since_trade;
    Series<double> macd_hist{5000};
    Series<double> press_s{5000};
    Series<double> rsi_v{5000};
    int i_adx_len = 0;
    double i_adx_trend = 0.0;
    int i_atr_len = 0;
    double i_vol_exp = 0.0;
    double i_vol_con = 0.0;
    int i_ma_fast = 0;
    int i_ma_slow = 0;
    int i_ma_trend = 0;
    double i_bias_thresh = 0.0;
    int i_rsi_len = 0;
    double i_rsi_bull = 0.0;
    double i_rsi_bear = 0.0;
    int i_macd_fast = 0;
    int i_macd_slow = 0;
    int i_macd_sig = 0;
    int i_press_len = 0;
    int i_press_smo = 0;
    int i_press_mom = 0;
    double i_press_thr = 0.0;
    int i_cooldown = 0;
    double adx_v = 0.0;
    double p_di_v = 0.0;
    double m_di_v = 0.0;
    double atr_v = 0.0;
    double atr_avg = 0.0;
    double vol_ratio = 0.0;
    int regime = 0;
    bool trending = false;
    bool di_bull = false;
    bool di_bear = false;
    double ma_fast = 0.0;
    double ma_slow = 0.0;
    double ma_trend = 0.0;
    bool stack_up = false;
    bool stack_dn = false;
    bool above_str = false;
    bool below_str = false;
    double bull_bias = 0.0;
    double bear_bias = 0.0;
    bool bias_bull = false;
    bool bias_bear = false;
    bool rsi_bull = false;
    bool rsi_bear = false;
    bool rsi_mom_up = false;
    bool rsi_mom_dn = false;
    double macd_line = 0.0;
    double macd_sig = 0.0;
    bool macd_bull = false;
    bool macd_bear = false;
    int mom_bull = 0;
    int mom_bear = 0;
    bool mom_bull_ok = false;
    bool mom_bear_ok = false;
    double bar_range = 0.0;
    double raw_press = 0.0;
    double press_r = 0.0;
    double press_mom = 0.0;
    bool press_bull = false;
    bool press_bear = false;
    int bull_total = 0;
    int bear_total = 0;
    bool cooldown_ok = false;
    bool long_entry = false;
    bool short_entry = false;
    bool _var_initialized = false;
    bool _ta_initialized_ = false;
    bool _inputs_initialized_ = false;

    struct _PFScriptState {
        decltype(GeneratedStrategy::_ta_tr_1) _pf_value_0;
        decltype(GeneratedStrategy::_ta_rma_2) _pf_value_1;
        decltype(GeneratedStrategy::_ta_rma_3) _pf_value_2;
        decltype(GeneratedStrategy::_ta_rma_4) _pf_value_3;
        decltype(GeneratedStrategy::_ta_rma_5) _pf_value_4;
        decltype(GeneratedStrategy::_ta_atr_6) _pf_value_5;
        decltype(GeneratedStrategy::_ta_sma_7) _pf_value_6;
        decltype(GeneratedStrategy::_ta_ema_8) _pf_value_7;
        decltype(GeneratedStrategy::_ta_ema_9) _pf_value_8;
        decltype(GeneratedStrategy::_ta_ema_10) _pf_value_9;
        decltype(GeneratedStrategy::_ta_rsi_11) _pf_value_10;
        decltype(GeneratedStrategy::_ta_ema_12) _pf_value_11;
        decltype(GeneratedStrategy::_ta_ema_13) _pf_value_12;
        decltype(GeneratedStrategy::_ta_ema_14) _pf_value_13;
        decltype(GeneratedStrategy::_ta_ema_15) _pf_value_14;
        decltype(GeneratedStrategy::_ta_ema_16) _pf_value_15;
        decltype(GeneratedStrategy::_s_high) _pf_value_16;
        decltype(GeneratedStrategy::_s_low) _pf_value_17;
        decltype(GeneratedStrategy::bars_since_trade) _pf_value_18;
        decltype(GeneratedStrategy::macd_hist) _pf_value_19;
        decltype(GeneratedStrategy::press_s) _pf_value_20;
        decltype(GeneratedStrategy::rsi_v) _pf_value_21;
        decltype(GeneratedStrategy::i_adx_len) _pf_value_22;
        decltype(GeneratedStrategy::i_adx_trend) _pf_value_23;
        decltype(GeneratedStrategy::i_atr_len) _pf_value_24;
        decltype(GeneratedStrategy::i_vol_exp) _pf_value_25;
        decltype(GeneratedStrategy::i_vol_con) _pf_value_26;
        decltype(GeneratedStrategy::i_ma_fast) _pf_value_27;
        decltype(GeneratedStrategy::i_ma_slow) _pf_value_28;
        decltype(GeneratedStrategy::i_ma_trend) _pf_value_29;
        decltype(GeneratedStrategy::i_bias_thresh) _pf_value_30;
        decltype(GeneratedStrategy::i_rsi_len) _pf_value_31;
        decltype(GeneratedStrategy::i_rsi_bull) _pf_value_32;
        decltype(GeneratedStrategy::i_rsi_bear) _pf_value_33;
        decltype(GeneratedStrategy::i_macd_fast) _pf_value_34;
        decltype(GeneratedStrategy::i_macd_slow) _pf_value_35;
        decltype(GeneratedStrategy::i_macd_sig) _pf_value_36;
        decltype(GeneratedStrategy::i_press_len) _pf_value_37;
        decltype(GeneratedStrategy::i_press_smo) _pf_value_38;
        decltype(GeneratedStrategy::i_press_mom) _pf_value_39;
        decltype(GeneratedStrategy::i_press_thr) _pf_value_40;
        decltype(GeneratedStrategy::i_cooldown) _pf_value_41;
        decltype(GeneratedStrategy::adx_v) _pf_value_42;
        decltype(GeneratedStrategy::p_di_v) _pf_value_43;
        decltype(GeneratedStrategy::m_di_v) _pf_value_44;
        decltype(GeneratedStrategy::atr_v) _pf_value_45;
        decltype(GeneratedStrategy::atr_avg) _pf_value_46;
        decltype(GeneratedStrategy::vol_ratio) _pf_value_47;
        decltype(GeneratedStrategy::regime) _pf_value_48;
        decltype(GeneratedStrategy::trending) _pf_value_49;
        decltype(GeneratedStrategy::di_bull) _pf_value_50;
        decltype(GeneratedStrategy::di_bear) _pf_value_51;
        decltype(GeneratedStrategy::ma_fast) _pf_value_52;
        decltype(GeneratedStrategy::ma_slow) _pf_value_53;
        decltype(GeneratedStrategy::ma_trend) _pf_value_54;
        decltype(GeneratedStrategy::stack_up) _pf_value_55;
        decltype(GeneratedStrategy::stack_dn) _pf_value_56;
        decltype(GeneratedStrategy::above_str) _pf_value_57;
        decltype(GeneratedStrategy::below_str) _pf_value_58;
        decltype(GeneratedStrategy::bull_bias) _pf_value_59;
        decltype(GeneratedStrategy::bear_bias) _pf_value_60;
        decltype(GeneratedStrategy::bias_bull) _pf_value_61;
        decltype(GeneratedStrategy::bias_bear) _pf_value_62;
        decltype(GeneratedStrategy::rsi_bull) _pf_value_63;
        decltype(GeneratedStrategy::rsi_bear) _pf_value_64;
        decltype(GeneratedStrategy::rsi_mom_up) _pf_value_65;
        decltype(GeneratedStrategy::rsi_mom_dn) _pf_value_66;
        decltype(GeneratedStrategy::macd_line) _pf_value_67;
        decltype(GeneratedStrategy::macd_sig) _pf_value_68;
        decltype(GeneratedStrategy::macd_bull) _pf_value_69;
        decltype(GeneratedStrategy::macd_bear) _pf_value_70;
        decltype(GeneratedStrategy::mom_bull) _pf_value_71;
        decltype(GeneratedStrategy::mom_bear) _pf_value_72;
        decltype(GeneratedStrategy::mom_bull_ok) _pf_value_73;
        decltype(GeneratedStrategy::mom_bear_ok) _pf_value_74;
        decltype(GeneratedStrategy::bar_range) _pf_value_75;
        decltype(GeneratedStrategy::raw_press) _pf_value_76;
        decltype(GeneratedStrategy::press_r) _pf_value_77;
        decltype(GeneratedStrategy::press_mom) _pf_value_78;
        decltype(GeneratedStrategy::press_bull) _pf_value_79;
        decltype(GeneratedStrategy::press_bear) _pf_value_80;
        decltype(GeneratedStrategy::bull_total) _pf_value_81;
        decltype(GeneratedStrategy::bear_total) _pf_value_82;
        decltype(GeneratedStrategy::cooldown_ok) _pf_value_83;
        decltype(GeneratedStrategy::long_entry) _pf_value_84;
        decltype(GeneratedStrategy::short_entry) _pf_value_85;
        decltype(GeneratedStrategy::_var_initialized) _pf_value_86;
        decltype(GeneratedStrategy::_ta_initialized_) _pf_value_87;
        decltype(GeneratedStrategy::_inputs_initialized_) _pf_value_88;
    };
    static_assert(std::is_copy_constructible_v<_PFScriptState>, "generated Pine state must be deep-copy constructible");
    static_assert(std::is_copy_assignable_v<_PFScriptState>, "generated Pine state must be deep-copy assignable");
    std::optional<_PFScriptState> _pf_script_state_checkpoint_;

    void snapshot_script_state() override {
        _pf_script_state_checkpoint_.emplace(_PFScriptState{
            _ta_tr_1,
            _ta_rma_2,
            _ta_rma_3,
            _ta_rma_4,
            _ta_rma_5,
            _ta_atr_6,
            _ta_sma_7,
            _ta_ema_8,
            _ta_ema_9,
            _ta_ema_10,
            _ta_rsi_11,
            _ta_ema_12,
            _ta_ema_13,
            _ta_ema_14,
            _ta_ema_15,
            _ta_ema_16,
            _s_high,
            _s_low,
            bars_since_trade,
            macd_hist,
            press_s,
            rsi_v,
            i_adx_len,
            i_adx_trend,
            i_atr_len,
            i_vol_exp,
            i_vol_con,
            i_ma_fast,
            i_ma_slow,
            i_ma_trend,
            i_bias_thresh,
            i_rsi_len,
            i_rsi_bull,
            i_rsi_bear,
            i_macd_fast,
            i_macd_slow,
            i_macd_sig,
            i_press_len,
            i_press_smo,
            i_press_mom,
            i_press_thr,
            i_cooldown,
            adx_v,
            p_di_v,
            m_di_v,
            atr_v,
            atr_avg,
            vol_ratio,
            regime,
            trending,
            di_bull,
            di_bear,
            ma_fast,
            ma_slow,
            ma_trend,
            stack_up,
            stack_dn,
            above_str,
            below_str,
            bull_bias,
            bear_bias,
            bias_bull,
            bias_bear,
            rsi_bull,
            rsi_bear,
            rsi_mom_up,
            rsi_mom_dn,
            macd_line,
            macd_sig,
            macd_bull,
            macd_bear,
            mom_bull,
            mom_bear,
            mom_bull_ok,
            mom_bear_ok,
            bar_range,
            raw_press,
            press_r,
            press_mom,
            press_bull,
            press_bear,
            bull_total,
            bear_total,
            cooldown_ok,
            long_entry,
            short_entry,
            _var_initialized,
            _ta_initialized_,
            _inputs_initialized_,
        });
    }

    void restore_script_state() override {
        if (!_pf_script_state_checkpoint_) return;
        this->_ta_tr_1 = _pf_script_state_checkpoint_->_pf_value_0;
        this->_ta_rma_2 = _pf_script_state_checkpoint_->_pf_value_1;
        this->_ta_rma_3 = _pf_script_state_checkpoint_->_pf_value_2;
        this->_ta_rma_4 = _pf_script_state_checkpoint_->_pf_value_3;
        this->_ta_rma_5 = _pf_script_state_checkpoint_->_pf_value_4;
        this->_ta_atr_6 = _pf_script_state_checkpoint_->_pf_value_5;
        this->_ta_sma_7 = _pf_script_state_checkpoint_->_pf_value_6;
        this->_ta_ema_8 = _pf_script_state_checkpoint_->_pf_value_7;
        this->_ta_ema_9 = _pf_script_state_checkpoint_->_pf_value_8;
        this->_ta_ema_10 = _pf_script_state_checkpoint_->_pf_value_9;
        this->_ta_rsi_11 = _pf_script_state_checkpoint_->_pf_value_10;
        this->_ta_ema_12 = _pf_script_state_checkpoint_->_pf_value_11;
        this->_ta_ema_13 = _pf_script_state_checkpoint_->_pf_value_12;
        this->_ta_ema_14 = _pf_script_state_checkpoint_->_pf_value_13;
        this->_ta_ema_15 = _pf_script_state_checkpoint_->_pf_value_14;
        this->_ta_ema_16 = _pf_script_state_checkpoint_->_pf_value_15;
        this->_s_high = _pf_script_state_checkpoint_->_pf_value_16;
        this->_s_low = _pf_script_state_checkpoint_->_pf_value_17;
        this->bars_since_trade = _pf_script_state_checkpoint_->_pf_value_18;
        this->macd_hist = _pf_script_state_checkpoint_->_pf_value_19;
        this->press_s = _pf_script_state_checkpoint_->_pf_value_20;
        this->rsi_v = _pf_script_state_checkpoint_->_pf_value_21;
        this->i_adx_len = _pf_script_state_checkpoint_->_pf_value_22;
        this->i_adx_trend = _pf_script_state_checkpoint_->_pf_value_23;
        this->i_atr_len = _pf_script_state_checkpoint_->_pf_value_24;
        this->i_vol_exp = _pf_script_state_checkpoint_->_pf_value_25;
        this->i_vol_con = _pf_script_state_checkpoint_->_pf_value_26;
        this->i_ma_fast = _pf_script_state_checkpoint_->_pf_value_27;
        this->i_ma_slow = _pf_script_state_checkpoint_->_pf_value_28;
        this->i_ma_trend = _pf_script_state_checkpoint_->_pf_value_29;
        this->i_bias_thresh = _pf_script_state_checkpoint_->_pf_value_30;
        this->i_rsi_len = _pf_script_state_checkpoint_->_pf_value_31;
        this->i_rsi_bull = _pf_script_state_checkpoint_->_pf_value_32;
        this->i_rsi_bear = _pf_script_state_checkpoint_->_pf_value_33;
        this->i_macd_fast = _pf_script_state_checkpoint_->_pf_value_34;
        this->i_macd_slow = _pf_script_state_checkpoint_->_pf_value_35;
        this->i_macd_sig = _pf_script_state_checkpoint_->_pf_value_36;
        this->i_press_len = _pf_script_state_checkpoint_->_pf_value_37;
        this->i_press_smo = _pf_script_state_checkpoint_->_pf_value_38;
        this->i_press_mom = _pf_script_state_checkpoint_->_pf_value_39;
        this->i_press_thr = _pf_script_state_checkpoint_->_pf_value_40;
        this->i_cooldown = _pf_script_state_checkpoint_->_pf_value_41;
        this->adx_v = _pf_script_state_checkpoint_->_pf_value_42;
        this->p_di_v = _pf_script_state_checkpoint_->_pf_value_43;
        this->m_di_v = _pf_script_state_checkpoint_->_pf_value_44;
        this->atr_v = _pf_script_state_checkpoint_->_pf_value_45;
        this->atr_avg = _pf_script_state_checkpoint_->_pf_value_46;
        this->vol_ratio = _pf_script_state_checkpoint_->_pf_value_47;
        this->regime = _pf_script_state_checkpoint_->_pf_value_48;
        this->trending = _pf_script_state_checkpoint_->_pf_value_49;
        this->di_bull = _pf_script_state_checkpoint_->_pf_value_50;
        this->di_bear = _pf_script_state_checkpoint_->_pf_value_51;
        this->ma_fast = _pf_script_state_checkpoint_->_pf_value_52;
        this->ma_slow = _pf_script_state_checkpoint_->_pf_value_53;
        this->ma_trend = _pf_script_state_checkpoint_->_pf_value_54;
        this->stack_up = _pf_script_state_checkpoint_->_pf_value_55;
        this->stack_dn = _pf_script_state_checkpoint_->_pf_value_56;
        this->above_str = _pf_script_state_checkpoint_->_pf_value_57;
        this->below_str = _pf_script_state_checkpoint_->_pf_value_58;
        this->bull_bias = _pf_script_state_checkpoint_->_pf_value_59;
        this->bear_bias = _pf_script_state_checkpoint_->_pf_value_60;
        this->bias_bull = _pf_script_state_checkpoint_->_pf_value_61;
        this->bias_bear = _pf_script_state_checkpoint_->_pf_value_62;
        this->rsi_bull = _pf_script_state_checkpoint_->_pf_value_63;
        this->rsi_bear = _pf_script_state_checkpoint_->_pf_value_64;
        this->rsi_mom_up = _pf_script_state_checkpoint_->_pf_value_65;
        this->rsi_mom_dn = _pf_script_state_checkpoint_->_pf_value_66;
        this->macd_line = _pf_script_state_checkpoint_->_pf_value_67;
        this->macd_sig = _pf_script_state_checkpoint_->_pf_value_68;
        this->macd_bull = _pf_script_state_checkpoint_->_pf_value_69;
        this->macd_bear = _pf_script_state_checkpoint_->_pf_value_70;
        this->mom_bull = _pf_script_state_checkpoint_->_pf_value_71;
        this->mom_bear = _pf_script_state_checkpoint_->_pf_value_72;
        this->mom_bull_ok = _pf_script_state_checkpoint_->_pf_value_73;
        this->mom_bear_ok = _pf_script_state_checkpoint_->_pf_value_74;
        this->bar_range = _pf_script_state_checkpoint_->_pf_value_75;
        this->raw_press = _pf_script_state_checkpoint_->_pf_value_76;
        this->press_r = _pf_script_state_checkpoint_->_pf_value_77;
        this->press_mom = _pf_script_state_checkpoint_->_pf_value_78;
        this->press_bull = _pf_script_state_checkpoint_->_pf_value_79;
        this->press_bear = _pf_script_state_checkpoint_->_pf_value_80;
        this->bull_total = _pf_script_state_checkpoint_->_pf_value_81;
        this->bear_total = _pf_script_state_checkpoint_->_pf_value_82;
        this->cooldown_ok = _pf_script_state_checkpoint_->_pf_value_83;
        this->long_entry = _pf_script_state_checkpoint_->_pf_value_84;
        this->short_entry = _pf_script_state_checkpoint_->_pf_value_85;
        this->_var_initialized = _pf_script_state_checkpoint_->_pf_value_86;
        this->_ta_initialized_ = _pf_script_state_checkpoint_->_pf_value_87;
        this->_inputs_initialized_ = _pf_script_state_checkpoint_->_pf_value_88;
    }

    void commit_script_state() override {
        snapshot_script_state();
    }

    explicit GeneratedStrategy() : _ta_tr_1(true), _ta_rma_2(14), _ta_rma_3(14), _ta_rma_4(14), _ta_rma_5(14), _ta_atr_6(14), _ta_sma_7(42), _ta_ema_8(21), _ta_ema_9(55), _ta_ema_10(200), _ta_rsi_11(14), _ta_ema_12(12), _ta_ema_13(26), _ta_ema_14(9), _ta_ema_15(14), _ta_ema_16(5), bars_since_trade(999) {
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
            {"ADX period", "int", ::pineforge::checked_settings::number(14), {}, 5, 30, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"ADX trend threshold", "float", ::pineforge::checked_settings::number(25), {}, 15, 40, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "float"},
            {"ATR period", "int", ::pineforge::checked_settings::number(14), {}, 5, 30, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Vol expansion", "float", ::pineforge::checked_settings::number(1.4), {}, 1.1, 2.0, 0.1, 32, true, {}, "float"},
            {"Vol contraction", "float", ::pineforge::checked_settings::number(0.6), {}, 0.3, 0.9, 0.1, 32, true, {}, "float"},
            {"Bias fast EMA", "int", ::pineforge::checked_settings::number(21), {}, 5, 50, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Bias slow EMA", "int", ::pineforge::checked_settings::number(55), {}, 20, 200, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Bias trend EMA", "int", ::pineforge::checked_settings::number(200), {}, 50, 500, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Bias score threshold", "float", ::pineforge::checked_settings::number(30), {}, 10, 70, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "float"},
            {"RSI period", "int", ::pineforge::checked_settings::number(14), {}, 5, 30, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"RSI bullish level", "float", ::pineforge::checked_settings::number(55), {}, 50, 70, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "float"},
            {"RSI bearish level", "float", ::pineforge::checked_settings::number(45), {}, 30, 50, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "float"},
            {"MACD fast", "int", ::pineforge::checked_settings::number(12), {}, 5, 20, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"MACD slow", "int", ::pineforge::checked_settings::number(26), {}, 15, 50, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"MACD signal", "int", ::pineforge::checked_settings::number(9), {}, 3, 15, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Pressure period", "int", ::pineforge::checked_settings::number(14), {}, 5, 50, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Pressure smoothing", "int", ::pineforge::checked_settings::number(5), {}, 1, 20, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Pressure momentum", "int", ::pineforge::checked_settings::number(10), {}, 3, 30, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
            {"Pressure mom thresh", "float", ::pineforge::checked_settings::number(0.05), {}, 0.01, 0.2, 0.01, 32, true, {}, "float"},
            {"Cooldown bars", "int", ::pineforge::checked_settings::number(8), {}, 0, 200, std::numeric_limits<double>::quiet_NaN(), 32, true, {}, "int"},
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
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[0], ::pineforge::checked_settings::number(get_input_int("ADX period", 14)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[1], ::pineforge::checked_settings::number(get_input_double("ADX trend threshold", 25)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[2], ::pineforge::checked_settings::number(get_input_int("ATR period", 14)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[3], ::pineforge::checked_settings::number(get_input_double("Vol expansion", 1.4)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[4], ::pineforge::checked_settings::number(get_input_double("Vol contraction", 0.6)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[5], ::pineforge::checked_settings::number(get_input_int("Bias fast EMA", 21)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[6], ::pineforge::checked_settings::number(get_input_int("Bias slow EMA", 55)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[7], ::pineforge::checked_settings::number(get_input_int("Bias trend EMA", 200)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[8], ::pineforge::checked_settings::number(get_input_double("Bias score threshold", 30)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[9], ::pineforge::checked_settings::number(get_input_int("RSI period", 14)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[10], ::pineforge::checked_settings::number(get_input_double("RSI bullish level", 55)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[11], ::pineforge::checked_settings::number(get_input_double("RSI bearish level", 45)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[12], ::pineforge::checked_settings::number(get_input_int("MACD fast", 12)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[13], ::pineforge::checked_settings::number(get_input_int("MACD slow", 26)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[14], ::pineforge::checked_settings::number(get_input_int("MACD signal", 9)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[15], ::pineforge::checked_settings::number(get_input_int("Pressure period", 14)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[16], ::pineforge::checked_settings::number(get_input_int("Pressure smoothing", 5)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[17], ::pineforge::checked_settings::number(get_input_int("Pressure momentum", 10)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[18], ::pineforge::checked_settings::number(get_input_double("Pressure mom thresh", 0.05)));
        _pf_document += ',';
        _pf_document += ::pineforge::checked_settings::describe(_pf_inputs[19], ::pineforge::checked_settings::number(get_input_int("Cooldown bars", 8)));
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
        this->_ta_tr_1 = decltype(this->_ta_tr_1)(true);
        this->_ta_rma_2 = decltype(this->_ta_rma_2)(14);
        this->_ta_rma_3 = decltype(this->_ta_rma_3)(14);
        this->_ta_rma_4 = decltype(this->_ta_rma_4)(14);
        this->_ta_rma_5 = decltype(this->_ta_rma_5)(14);
        this->_ta_atr_6 = decltype(this->_ta_atr_6)(14);
        this->_precalc__ta_atr_6 = decltype(this->_precalc__ta_atr_6){};
        this->_ta_sma_7 = decltype(this->_ta_sma_7)(42);
        this->_ta_ema_8 = decltype(this->_ta_ema_8)(21);
        this->_precalc__ta_ema_8 = decltype(this->_precalc__ta_ema_8){};
        this->_ta_ema_9 = decltype(this->_ta_ema_9)(55);
        this->_precalc__ta_ema_9 = decltype(this->_precalc__ta_ema_9){};
        this->_ta_ema_10 = decltype(this->_ta_ema_10)(200);
        this->_precalc__ta_ema_10 = decltype(this->_precalc__ta_ema_10){};
        this->_ta_rsi_11 = decltype(this->_ta_rsi_11)(14);
        this->_precalc__ta_rsi_11 = decltype(this->_precalc__ta_rsi_11){};
        this->_ta_ema_12 = decltype(this->_ta_ema_12)(12);
        this->_precalc__ta_ema_12 = decltype(this->_precalc__ta_ema_12){};
        this->_ta_ema_13 = decltype(this->_ta_ema_13)(26);
        this->_precalc__ta_ema_13 = decltype(this->_precalc__ta_ema_13){};
        this->_ta_ema_14 = decltype(this->_ta_ema_14)(9);
        this->_ta_ema_15 = decltype(this->_ta_ema_15)(14);
        this->_ta_ema_16 = decltype(this->_ta_ema_16)(5);
        this->_use_precalc = false;
        this->_s_high = decltype(this->_s_high){5000};
        this->_s_low = decltype(this->_s_low){5000};
        this->bars_since_trade = decltype(this->bars_since_trade)(999);
        this->macd_hist = decltype(this->macd_hist){5000};
        this->press_s = decltype(this->press_s){5000};
        this->rsi_v = decltype(this->rsi_v){5000};
        this->i_adx_len = 0;
        this->i_adx_trend = 0.0;
        this->i_atr_len = 0;
        this->i_vol_exp = 0.0;
        this->i_vol_con = 0.0;
        this->i_ma_fast = 0;
        this->i_ma_slow = 0;
        this->i_ma_trend = 0;
        this->i_bias_thresh = 0.0;
        this->i_rsi_len = 0;
        this->i_rsi_bull = 0.0;
        this->i_rsi_bear = 0.0;
        this->i_macd_fast = 0;
        this->i_macd_slow = 0;
        this->i_macd_sig = 0;
        this->i_press_len = 0;
        this->i_press_smo = 0;
        this->i_press_mom = 0;
        this->i_press_thr = 0.0;
        this->i_cooldown = 0;
        this->adx_v = 0.0;
        this->p_di_v = 0.0;
        this->m_di_v = 0.0;
        this->atr_v = 0.0;
        this->atr_avg = 0.0;
        this->vol_ratio = 0.0;
        this->regime = 0;
        this->trending = false;
        this->di_bull = false;
        this->di_bear = false;
        this->ma_fast = 0.0;
        this->ma_slow = 0.0;
        this->ma_trend = 0.0;
        this->stack_up = false;
        this->stack_dn = false;
        this->above_str = false;
        this->below_str = false;
        this->bull_bias = 0.0;
        this->bear_bias = 0.0;
        this->bias_bull = false;
        this->bias_bear = false;
        this->rsi_bull = false;
        this->rsi_bear = false;
        this->rsi_mom_up = false;
        this->rsi_mom_dn = false;
        this->macd_line = 0.0;
        this->macd_sig = 0.0;
        this->macd_bull = false;
        this->macd_bear = false;
        this->mom_bull = 0;
        this->mom_bear = 0;
        this->mom_bull_ok = false;
        this->mom_bear_ok = false;
        this->bar_range = 0.0;
        this->raw_press = 0.0;
        this->press_r = 0.0;
        this->press_mom = 0.0;
        this->press_bull = false;
        this->press_bear = false;
        this->bull_total = 0;
        this->bear_total = 0;
        this->cooldown_ok = false;
        this->long_entry = false;
        this->short_entry = false;
        this->_var_initialized = false;
        this->_ta_initialized_ = false;
        this->_inputs_initialized_ = false;
        if (allow_precalculation) precalculate(bars, n);
    }

    std::tuple<double, double, double> f_adx_chain_cs0(int len) {
        double tr_v = (history_advances_new_bar() ? _ta_tr_1.compute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()) : _ta_tr_1.recompute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()));
        double p_dm = ([&]() -> double { double _v0 = (double)((current_bar_.high - _s_high[1])); double _v1 = (double)(0); if (is_na(_v0) || is_na(_v1)) return na<double>(); double _out = _v0; _out = std::max(_out, _v1); return _out; }());
        double m_dm = ([&]() -> double { double _v0 = (double)((_s_low[1] - current_bar_.low)); double _v1 = (double)(0); if (is_na(_v0) || is_na(_v1)) return na<double>(); double _out = _v0; _out = std::max(_out, _v1); return _out; }());
        if (([&]{ auto _pna_l = (p_dm); auto _pna_r = (m_dm); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) {
            m_dm = 0;
        } else {
            p_dm = 0;
        }
        double s_tr = (history_advances_new_bar() ? _ta_rma_2.compute(tr_v) : _ta_rma_2.recompute(tr_v));
        double s_p = (history_advances_new_bar() ? _ta_rma_3.compute(p_dm) : _ta_rma_3.recompute(p_dm));
        double s_m = (history_advances_new_bar() ? _ta_rma_4.compute(m_dm) : _ta_rma_4.recompute(m_dm));
        double p_di_v = ((([&]{ auto _pna_l = (s_tr); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) ? (((double)((100 * s_p)) / (double)(s_tr))) : (0));
        double m_di_v = ((([&]{ auto _pna_l = (s_tr); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) ? (((double)((100 * s_m)) / (double)(s_tr))) : (0));
        double di_sum = (p_di_v + m_di_v);
        double dx_v = ((([&]{ auto _pna_l = (di_sum); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) ? (((double)((100 * std::abs((p_di_v - m_di_v)))) / (double)(di_sum))) : (0));
        double adx_v = (history_advances_new_bar() ? _ta_rma_5.compute(dx_v) : _ta_rma_5.recompute(dx_v));
        return std::make_tuple(adx_v, p_di_v, m_di_v);
    }

    void on_source_bar(const Bar& bar) override {
        if (history_advances_new_bar()) _s_high.push(current_bar_.high);
        else _s_high.update(current_bar_.high);
        if (history_advances_new_bar()) _s_low.push(current_bar_.low);
        else _s_low.update(current_bar_.low);
        if (!_inputs_initialized_) {
            i_adx_len = get_input_int("ADX period", 14);
            i_adx_trend = get_input_double("ADX trend threshold", 25);
            i_atr_len = get_input_int("ATR period", 14);
            i_vol_exp = get_input_double("Vol expansion", 1.4);
            i_vol_con = get_input_double("Vol contraction", 0.6);
            i_ma_fast = get_input_int("Bias fast EMA", 21);
            i_ma_slow = get_input_int("Bias slow EMA", 55);
            i_ma_trend = get_input_int("Bias trend EMA", 200);
            i_bias_thresh = get_input_double("Bias score threshold", 30);
            i_rsi_len = get_input_int("RSI period", 14);
            i_rsi_bull = get_input_double("RSI bullish level", 55);
            i_rsi_bear = get_input_double("RSI bearish level", 45);
            i_macd_fast = get_input_int("MACD fast", 12);
            i_macd_slow = get_input_int("MACD slow", 26);
            i_macd_sig = get_input_int("MACD signal", 9);
            i_press_len = get_input_int("Pressure period", 14);
            i_press_smo = get_input_int("Pressure smoothing", 5);
            i_press_mom = get_input_int("Pressure momentum", 10);
            i_press_thr = get_input_double("Pressure mom thresh", 0.05);
            i_cooldown = get_input_int("Cooldown bars", 8);
            _inputs_initialized_ = true;
        }
        if (!_var_initialized) {
            _var_initialized = true;
        } else {
        }
        if (!_ta_initialized_) {
            _ta_rma_2 = pineforge::source::PineFixedRma(get_input_int("ADX period", 14));
            _ta_rma_3 = pineforge::source::PineFixedRma(get_input_int("ADX period", 14));
            _ta_rma_4 = pineforge::source::PineFixedRma(get_input_int("ADX period", 14));
            _ta_rma_5 = pineforge::source::PineFixedRma(get_input_int("ADX period", 14));
            _ta_atr_6 = pineforge::source::PineFixedAtr(get_input_int("ATR period", 14));
            _ta_sma_7 = pineforge::source::PineFixedSma((get_input_int("ATR period", 14) * 3));
            _ta_ema_8 = pineforge::source::PineEma(get_input_int("Bias fast EMA", 21));
            _ta_ema_9 = pineforge::source::PineEma(get_input_int("Bias slow EMA", 55));
            _ta_ema_10 = pineforge::source::PineEma(get_input_int("Bias trend EMA", 200));
            _ta_rsi_11 = pineforge::source::PineFixedRsi(get_input_int("RSI period", 14));
            _ta_ema_12 = pineforge::source::PineEma(get_input_int("MACD fast", 12));
            _ta_ema_13 = pineforge::source::PineEma(get_input_int("MACD slow", 26));
            _ta_ema_14 = pineforge::source::PineEma(get_input_int("MACD signal", 9));
            _ta_ema_15 = pineforge::source::PineEma(get_input_int("Pressure period", 14));
            _ta_ema_16 = pineforge::source::PineEma(get_input_int("Pressure smoothing", 5));
            _ta_initialized_ = true;
        }
        auto _tuple_result_0 = f_adx_chain_cs0(i_adx_len);
        auto& [_tuple_result_0_elem_0, _tuple_result_0_elem_1, _tuple_result_0_elem_2] = _tuple_result_0;
        adx_v = _tuple_result_0_elem_0;
        p_di_v = _tuple_result_0_elem_1;
        m_di_v = _tuple_result_0_elem_2;
        atr_v = (history_advances_new_bar() ? _ta_atr_6.compute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()) : _ta_atr_6.recompute(current_bar_.high, current_bar_.low, current_bar_.close, prev_chart_close()));
        atr_avg = (history_advances_new_bar() ? _ta_sma_7.compute(atr_v) : _ta_sma_7.recompute(atr_v));
        vol_ratio = ((([&]{ auto _pna_l = (atr_avg); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) ? (((double)(atr_v) / (double)(atr_avg))) : (1.0));
        regime = 0;
        if ((([&]{ auto _pna_l = (vol_ratio); auto _pna_r = (i_vol_exp); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) || _pfc_eq); }()) && ([&]{ auto _pna_l = (adx_v); auto _pna_r = (i_adx_trend); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()))) {
            regime = 3;
        } else
        if (([&]{ auto _pna_l = (adx_v); auto _pna_r = (i_adx_trend); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) || _pfc_eq); }())) {
            regime = 1;
        } else
        if (([&]{ auto _pna_l = (vol_ratio); auto _pna_r = (i_vol_con); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) || _pfc_eq); }())) {
            regime = 2;
        }
        trending = ([&]{ auto _pna_l = (regime); auto _pna_r = (1); return !is_na(_pna_l) && !is_na(_pna_r) && (_pna_l == _pna_r); }());
        di_bull = ([&]{ auto _pna_l = (p_di_v); auto _pna_r = (m_di_v); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        di_bear = ([&]{ auto _pna_l = (m_di_v); auto _pna_r = (p_di_v); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        ma_fast = (history_advances_new_bar() ? _ta_ema_8.compute(current_bar_.close) : _ta_ema_8.recompute(current_bar_.close));
        ma_slow = (history_advances_new_bar() ? _ta_ema_9.compute(current_bar_.close) : _ta_ema_9.recompute(current_bar_.close));
        ma_trend = (history_advances_new_bar() ? _ta_ema_10.compute(current_bar_.close) : _ta_ema_10.recompute(current_bar_.close));
        stack_up = (([&]{ auto _pna_l = (ma_fast); auto _pna_r = (ma_slow); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (ma_slow); auto _pna_r = (ma_trend); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()));
        stack_dn = (([&]{ auto _pna_l = (ma_fast); auto _pna_r = (ma_slow); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (ma_slow); auto _pna_r = (ma_trend); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        above_str = (([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (ma_fast); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (ma_slow); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()));
        below_str = (([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (ma_fast); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (ma_slow); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        bull_bias = 0.0;
        if (stack_up) {
            bull_bias += 30;
        }
        if (above_str) {
            bull_bias += 20;
        }
        if (([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (ma_trend); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) {
            bull_bias += 20;
        }
        bear_bias = 0.0;
        if (stack_dn) {
            bear_bias += 30;
        }
        if (below_str) {
            bear_bias += 20;
        }
        if (([&]{ auto _pna_l = (current_bar_.close); auto _pna_r = (ma_trend); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }())) {
            bear_bias += 20;
        }
        bias_bull = ([&]{ auto _pna_l = (bull_bias); auto _pna_r = (i_bias_thresh); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) || _pfc_eq); }());
        bias_bear = ([&]{ auto _pna_l = (bear_bias); auto _pna_r = (i_bias_thresh); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) || _pfc_eq); }());
        if (history_advances_new_bar()) rsi_v.push((history_advances_new_bar() ? _ta_rsi_11.compute(current_bar_.close) : _ta_rsi_11.recompute(current_bar_.close)));
        else rsi_v.update((history_advances_new_bar() ? _ta_rsi_11.compute(current_bar_.close) : _ta_rsi_11.recompute(current_bar_.close)));
        rsi_bull = ([&]{ auto _pna_l = (rsi_v[0]); auto _pna_r = (i_rsi_bull); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        rsi_bear = ([&]{ auto _pna_l = (rsi_v[0]); auto _pna_r = (i_rsi_bear); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }());
        rsi_mom_up = ([&]{ auto _pna_l = (rsi_v[0]); auto _pna_r = (rsi_v[3]); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }());
        rsi_mom_dn = ([&]{ auto _pna_l = (rsi_v[0]); auto _pna_r = (rsi_v[3]); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }());
        macd_line = ((_use_precalc ? _precalc__ta_ema_12[bar_index_] : (history_advances_new_bar() ? _ta_ema_12.compute(current_bar_.close) : _ta_ema_12.recompute(current_bar_.close))) - (_use_precalc ? _precalc__ta_ema_13[bar_index_] : (history_advances_new_bar() ? _ta_ema_13.compute(current_bar_.close) : _ta_ema_13.recompute(current_bar_.close))));
        macd_sig = (history_advances_new_bar() ? _ta_ema_14.compute(macd_line) : _ta_ema_14.recompute(macd_line));
        if (history_advances_new_bar()) macd_hist.push((macd_line - macd_sig));
        else macd_hist.update((macd_line - macd_sig));
        macd_bull = (([&]{ auto _pna_l = (macd_hist[0]); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (macd_hist[0]); auto _pna_r = (macd_hist[1]); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()));
        macd_bear = (([&]{ auto _pna_l = (macd_hist[0]); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()) && ([&]{ auto _pna_l = (macd_hist[0]); auto _pna_r = (macd_hist[1]); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        mom_bull = 0;
        if (rsi_bull) {
            mom_bull = [&](){ auto _pf_v = (([&]() { auto _pna_l = (mom_bull); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (rsi_mom_up) {
            mom_bull = [&](){ auto _pf_v = (([&]() { auto _pna_l = (mom_bull); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (macd_bull) {
            mom_bull = [&](){ auto _pf_v = (([&]() { auto _pna_l = (mom_bull); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        mom_bear = 0;
        if (rsi_bear) {
            mom_bear = [&](){ auto _pf_v = (([&]() { auto _pna_l = (mom_bear); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (rsi_mom_dn) {
            mom_bear = [&](){ auto _pf_v = (([&]() { auto _pna_l = (mom_bear); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (macd_bear) {
            mom_bear = [&](){ auto _pf_v = (([&]() { auto _pna_l = (mom_bear); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        mom_bull_ok = ([&]{ auto _pna_l = (mom_bull); auto _pna_r = (2); return !is_na(_pna_l) && !is_na(_pna_r) && (_pna_l >= _pna_r); }());
        mom_bear_ok = ([&]{ auto _pna_l = (mom_bear); auto _pna_r = (2); return !is_na(_pna_l) && !is_na(_pna_r) && (_pna_l >= _pna_r); }());
        bar_range = (current_bar_.high - current_bar_.low);
        raw_press = ((([&]{ auto _pna_l = (bar_range); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) ? (((double)((current_bar_.close - current_bar_.low)) / (double)(bar_range))) : (0.5));
        press_r = (history_advances_new_bar() ? _ta_ema_15.compute(raw_press) : _ta_ema_15.recompute(raw_press));
        if (history_advances_new_bar()) press_s.push((history_advances_new_bar() ? _ta_ema_16.compute(press_r) : _ta_ema_16.recompute(press_r)));
        else press_s.update((history_advances_new_bar() ? _ta_ema_16.compute(press_r) : _ta_ema_16.recompute(press_r)));
        press_mom = (press_s[0] - press_s[([&](){ auto _pf_idx_v = (([&]() { auto _pf_idx_v = (i_press_mom); if constexpr (!std::is_same_v<std::decay_t<decltype(_pf_idx_v)>, bool>) { if (!is_na(_pf_idx_v) && (_pf_idx_v < 0 || _pf_idx_v > 10000)) pine_runtime_error(std::string("History reference at line 180: offset ") + std::to_string(_pf_idx_v) + ". The history offset must be a value between 0 and 10000."); } return _pf_idx_v; }())); using _pf_idx_t = std::decay_t<decltype(_pf_idx_v)>; if constexpr (std::is_same_v<_pf_idx_t, bool>) return (int)_pf_idx_v; else return is_na(_pf_idx_v) ? na<int>() : (int)_pf_idx_v; }())]);
        press_bull = (([&]{ auto _pna_l = (press_s[0]); auto _pna_r = ((0.5 + i_press_thr)); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()) || ([&]{ auto _pna_l = (press_mom); auto _pna_r = (i_press_thr); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }()));
        press_bear = (([&]{ auto _pna_l = (press_s[0]); auto _pna_r = ((0.5 - i_press_thr)); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()) || ([&]{ auto _pna_l = (press_mom); auto _pna_r = ((-i_press_thr)); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }()));
        bull_total = 0;
        if ((trending && di_bull)) {
            bull_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bull_total); auto _pna_r = (2); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (bias_bull) {
            bull_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bull_total); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (mom_bull_ok) {
            bull_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bull_total); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (press_bull) {
            bull_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bull_total); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        bear_total = 0;
        if ((trending && di_bear)) {
            bear_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bear_total); auto _pna_r = (2); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (bias_bear) {
            bear_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bear_total); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (mom_bear_ok) {
            bear_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bear_total); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        if (press_bear) {
            bear_total = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bear_total); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        }
        bars_since_trade = [&](){ auto _pf_v = (([&]() { auto _pna_l = (bars_since_trade); auto _pna_r = (1); using _pf_val_t = std::conditional_t<std::is_integral_v<decltype((_pna_l + _pna_r))>, int64_t, decltype((_pna_l + _pna_r))>; return ([](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_l) || [](auto _pf_v) { if constexpr (std::is_integral_v<decltype(_pf_v)> && !std::is_same_v<decltype(_pf_v), bool>) return is_na(_pf_v); else return false; }(_pna_r)) ? na<_pf_val_t>() : (static_cast<_pf_val_t>(_pna_l) + static_cast<_pf_val_t>(_pna_r)); }())); if constexpr (std::is_floating_point_v<decltype(_pf_v)>) return (_pf_v >= -2147483648.0 && _pf_v < 2147483648.0) ? (int)_pf_v : na<int>(); else return is_na(_pf_v) ? na<int>() : (int)_pf_v; }();
        cooldown_ok = ([&]{ auto _pna_l = (bars_since_trade); auto _pna_r = (i_cooldown); return !is_na(_pna_l) && !is_na(_pna_r) && (_pna_l >= _pna_r); }());
        long_entry = (((([&]{ auto _pna_l = (bull_total); auto _pna_r = (5); return !is_na(_pna_l) && !is_na(_pna_r) && (_pna_l >= _pna_r); }()) && trending) && cooldown_ok) && ([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) || _pfc_eq); }()));
        short_entry = (((([&]{ auto _pna_l = (bear_total); auto _pna_r = (5); return !is_na(_pna_l) && !is_na(_pna_r) && (_pna_l >= _pna_r); }()) && trending) && cooldown_ok) && ([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) || _pfc_eq); }()));
        if (long_entry) {
            if (([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l < _pfc_r) && !_pfc_eq); }())) {
                strategy_close(std::string("S"), std::string("flip"), na<double>(), na<double>(), false, 962072674327ULL);
            }
            strategy_entry(std::string("L"), true, na<double>(), na<double>(), na<double>(), std::string("composite long"));
            bars_since_trade = 0;
        }
        if (short_entry) {
            if (([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && ((_pfc_l > _pfc_r) && !_pfc_eq); }())) {
                strategy_close(std::string("L"), std::string("flip"), na<double>(), na<double>(), false, 987842478103ULL);
            }
            strategy_entry(std::string("S"), false, na<double>(), na<double>(), na<double>(), std::string("composite short"));
            bars_since_trade = 0;
        }
        if ((!(trending) && ([&]{ auto _pna_l = (signed_position_size()); auto _pna_r = (0); double _pfc_l = static_cast<double>(_pna_l); double _pfc_r = static_cast<double>(_pna_r); bool _pfc_eq = (_pfc_l == _pfc_r) || (std::isfinite(_pfc_l) && std::isfinite(_pfc_r) && std::fabs(_pfc_l - _pfc_r) <= 1e-10); return !is_na(_pna_l) && !is_na(_pna_r) && (!_pfc_eq); }()))) {
            strategy_close("", std::string("regime exit"), na<double>(), na<double>(), false);
        }
    }

    void precalculate(const Bar* bars, int n) {
        _use_precalc = false;
        if (n <= 0 || bars == nullptr) return;

        _precalc__ta_atr_6.resize(n);
        _precalc__ta_ema_8.resize(n);
        _precalc__ta_ema_9.resize(n);
        _precalc__ta_ema_10.resize(n);
        _precalc__ta_rsi_11.resize(n);
        _precalc__ta_ema_12.resize(n);
        _precalc__ta_ema_13.resize(n);

        _ta_atr_6 = pineforge::source::PineFixedAtr(get_input_int("ATR period", 14));
        _ta_ema_8 = pineforge::source::PineEma(get_input_int("Bias fast EMA", 21));
        _ta_ema_9 = pineforge::source::PineEma(get_input_int("Bias slow EMA", 55));
        _ta_ema_10 = pineforge::source::PineEma(get_input_int("Bias trend EMA", 200));
        _ta_rsi_11 = pineforge::source::PineFixedRsi(get_input_int("RSI period", 14));
        _ta_ema_12 = pineforge::source::PineEma(get_input_int("MACD fast", 12));
        _ta_ema_13 = pineforge::source::PineEma(get_input_int("MACD slow", 26));

        _s_high.clear();
        _s_low.clear();

        try {
            for (int i = 0; i < n; ++i) {
                _s_high.push(bars[i].high);
                _s_low.push(bars[i].low);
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
                _precalc__ta_atr_6[i] = _ta_atr_6.compute(bars[i].high, bars[i].low, bars[i].close, (i > 0 ? bars[i - 1].close : na<double>()));
                _precalc__ta_ema_8[i] = _ta_ema_8.compute(bars[i].close);
                _precalc__ta_ema_9[i] = _ta_ema_9.compute(bars[i].close);
                _precalc__ta_ema_10[i] = _ta_ema_10.compute(bars[i].close);
                _precalc__ta_rsi_11[i] = _ta_rsi_11.compute(bars[i].close);
                _precalc__ta_ema_12[i] = _ta_ema_12.compute(bars[i].close);
                _precalc__ta_ema_13[i] = _ta_ema_13.compute(bars[i].close);
            }
            _use_precalc = true;
        } catch (const std::exception& _pf_precalc_error) {
            const auto* _pf_precalc_failure =
                dynamic_cast<const pineforge::RunFailureInfo*>(&_pf_precalc_error);
            if (!_pf_precalc_failure ||
                _pf_precalc_failure->run_failure_code() !=
                    pineforge::RunFailureCode::pine_invalid_argument) throw;
            // The real bar path checks the length at the original call.
            _precalc__ta_atr_6.clear();
            _precalc__ta_ema_8.clear();
            _precalc__ta_ema_9.clear();
            _precalc__ta_ema_10.clear();
            _precalc__ta_rsi_11.clear();
            _precalc__ta_ema_12.clear();
            _precalc__ta_ema_13.clear();
        }

        _ta_atr_6 = pineforge::source::PineFixedAtr(get_input_int("ATR period", 14));
        _ta_ema_8 = pineforge::source::PineEma(get_input_int("Bias fast EMA", 21));
        _ta_ema_9 = pineforge::source::PineEma(get_input_int("Bias slow EMA", 55));
        _ta_ema_10 = pineforge::source::PineEma(get_input_int("Bias trend EMA", 200));
        _ta_rsi_11 = pineforge::source::PineFixedRsi(get_input_int("RSI period", 14));
        _ta_ema_12 = pineforge::source::PineEma(get_input_int("MACD fast", 12));
        _ta_ema_13 = pineforge::source::PineEma(get_input_int("MACD slow", 26));
        _s_high.clear();
        _s_low.clear();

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
            ::pineforge::checked_settings::receipt("{\"intrabar_persistence\":false,\"orders\":[\"strategy.close (unproven order shape)\",\"strategy.close_all (unproven order shape)\",\"strategy.entry (unproven order shape)\"],\"requests\":[],\"version\":1}", json, capacity, required);
        });
    }
    uint32_t strategy_order_shapes_api_version(void) { return 1u; }
    int strategy_order_shapes_receipt(void* s, char* json, size_t capacity, size_t* required, char* error, size_t error_capacity) {
        if (required) *required = 0;
        return ::pineforge::checked_settings::boundary(error, error_capacity, [&] {
            ::pineforge::checked_settings::require(s != nullptr, "null strategy");
            ::pineforge::checked_settings::receipt("{\"calls\":[{\"call\":\"close\",\"comment\":\"literal\",\"context\":\"straight\",\"id\":\"literal\",\"immediately\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":0,\"target\":\"short\"},{\"call\":\"entry\",\"comment\":\"literal\",\"context\":\"straight\",\"direction\":\"long\",\"id\":\"literal\",\"limit\":\"absent\",\"oca_name\":\"absent\",\"oca_type\":\"absent\",\"qty\":\"absent\",\"qty_type\":\"absent\",\"site\":1,\"stop\":\"absent\"},{\"call\":\"close\",\"comment\":\"literal\",\"context\":\"straight\",\"id\":\"literal\",\"immediately\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":2,\"target\":\"long\"},{\"call\":\"entry\",\"comment\":\"literal\",\"context\":\"straight\",\"direction\":\"short\",\"id\":\"literal\",\"limit\":\"absent\",\"oca_name\":\"absent\",\"oca_type\":\"absent\",\"qty\":\"absent\",\"qty_type\":\"absent\",\"site\":3,\"stop\":\"absent\"},{\"call\":\"close_all\",\"comment\":\"literal\",\"context\":\"straight\",\"immediately\":\"absent\",\"qty\":\"absent\",\"qty_percent\":\"absent\",\"site\":4}],\"entry_ids\":{\"long\":1,\"multi_site\":0,\"shared\":0,\"short\":1},\"host_reads\":[\"StreamPhase\",\"_src_close_\",\"_src_high_\",\"_src_hl2_\",\"_src_hlc3_\",\"_src_hlcc4_\",\"_src_low_\",\"_src_ohlc4_\",\"_src_open_\",\"_src_series_active_\",\"_src_volume_\",\"bar_index_\",\"commit_script_state\",\"config_\",\"configure_pine_strategy\",\"current_bar_\",\"fill_report\",\"get_input_double\",\"get_input_int\",\"history_advances_new_bar\",\"inputs_\",\"last_error\",\"last_error_\",\"on_source_bar\",\"override_\",\"prepare_script_run\",\"prev_chart_close\",\"restore_script_state\",\"run\",\"script_bars_processed\",\"set_input\",\"set_magnifier_volume_weighted\",\"set_strategy_override\",\"set_trade_history_streamable\",\"signed_position_size\",\"snapshot_script_state\",\"strategy_close\",\"strategy_entry\",\"stream_phase_\"],\"process_orders_on_close\":false,\"settings\":{\"close_entries_rule\":\"FIFO\",\"commission_type\":\"percent\",\"commission_value\":0.0,\"default_qty_type\":\"fixed\",\"default_qty_value\":1.0,\"initial_capital\":1000000.0,\"margin_long\":100.0,\"margin_short\":100.0,\"pyramiding\":1,\"slippage\":0},\"unmodeled\":[],\"version\":1}", json, capacity, required);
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
