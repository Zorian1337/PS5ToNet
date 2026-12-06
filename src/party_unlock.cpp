#include "party_unlock.hpp"
#include "log.hpp"
#include "caves_embed.hpp"

#include <array>
#include <cstring>
#include <optional>
#include <span>
#include <vector>

#ifdef __PROSPERO__
#include <ps5/kernel.h>
#include <ps5/mdbg.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#endif

namespace uv {

namespace {

constexpr PartyOffsets kOffsets1320{
    .fw_version = 0x1320,
    .pd_join_request_start = 0x2163b0,
    .pd_on_csus_resp = 0x216710,
    .pd_get_user_ctx = 0x21a0b0,
    .pd_token_job_run = 0x212bd0,
    .pd_discord_join = 0x9290,
    .csus_by_ptr = false,
    .sh_on_np_state_changed = 0xf7b0,
    .sh_is_signin = 0x15a80,
    .sh_check_availability = 0x7410,
    .sh_get_availability_info = 0x12940,
    .sh_get_account_link_status = 0xfd50,
    .sh_get_csus_status = 0x101e0,
    .sh_get_discord_access_token = 0xab40,
};

constexpr PartyOffsets kOffsets1360{
    .fw_version = 0x1360,
    .pd_join_request_start = 0x2163b0,
    .pd_on_csus_resp = 0x216a80,
    .pd_get_user_ctx = 0x21a0b0,
    .pd_token_job_run = 0x212bd0,
    .pd_discord_join = 0x9290,
    .csus_by_ptr = true,
    .sh_on_np_state_changed = 0xf7b0,
    .sh_is_signin = 0x15a80,
    .sh_check_availability = 0x7410,
    .sh_get_availability_info = 0x12940,
    .sh_get_account_link_status = 0xfd50,
    .sh_get_csus_status = 0x101e0,
    .sh_get_discord_access_token = 0xab40,
};

std::optional<PartyOffsets> select_offsets(uint32_t fw) {
    if (fw >= 0x1360) {
        return kOffsets1360;
    }
    if (fw >= 0x1320) {
        return kOffsets1320;
    }
    return kOffsets1320;
}

#ifdef __PROSPERO__
int32_t find_pid_by_name(const char* name) {
    int mib[3] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC};
    size_t len = 0;
    if (sysctl(mib, 3, nullptr, &len, nullptr, 0) != 0 || len == 0) {
        return -1;
    }
    std::vector<uint8_t> buf(len);
    if (sysctl(mib, 3, buf.data(), &len, nullptr, 0) != 0) {
        return -1;
    }
    size_t off = 0;
    while (off + sizeof(struct kinfo_proc) <= len) {
        const auto* kp = reinterpret_cast<const struct kinfo_proc*>(buf.data() + off);
        if (kp->ki_structsize == 0) {
            break;
        }
        if (std::strstr(kp->ki_comm, name) != nullptr) {
            return kp->ki_pid;
        }
        off += static_cast<size_t>(kp->ki_structsize);
    }
    return -1;
}

uint64_t find_module_base(int32_t pid, const char* mod_name) {
    uint32_t handle = 0;
    if (kernel_dynlib_handle(pid, mod_name, &handle) == 0) {
        return static_cast<uint64_t>(kernel_dynlib_mapbase_addr(pid, handle));
    }
    return 0;
}

bool write_detour(int32_t pid, uint64_t target_addr, uint64_t hook_addr) {
    uint8_t orig[16]{};
    if (mdbg_copyout(pid, static_cast<intptr_t>(target_addr), orig, sizeof(orig)) == 0) {
        log_printf("probe: target=0x%llx prologue=%02x %02x %02x %02x %02x %02x %02x %02x\n",
                   static_cast<unsigned long long>(target_addr),
                   orig[0], orig[1], orig[2], orig[3], orig[4], orig[5], orig[6], orig[7]);
    }
    // movabs rax, hook_addr; jmp rax (12 bytes)
    std::array<uint8_t, 12> patch{
        0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,
        0xff, 0xe0
    };
    std::memcpy(&patch[2], &hook_addr, sizeof(hook_addr));
    kernel_mprotect(pid, static_cast<intptr_t>(target_addr), patch.size(), 0x7 /* RWX */);
    return mdbg_copyin(pid, patch.data(), static_cast<intptr_t>(target_addr), patch.size()) == 0;
}

bool install_trampoline_detour(int32_t pid, uint64_t target_addr, uint64_t hook_addr,
                               uint64_t tramp_addr, uint64_t ctx_tramp_field_addr) {
    // Note: assumes first 12 bytes of target_addr are instruction-boundary aligned
    // (standard PS5/Clang prologues: push rbp; mov rbp, rsp; push r15; push r14; ...).
    uint8_t tramp[24]{};
    if (mdbg_copyout(pid, static_cast<intptr_t>(target_addr), tramp, 12) != 0) {
        return false;
    }
    uint64_t resume_addr = target_addr + 12;
    tramp[12] = 0x48;
    tramp[13] = 0xb8;
    std::memcpy(&tramp[14], &resume_addr, sizeof(resume_addr));
    tramp[22] = 0xff;
    tramp[23] = 0xe0;

    if (mdbg_copyin(pid, tramp, static_cast<intptr_t>(tramp_addr), sizeof(tramp)) != 0) {
        return false;
    }
    if (mdbg_copyin(pid, &tramp_addr, static_cast<intptr_t>(ctx_tramp_field_addr), sizeof(tramp_addr)) != 0) {
        return false;
    }
    return write_detour(pid, target_addr, hook_addr);
}

uint64_t find_safe_cave_addr(int32_t pid, uint64_t mod_base, size_t needed) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, pid};
    size_t len = 0;
    if (sysctl(mib, 4, nullptr, &len, nullptr, 0) != 0 || len == 0) {
        return mod_base + 0x1000;
    }
    std::vector<uint8_t> buf(len);
    if (sysctl(mib, 4, buf.data(), &len, nullptr, 0) != 0) {
        return mod_base + 0x1000;
    }
    size_t off = 0;
    while (off + sizeof(struct kinfo_vmentry) <= len) {
        const auto* vme = reinterpret_cast<const struct kinfo_vmentry*>(buf.data() + off);
        if (vme->kve_structsize == 0) {
            break;
        }
        if (vme->kve_start <= mod_base && mod_base < vme->kve_end) {
            uint64_t seg_size = vme->kve_end - vme->kve_start;
            if (seg_size >= needed + 0x1000) {
                uint64_t cand = vme->kve_end - 0x1000;
                log_printf("probe: vmmap seg [0x%llx..0x%llx] -> cave=0x%llx\n",
                           static_cast<unsigned long long>(vme->kve_start),
                           static_cast<unsigned long long>(vme->kve_end),
                           static_cast<unsigned long long>(cand));
                return cand;
            }
        }
        off += static_cast<size_t>(vme->kve_structsize);
    }
    return mod_base + 0x1000;
}

uint64_t inject_cave(int32_t pid, uint64_t fallback_base, std::span<const uint8_t> cave_bin) {
    if (fallback_base == 0) {
        return 0;
    }
    uint64_t addr = find_safe_cave_addr(pid, fallback_base, cave_bin.size());
    kernel_mprotect(pid, static_cast<intptr_t>(addr), cave_bin.size() + 0x100, 0x7 /* RWX */);
    if (mdbg_copyin(pid, cave_bin.data(), static_cast<intptr_t>(addr), cave_bin.size()) != 0) {
        return 0;
    }
    return addr;
}

void probe_shellcore() {
    int32_t sc_pid = find_pid_by_name("SceShellCore");
    if (sc_pid < 0) {
        log_printf("probe_shellcore: SceShellCore not found\n");
        return;
    }
    log_printf("probe_shellcore: SceShellCore pid=%d\n", sc_pid);
    const char* mods[] = {
        "eboot.bin",
        "libSceNpWebApi2.sprx",
        "libSceNpParty.sprx",
        "libSceNpManager.sprx",
    };
    for (const char* m : mods) {
        uint64_t base = find_module_base(sc_pid, m);
        if (base != 0) {
            log_printf("probe_shellcore: %s base=0x%llx\n", m, static_cast<unsigned long long>(base));
        }
    }
}
#endif

} // namespace

bool PartyUnlock::init() {
#ifdef __PROSPERO__
    uint32_t fw = kernel_get_fw_version() >> 16;
    auto offsets = select_offsets(fw);
    if (!offsets) {
        log_printf("ERROR: party_unlock: unsupported firmware 0x%x\n", fw);
        return false;
    }

    log_printf("party_unlock: detected FW 0x%x, using offsets 0x%x\n", fw, offsets->fw_version);
    probe_shellcore();

    party_daemon_pid_ = find_pid_by_name("ScePartyDaemon");
    if (party_daemon_pid_ < 0) {
        log_printf("ERROR: party_unlock: ScePartyDaemon not found\n");
        return false;
    }

    uint64_t pd_base = find_module_base(party_daemon_pid_, "eboot.bin");
    if (pd_base == 0) {
        log_printf("ERROR: party_unlock: ScePartyDaemon eboot.bin base not found\n");
        return false;
    }

    party_cave_addr_ = inject_cave(party_daemon_pid_, pd_base, caves::k_party_cave_bin);
    if (party_cave_addr_ == 0) {
        log_printf("ERROR: party_unlock: failed to inject party_cave\n");
        return false;
    }

    // Populate party_ctx fields at party_cave_addr_
    uint64_t magic = 0x3130445056504455ULL; // "UDPVPD01"
    uint64_t fn_csus = pd_base + offsets->pd_on_csus_resp;
    uint32_t csus_ptr = offsets->csus_by_ptr ? 1u : 0u;
    const char token[] = "ps5_udpvoice";
    const char token_type[] = "Bearer";
    mdbg_copyin(party_daemon_pid_, &magic, party_cave_addr_ + 0x00, sizeof(magic));
    mdbg_copyin(party_daemon_pid_, &pd_base, party_cave_addr_ + 0x08, sizeof(pd_base));
    mdbg_copyin(party_daemon_pid_, &fn_csus, party_cave_addr_ + 0x10, sizeof(fn_csus));
    mdbg_copyin(party_daemon_pid_, &csus_ptr, party_cave_addr_ + 0x4c, sizeof(csus_ptr));
    mdbg_copyin(party_daemon_pid_, token, party_cave_addr_ + 0x50, sizeof(token));
    mdbg_copyin(party_daemon_pid_, token_type, party_cave_addr_ + 0x150, sizeof(token_type));

    // Detour ScePartyDaemon hooks
    write_detour(party_daemon_pid_, pd_base + offsets->pd_join_request_start,
                 party_cave_addr_ + caves::PD_SYM_HOOK_JOIN_START);
    install_trampoline_detour(party_daemon_pid_, pd_base + offsets->pd_get_user_ctx,
                              party_cave_addr_ + caves::PD_SYM_HOOK_GET_USER_CTX,
                              party_cave_addr_ + caves::k_party_cave_bin.size(),
                              party_cave_addr_ + 0x28);
    write_detour(party_daemon_pid_, pd_base + offsets->pd_token_job_run,
                 party_cave_addr_ + caves::PD_SYM_HOOK_TOKEN_JOB_RUN);
    write_detour(party_daemon_pid_, pd_base + offsets->pd_discord_join,
                 party_cave_addr_ + caves::PD_SYM_HOOK_DISCORD_JOIN);

    log_printf("party_unlock: ScePartyDaemon (pid=%d) hooked at cave 0x%llx\n",
               party_daemon_pid_, static_cast<unsigned long long>(party_cave_addr_));

    int32_t sh_pid = find_pid_by_name("SceShellUI");
    shell_ui_pid_ = sh_pid;
    if (sh_pid >= 0) {
        uint64_t da_base = find_module_base(sh_pid, "Sce.Vsh.DiscordAccessor.dll.sprx");
        if (da_base != 0) {
            uint64_t sh_cave = inject_cave(sh_pid, da_base, caves::k_shellui_cave_bin);
            if (sh_cave != 0) {
                shellui_cave_addr_ = sh_cave;
                uint64_t sh_magic = 0x3130485356504455ULL; // "UDPVSH01"
                uint32_t csus_dword = offsets->csus_by_ptr ? 1u : 0u;
                mdbg_copyin(sh_pid, &sh_magic, sh_cave + 0x00, sizeof(sh_magic));
                mdbg_copyin(sh_pid, &da_base, sh_cave + 0x08, sizeof(da_base));
                mdbg_copyin(sh_pid, &csus_dword, sh_cave + 0x68, sizeof(csus_dword));
                mdbg_copyin(sh_pid, token, sh_cave + 0x70, sizeof(token));
                mdbg_copyin(sh_pid, token_type, sh_cave + 0x170, sizeof(token_type));
                write_detour(sh_pid, da_base + offsets->sh_is_signin,
                             sh_cave + caves::SH_SYM_HOOK_IS_SIGNIN);
                write_detour(sh_pid, da_base + offsets->sh_check_availability,
                             sh_cave + caves::SH_SYM_HOOK_CHECK_AVAIL);
                install_trampoline_detour(sh_pid, da_base + offsets->sh_get_availability_info,
                                          sh_cave + caves::SH_SYM_HOOK_GET_AVAIL,
                                          sh_cave + caves::k_shellui_cave_bin.size(),
                                          sh_cave + 0x28);
                write_detour(sh_pid, da_base + offsets->sh_get_account_link_status,
                             sh_cave + caves::SH_SYM_HOOK_KEEP_ALIVE);
                write_detour(sh_pid, da_base + offsets->sh_get_csus_status,
                             sh_cave + caves::SH_SYM_HOOK_KEEP_ALIVE);
                write_detour(sh_pid, da_base + offsets->sh_get_discord_access_token,
                             sh_cave + caves::SH_SYM_HOOK_GET_TOKEN);
                log_printf("party_unlock: SceShellUI (pid=%d) hooked at cave 0x%llx\n",
                           sh_pid, static_cast<unsigned long long>(sh_cave));
            }
        }
    }

    initialized_ = true;
    return true;
#else
    log_info("party_unlock: non-PS5 host build, stubbed");
    initialized_ = true;
    return true;
#endif
}

bool PartyUnlock::poll_party_joined() {
    if (!initialized_ || party_daemon_pid_ < 0 || party_cave_addr_ == 0) {
        return false;
    }
#ifdef __PROSPERO__
    uint32_t joined = 0;
    if (mdbg_copyout(party_daemon_pid_, party_cave_addr_ + 0x178, &joined, sizeof(joined)) == 0) {
        return joined != 0;
    }
#endif
    return false;
}

void PartyUnlock::clear_party_joined() {
    if (!initialized_ || party_daemon_pid_ < 0 || party_cave_addr_ == 0) {
        return;
    }
#ifdef __PROSPERO__
    uint32_t zero = 0;
    mdbg_copyin(party_daemon_pid_, &zero, party_cave_addr_ + 0x178, sizeof(zero));
#endif
}

void PartyUnlock::log_counters_if_changed() {
    if (!initialized_) {
        return;
    }
#ifdef __PROSPERO__
    if (party_daemon_pid_ >= 0 && party_cave_addr_ != 0) {
        uint64_t cnt_join_start = 0;
        uint64_t cnt_get_user_ctx = 0;
        uint64_t cnt_token_job = 0;
        uint64_t cnt_party_join = 0;
        const bool read_join = mdbg_copyout(party_daemon_pid_, static_cast<intptr_t>(party_cave_addr_ + 0x30), &cnt_join_start, sizeof(cnt_join_start)) == 0;
        const bool read_user = mdbg_copyout(party_daemon_pid_, static_cast<intptr_t>(party_cave_addr_ + 0x38), &cnt_get_user_ctx, sizeof(cnt_get_user_ctx)) == 0;
        const bool read_token = mdbg_copyout(party_daemon_pid_, static_cast<intptr_t>(party_cave_addr_ + 0x40), &cnt_token_job, sizeof(cnt_token_job)) == 0;
        const bool read_party = mdbg_copyout(party_daemon_pid_, static_cast<intptr_t>(party_cave_addr_ + 0x170), &cnt_party_join, sizeof(cnt_party_join)) == 0;
        if (read_join && read_user && read_token && read_party &&
            (cnt_join_start != last_cnt_join_start_ ||
             cnt_get_user_ctx != last_cnt_get_user_ctx_ ||
             cnt_token_job != last_cnt_token_job_ ||
             cnt_party_join != last_cnt_party_join_)) {
            last_cnt_join_start_ = cnt_join_start;
            last_cnt_get_user_ctx_ = cnt_get_user_ctx;
            last_cnt_token_job_ = cnt_token_job;
            last_cnt_party_join_ = cnt_party_join;
            log_printf("probe.party: join_start=%llu user_context=%llu token_job=%llu discord_join=%llu\n",
                       static_cast<unsigned long long>(cnt_join_start),
                       static_cast<unsigned long long>(cnt_get_user_ctx),
                       static_cast<unsigned long long>(cnt_token_job),
                       static_cast<unsigned long long>(cnt_party_join));
        }
    }

    if (shell_ui_pid_ >= 0 && shellui_cave_addr_ != 0) {
        uint64_t cnt_is_signin = 0;
        uint64_t cnt_check_avail = 0;
        uint64_t cnt_get_avail = 0;
        uint64_t cnt_get_token = 0;
        const bool read_signin = mdbg_copyout(shell_ui_pid_, static_cast<intptr_t>(shellui_cave_addr_ + 0x48), &cnt_is_signin, sizeof(cnt_is_signin)) == 0;
        const bool read_check = mdbg_copyout(shell_ui_pid_, static_cast<intptr_t>(shellui_cave_addr_ + 0x50), &cnt_check_avail, sizeof(cnt_check_avail)) == 0;
        const bool read_avail = mdbg_copyout(shell_ui_pid_, static_cast<intptr_t>(shellui_cave_addr_ + 0x58), &cnt_get_avail, sizeof(cnt_get_avail)) == 0;
        const bool read_token = mdbg_copyout(shell_ui_pid_, static_cast<intptr_t>(shellui_cave_addr_ + 0x60), &cnt_get_token, sizeof(cnt_get_token)) == 0;
        if (read_signin && read_check && read_avail && read_token &&
            (cnt_is_signin != last_cnt_is_signin_ ||
             cnt_check_avail != last_cnt_check_avail_ ||
             cnt_get_avail != last_cnt_get_avail_ ||
             cnt_get_token != last_cnt_get_token_)) {
            last_cnt_is_signin_ = cnt_is_signin;
            last_cnt_check_avail_ = cnt_check_avail;
            last_cnt_get_avail_ = cnt_get_avail;
            last_cnt_get_token_ = cnt_get_token;
            log_printf("probe.shellui: signin=%llu check_availability=%llu get_availability=%llu get_token=%llu\n",
                       static_cast<unsigned long long>(cnt_is_signin),
                       static_cast<unsigned long long>(cnt_check_avail),
                       static_cast<unsigned long long>(cnt_get_avail),
                       static_cast<unsigned long long>(cnt_get_token));
        }
    }
#endif
}

} // namespace uv
