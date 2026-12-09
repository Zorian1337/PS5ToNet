#pragma once

#include <cstdint>

namespace uv {

struct PartyOffsets {
    uint32_t fw_version; // e.g., 0x1320 for 13.20, 0x1360 for 13.60
    uint64_t pd_join_request_start;
    uint64_t pd_on_csus_resp;
    uint64_t pd_get_user_ctx;
    uint64_t pd_token_job_run;
    uint64_t pd_discord_join;
    uint64_t pd_canary_ptr;
    bool csus_by_ptr;

    uint64_t sh_on_np_state_changed;
    uint64_t sh_is_signin;
    uint64_t sh_check_availability;
    uint64_t sh_get_availability_info;
    uint64_t sh_get_account_link_status;
    uint64_t sh_get_csus_status;
    uint64_t sh_get_discord_access_token;
    uint64_t da_avail_flag;

    // Context helpers the caves call at runtime (must be populated or a hook
    // dereferences a null function pointer).
    uint64_t pd_str_assign_heap;
    uint64_t pd_get_cur_sec;
    uint64_t mono_domain_get;
    uint64_t mono_string_new;
    uint64_t mono_gc_wbarrier;
};

// Read-only firmware offset probe (PS5TONET_PROBE_ONLY builds only).
//
// Resolves each module base and dumps every candidate offset's bytes without
// calling kernel_mprotect, writing detours, or injecting caves. Returns true
// only when every candidate resolved and every expected prologue matched.
#ifdef PS5TONET_PROBE_ONLY
bool run_offset_probe();
#endif

class PartyUnlock {
public:
    PartyUnlock() = default;
    ~PartyUnlock() = default;

    bool init();
    bool poll_party_joined();
    void clear_party_joined();
    void log_counters_if_changed();

private:
    bool initialized_ = false;
    int32_t party_daemon_pid_ = -1;
    uint64_t party_cave_addr_ = 0;
    int32_t shell_ui_pid_ = -1;
    uint64_t shellui_cave_addr_ = 0;
    uint64_t last_cnt_join_start_ = 0;
    uint64_t last_cnt_get_user_ctx_ = 0;
    uint64_t last_cnt_token_job_ = 0;
    uint64_t last_cnt_party_join_ = 0;
    uint64_t last_cnt_is_signin_ = 0;
    uint64_t last_cnt_check_avail_ = 0;
    uint64_t last_cnt_get_avail_ = 0;
    uint64_t last_cnt_get_token_ = 0;
};

} // namespace uv
