#include "party_unlock.hpp"
#include "log.hpp"

// The probe build resolves offsets and reads prologues only; it never injects a
// cave, so the embedded cave images are compiled out entirely.
#ifndef PS5TONET_PROBE_ONLY
#include "caves_embed.hpp"
#endif

#include <array>
#include <cstdio>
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

// ---------------------------------------------------------------------------
// Firmware offset tables.
//
// Only firmware versions with an explicit, evidence-backed table are listed.
// `select_offsets()` matches the detected version exactly and returns nothing
// otherwise; there is no "nearest version" fallback. A console on an unlisted
// firmware therefore installs no hooks at all instead of patching 13.60 code
// with 13.20 addresses.
//
// All values below are taken from the per-firmware profiles in the reference
// payload ps5-discord-ng (FW_PROFILES, "13.20"/"13.60"), which also supplies
// the expected prologue bytes used by verify_prologue(). They are NOT yet
// verified by this project on a live console.
// ---------------------------------------------------------------------------

constexpr PartyOffsets kOffsets1320{
    .fw_version = 0x1320,
    .pd_join_request_start = 0x2163b0,
    .pd_on_csus_resp = 0x216710,
    .pd_get_user_ctx = 0x21a0b0,
    .pd_token_job_run = 0x212bd0,
    .pd_discord_join = 0x9290,
    .pd_canary_ptr = 0xb62798,
    .csus_by_ptr = false,
    .sh_on_np_state_changed = 0xf7b0,
    .sh_is_signin = 0x15a80,
    .sh_check_availability = 0x7410,
    .sh_get_availability_info = 0x12940,
    .sh_get_account_link_status = 0xfd50,
    .sh_get_csus_status = 0x101e0,
    .sh_get_discord_access_token = 0xab40,
    .da_avail_flag = 0x118c13,
    .pd_str_assign_heap = 0x2220,
    .pd_get_cur_sec = 0x20ea30,
    .mono_domain_get = 0x46520,
    .mono_string_new = 0x1f000,
    .mono_gc_wbarrier = 0xced0,
};

constexpr PartyOffsets kOffsets1360{
    .fw_version = 0x1360,
    .pd_join_request_start = 0x216720,
    .pd_on_csus_resp = 0x216a80,
    .pd_get_user_ctx = 0x21a3a0,
    .pd_token_job_run = 0x212f20,
    .pd_discord_join = 0x9290,
    .pd_canary_ptr = 0xb62798,
    .csus_by_ptr = true,
    .sh_on_np_state_changed = 0xfa40,
    .sh_is_signin = 0x15de0,
    .sh_check_availability = 0x7660,
    .sh_get_availability_info = 0x12c10,
    .sh_get_account_link_status = 0xffe0,
    .sh_get_csus_status = 0x10470,
    .sh_get_discord_access_token = 0xadd0,
    .da_avail_flag = 0x118c19,
    .pd_str_assign_heap = 0x2220,
    .pd_get_cur_sec = 0x20ebb0,
    .mono_domain_get = 0x46520,
    .mono_string_new = 0x1f000,
    .mono_gc_wbarrier = 0xced0,
};

std::optional<PartyOffsets> select_offsets(uint32_t fw) {
    if (fw == kOffsets1360.fw_version) {
        return kOffsets1360;
    }
    if (fw == kOffsets1320.fw_version) {
        return kOffsets1320;
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// Expected function prologues.
//
// Each entry is the exact byte prefix of the target function on that firmware.
// The prefix must cover the whole instruction(s) replaced by the detour so the
// trampoline can resume on an instruction boundary. A patch is only applied
// after these bytes are read back and compared.
// ---------------------------------------------------------------------------

struct HookPrologue {
    const uint8_t* bytes;
    size_t len;
};

constexpr uint8_t kProJoinStart[14] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x83,
                                       0x7f, 0x18, 0x00, 0x74, 0x14, 0x48, 0x8d};
constexpr uint8_t kProTokenJob[14] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41,
                                      0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec};
constexpr uint8_t kProUserCtx1320[18] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56,
                                         0x53, 0x48, 0x83, 0xec, 0x20, 0x4c,
                                         0x8b, 0x35, 0xd6, 0x86, 0x94, 0x00};
constexpr uint8_t kProUserCtx1360[18] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56,
                                         0x53, 0x48, 0x83, 0xec, 0x20, 0x4c,
                                         0x8b, 0x35, 0xe6, 0x83, 0x94, 0x00};
constexpr uint8_t kProIsSignin[14] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41,
                                      0x56, 0x53, 0x48, 0x83, 0xec, 0x28, 0x4c};
constexpr uint8_t kProCheckAvail[14] = {0x55, 0x48, 0x89, 0xe5, 0x53, 0x48,
                                        0x83, 0xec, 0x68, 0x48, 0x89, 0x7d,
                                        0xe8, 0x48};
constexpr uint8_t kProGetAvail1320[20] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53,
                                          0x80, 0x3d, 0xc5, 0x62, 0x10, 0x00, 0x00,
                                          0x49, 0x89, 0xf6, 0x48, 0x89, 0xfb};
constexpr uint8_t kProGetAvail1360[20] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53,
                                          0x80, 0x3d, 0xfb, 0x5f, 0x10, 0x00, 0x00,
                                          0x49, 0x89, 0xf6, 0x48, 0x89, 0xfb};
constexpr uint8_t kProGetToken[14] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41,
                                      0x56, 0x53, 0x48, 0x83, 0xec, 0x28, 0x4c};
constexpr uint8_t kProLinkStatus[14] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53,
                                        0x48, 0x83, 0xec, 0x70, 0x4c, 0x8b, 0x35};
constexpr uint8_t kProCsus1320[15] = {0x55, 0x48, 0x89, 0xe5, 0x48, 0x83, 0xec,
                                      0x40, 0x80, 0x3d, 0x10, 0x8a, 0x10, 0x00,
                                      0x00};
constexpr uint8_t kProCsus1360[15] = {0x55, 0x48, 0x89, 0xe5, 0x48, 0x83, 0xec,
                                      0x40, 0x80, 0x3d, 0x85, 0x87, 0x10, 0x00,
                                      0x00};

struct PartyPrologues {
    HookPrologue join_start;
    HookPrologue get_user_ctx;
    HookPrologue token_job;
    HookPrologue is_signin;
    HookPrologue check_availability;
    HookPrologue get_availability_info;
    HookPrologue account_link_status;
    HookPrologue csus_status;
    HookPrologue discord_access_token;
};

constexpr PartyPrologues kPrologues1320{
    .join_start = {kProJoinStart, sizeof(kProJoinStart)},
    .get_user_ctx = {kProUserCtx1320, sizeof(kProUserCtx1320)},
    .token_job = {kProTokenJob, sizeof(kProTokenJob)},
    .is_signin = {kProIsSignin, sizeof(kProIsSignin)},
    .check_availability = {kProCheckAvail, sizeof(kProCheckAvail)},
    .get_availability_info = {kProGetAvail1320, sizeof(kProGetAvail1320)},
    .account_link_status = {kProLinkStatus, sizeof(kProLinkStatus)},
    .csus_status = {kProCsus1320, sizeof(kProCsus1320)},
    .discord_access_token = {kProGetToken, sizeof(kProGetToken)},
};

constexpr PartyPrologues kPrologues1360{
    .join_start = {kProJoinStart, sizeof(kProJoinStart)},
    .get_user_ctx = {kProUserCtx1360, sizeof(kProUserCtx1360)},
    .token_job = {kProTokenJob, sizeof(kProTokenJob)},
    .is_signin = {kProIsSignin, sizeof(kProIsSignin)},
    .check_availability = {kProCheckAvail, sizeof(kProCheckAvail)},
    .get_availability_info = {kProGetAvail1360, sizeof(kProGetAvail1360)},
    .account_link_status = {kProLinkStatus, sizeof(kProLinkStatus)},
    .csus_status = {kProCsus1360, sizeof(kProCsus1360)},
    .discord_access_token = {kProGetToken, sizeof(kProGetToken)},
};

std::optional<PartyPrologues> select_prologues(uint32_t fw) {
    if (fw == kOffsets1360.fw_version) {
        return kPrologues1360;
    }
    if (fw == kOffsets1320.fw_version) {
        return kPrologues1320;
    }
    return std::nullopt;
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

// The remaining helpers write to, or change the protection of, another
// process. PS5TONET_PROBE_ONLY excludes them from the translation unit so a
// probe binary cannot mutate a target even by mistake.
#ifndef PS5TONET_PROBE_ONLY

// Change the protection of every page touched by [addr, addr+len). Returns
// false (after logging the raw kernel status) so the caller can abort instead
// of writing to a page whose protection was never actually changed.
bool protect_range(int32_t pid, uint64_t addr, size_t len, int prot, const char* what) {
    const uint64_t page = addr & ~static_cast<uint64_t>(0xfff);
    const size_t span = static_cast<size_t>(addr - page) + len;
    const int rc = kernel_mprotect(pid, static_cast<intptr_t>(page), span, prot);
    if (rc != 0) {
        log_printf("ERROR: party_unlock: mprotect(%s) 0x%llx len=0x%zx prot=%d rc=%d\n",
                   what, static_cast<unsigned long long>(page), span, prot, rc);
        return false;
    }
    return true;
}

bool write_u32(int32_t pid, uint64_t addr, uint32_t value, const char* what) {
    if (mdbg_copyin(pid, &value, static_cast<intptr_t>(addr), sizeof(value)) != 0) {
        log_printf("ERROR: party_unlock: cave init write %s @0x%llx failed\n", what,
                   static_cast<unsigned long long>(addr));
        return false;
    }
    return true;
}

bool write_u64(int32_t pid, uint64_t addr, uint64_t value, const char* what) {
    if (mdbg_copyin(pid, &value, static_cast<intptr_t>(addr), sizeof(value)) != 0) {
        log_printf("ERROR: party_unlock: cave init write %s @0x%llx failed\n", what,
                   static_cast<unsigned long long>(addr));
        return false;
    }
    return true;
}

// Prologue verification is a write-path guard; the probe compares bytes itself
// so this stays out of probe builds and produces no unused-function warning.
// Reads the bytes currently at target and compares them with the expected
// prologue. Never writes. A missing expectation is treated as a failure: a
// patch without evidence is exactly what this check exists to prevent.
bool verify_prologue(int32_t pid, uint64_t target_addr, const uint8_t* expect,
                     size_t expect_len, const char* name) {
    if (expect == nullptr || expect_len == 0) {
        log_printf("ERROR: party_unlock: no expected prologue for %s; refusing to patch\n", name);
        return false;
    }
    uint8_t cur[32]{};
    if (expect_len > sizeof(cur)) {
        log_printf("ERROR: party_unlock: prologue length %zu too large for %s\n", expect_len, name);
        return false;
    }
    if (mdbg_copyout(pid, static_cast<intptr_t>(target_addr), cur, expect_len) != 0) {
        log_printf("ERROR: party_unlock: prologue read failed for %s @0x%llx\n", name,
                   static_cast<unsigned long long>(target_addr));
        return false;
    }
    if (std::memcmp(cur, expect, expect_len) != 0) {
        log_printf("ERROR: party_unlock: prologue MISMATCH for %s @0x%llx\n", name,
                   static_cast<unsigned long long>(target_addr));
        log_printf("  expected:");
        for (size_t i = 0; i < expect_len; ++i) log_printf(" %02x", expect[i]);
        log_printf("\n  actual:  ");
        for (size_t i = 0; i < expect_len; ++i) log_printf(" %02x", cur[i]);
        log_printf("\n");
        return false;
    }
    log_printf("probe: %s prologue verified @0x%llx (%zu bytes)\n", name,
               static_cast<unsigned long long>(target_addr), expect_len);
    return true;
}

#endif // PS5TONET_PROBE_ONLY

// Everything from the entry guard below through cave injection writes or
// reprotects target memory, so probe builds compile all of it out.
#ifndef PS5TONET_PROBE_ONLY

// Weak guard for the one target with no reference prologue bytes
// (pd_discord_join). Accepts only a canonical x86-64 function entry, so a
// wrong-firmware address is far more likely to be rejected than patched.
bool verify_canonical_entry(int32_t pid, uint64_t target_addr, const char* name) {
    uint8_t cur[8]{};
    if (mdbg_copyout(pid, static_cast<intptr_t>(target_addr), cur, sizeof(cur)) != 0) {
        log_printf("ERROR: party_unlock: entry read failed for %s @0x%llx\n", name,
                   static_cast<unsigned long long>(target_addr));
        return false;
    }
    const bool push_rbp = cur[0] == 0x55 && cur[1] == 0x48 &&
                          ((cur[2] == 0x89 && cur[3] == 0xe5) ||
                           (cur[2] == 0x8b && cur[3] == 0xec));
    const bool sub_rsp_first = cur[0] == 0x48 && cur[1] == 0x83 && cur[2] == 0xec;
    const bool mov_store_first = cur[0] == 0x48 && cur[1] == 0x89 &&
                                 (cur[2] == 0x5c || cur[2] == 0x54);
    if (!push_rbp && !sub_rsp_first && !mov_store_first) {
        log_printf("ERROR: party_unlock: %s @0x%llx does not start with a canonical "
                   "function entry (%02x %02x %02x %02x); refusing to patch\n",
                   name, static_cast<unsigned long long>(target_addr),
                   cur[0], cur[1], cur[2], cur[3]);
        return false;
    }
    log_printf("WARNING: party_unlock: %s @0x%llx patched on UNVERIFIED address "
               "(canonical entry only)\n", name,
               static_cast<unsigned long long>(target_addr));
    return true;
}

// Writes `movabs rax, hook; jmp rax` over the function entry. The patch never
// returns, so only the first 12 bytes matter; any instruction bytes past
// offset 12 are unreachable. Pages are left RWX because the injected cave
// shares the same protection domain and writes its counters at runtime.
bool patch_entry(int32_t pid, uint64_t target_addr, uint64_t hook_addr, const char* name) {
    std::array<uint8_t, 12> patch{
        0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,
        0xff, 0xe0
    };
    std::memcpy(&patch[2], &hook_addr, sizeof(hook_addr));

    if (!protect_range(pid, target_addr, patch.size(), 0x7 /* RWX */, name)) {
        return false;
    }
    if (mdbg_copyin(pid, patch.data(), static_cast<intptr_t>(target_addr), patch.size()) != 0) {
        log_printf("ERROR: party_unlock: detour write failed for %s @0x%llx\n", name,
                   static_cast<unsigned long long>(target_addr));
        return false;
    }
    log_printf("probe: %s detoured @0x%llx -> 0x%llx\n", name,
               static_cast<unsigned long long>(target_addr),
               static_cast<unsigned long long>(hook_addr));
    return true;
}

bool write_detour(int32_t pid, uint64_t target_addr, uint64_t hook_addr,
                  const char* name, const uint8_t* expect, size_t expect_len) {
    if (expect_len < 12) {
        log_printf("ERROR: party_unlock: %s prologue (%zu bytes) shorter than detour; refusing\n",
                   name, expect_len);
        return false;
    }
    if (!verify_prologue(pid, target_addr, expect, expect_len, name)) {
        return false;
    }
    return patch_entry(pid, target_addr, hook_addr, name);
}

bool write_detour_unverified(int32_t pid, uint64_t target_addr, uint64_t hook_addr,
                             const char* name) {
    if (!verify_canonical_entry(pid, target_addr, name)) {
        return false;
    }
    return patch_entry(pid, target_addr, hook_addr, name);
}

// Trampoline for pd_get_user_ctx. The verified prologue ends with a
// RIP-relative `mov r14, [rip+disp]` that resolves to the canary pointer, so
// the bytes cannot simply be copied to another address: the load is rebuilt
// with the absolute canary address (same approach as the reference payload).
bool install_userctx_trampoline(int32_t pid, uint64_t target_addr, uint64_t hook_addr,
                                uint64_t tramp_addr, uint64_t ctx_field_addr,
                                uint64_t canary_abs, const char* name,
                                const uint8_t* expect, size_t expect_len) {
    if (expect_len != 18) {
        log_printf("ERROR: party_unlock: %s unexpected prologue length %zu\n", name, expect_len);
        return false;
    }
    if (!verify_prologue(pid, target_addr, expect, expect_len, name)) {
        return false;
    }

    std::array<uint8_t, 36> t{};
    const uint8_t head[12] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53,
                              0x48, 0x83, 0xec, 0x20};
    std::memcpy(t.data(), head, sizeof(head));
    size_t p = sizeof(head);
    t[p++] = 0x49; t[p++] = 0xbe;                 // mov r14, imm64
    std::memcpy(&t[p], &canary_abs, sizeof(canary_abs)); p += 8;
    t[p++] = 0xff; t[p++] = 0x25;                 // jmp [rip+0]
    t[p++] = 0x00; t[p++] = 0x00; t[p++] = 0x00; t[p++] = 0x00;
    const uint64_t resume = target_addr + expect_len;
    std::memcpy(&t[p], &resume, sizeof(resume)); p += 8;

    if (!protect_range(pid, tramp_addr, p, 0x7 /* RWX */, name)) {
        return false;
    }
    if (mdbg_copyin(pid, t.data(), static_cast<intptr_t>(tramp_addr), p) != 0) {
        log_printf("ERROR: party_unlock: trampoline write failed for %s @0x%llx\n", name,
                   static_cast<unsigned long long>(tramp_addr));
        return false;
    }
    if (!write_u64(pid, ctx_field_addr, tramp_addr, "userctx trampoline pointer")) {
        return false;
    }
    return patch_entry(pid, target_addr, hook_addr, name);
}

// Trampoline for sh_get_availability_info. Its prologue contains a
// RIP-relative `cmp byte [rip+disp], 0` against the availability flag, so the
// flag address is loaded absolutely instead of copying the bytes.
bool install_getavail_trampoline(int32_t pid, uint64_t target_addr, uint64_t hook_addr,
                                 uint64_t tramp_addr, uint64_t ctx_field_addr,
                                 uint64_t avail_flag_abs, const char* name,
                                 const uint8_t* expect, size_t expect_len) {
    if (expect_len != 20) {
        log_printf("ERROR: party_unlock: %s unexpected prologue length %zu\n", name, expect_len);
        return false;
    }
    if (!verify_prologue(pid, target_addr, expect, expect_len, name)) {
        return false;
    }

    std::array<uint8_t, 40> t{};
    const uint8_t head[7] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53};
    std::memcpy(t.data(), head, sizeof(head));
    size_t p = sizeof(head);
    t[p++] = 0x48; t[p++] = 0xb8;                 // movabs rax, avail_flag
    std::memcpy(&t[p], &avail_flag_abs, sizeof(avail_flag_abs)); p += 8;
    t[p++] = 0x80; t[p++] = 0x38; t[p++] = 0x00;  // cmp byte [rax], 0
    const uint8_t mid[6] = {0x49, 0x89, 0xf6, 0x48, 0x89, 0xfb};
    std::memcpy(&t[p], mid, sizeof(mid)); p += sizeof(mid);
    t[p++] = 0xff; t[p++] = 0x25;                 // jmp [rip+0]
    t[p++] = 0x00; t[p++] = 0x00; t[p++] = 0x00; t[p++] = 0x00;
    const uint64_t resume = target_addr + expect_len;
    std::memcpy(&t[p], &resume, sizeof(resume)); p += 8;

    if (!protect_range(pid, tramp_addr, p, 0x7 /* RWX */, name)) {
        return false;
    }
    if (mdbg_copyin(pid, t.data(), static_cast<intptr_t>(tramp_addr), p) != 0) {
        log_printf("ERROR: party_unlock: trampoline write failed for %s @0x%llx\n", name,
                   static_cast<unsigned long long>(tramp_addr));
        return false;
    }
    if (!write_u64(pid, ctx_field_addr, tramp_addr, "getavail trampoline pointer")) {
        return false;
    }
    return patch_entry(pid, target_addr, hook_addr, name);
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
    if (!protect_range(pid, addr, cave_bin.size() + 0x100, 0x7 /* RWX */, "cave")) {
        return 0;
    }
    if (mdbg_copyin(pid, cave_bin.data(), static_cast<intptr_t>(addr), cave_bin.size()) != 0) {
        log_printf("ERROR: party_unlock: cave image write failed @0x%llx\n",
                   static_cast<unsigned long long>(addr));
        return 0;
    }
    return addr;
}

#endif // PS5TONET_PROBE_ONLY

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
#ifdef PS5TONET_PROBE_ONLY
    // Defensive: the probe entry point never calls init(), but a probe build
    // still must not be able to install anything.
    log_printf("party_unlock: probe-only build; installing no hooks\n");
    return true;
#elif defined(__PROSPERO__)
    uint32_t fw = kernel_get_fw_version() >> 16;
    auto offsets = select_offsets(fw);
    auto prologues = select_prologues(fw);
    if (!offsets || !prologues) {
        log_printf("ERROR: party_unlock: unsupported firmware 0x%x (no exact offset table); "
                   "installing no hooks\n", fw);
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

    // Populate party_ctx. Every field the cave dereferences at runtime must be
    // written before any hook can call into it.
    const uint64_t magic = 0x3130445056504455ULL; // "UDPVPD01"
    const char token[] = "ps5_udpvoice";
    const char token_type[] = "Bearer";
    bool ctx_ok = true;
    ctx_ok &= write_u64(party_daemon_pid_, party_cave_addr_ + 0x00, magic, "magic");
    ctx_ok &= write_u64(party_daemon_pid_, party_cave_addr_ + 0x08, pd_base, "pd_base");
    ctx_ok &= write_u64(party_daemon_pid_, party_cave_addr_ + 0x10,
                        pd_base + offsets->pd_on_csus_resp, "fn_on_csus_resp");
    ctx_ok &= write_u64(party_daemon_pid_, party_cave_addr_ + 0x18,
                        pd_base + offsets->pd_str_assign_heap, "fn_str_assign_heap");
    ctx_ok &= write_u64(party_daemon_pid_, party_cave_addr_ + 0x20,
                        pd_base + offsets->pd_get_cur_sec, "fn_get_cur_sec");
    ctx_ok &= write_u32(party_daemon_pid_, party_cave_addr_ + 0x4c,
                        offsets->csus_by_ptr ? 1u : 0u, "csus_by_ptr");
    if (mdbg_copyin(party_daemon_pid_, token, static_cast<intptr_t>(party_cave_addr_ + 0x50),
                    sizeof(token)) != 0 ||
        mdbg_copyin(party_daemon_pid_, token_type, static_cast<intptr_t>(party_cave_addr_ + 0x150),
                    sizeof(token_type)) != 0) {
        log_printf("ERROR: party_unlock: party_cave token init failed\n");
        ctx_ok = false;
    }
    if (!ctx_ok) {
        log_printf("ERROR: party_unlock: party_cave context incomplete; aborting\n");
        return false;
    }

    int32_t sh_pid = find_pid_by_name("SceShellUI");
    shell_ui_pid_ = sh_pid;
    uint64_t sh_cave = 0;
    uint64_t da_base = 0;
    if (sh_pid >= 0) {
        da_base = find_module_base(sh_pid, "Sce.Vsh.DiscordAccessor.dll.sprx");
        if (da_base == 0) {
            log_printf("ERROR: party_unlock: DiscordAccessor base not found; aborting\n");
            return false;
        }
        uint64_t mono_base = find_module_base(sh_pid, "libmonosgen-2.0.sprx");
        if (mono_base == 0) {
            log_printf("ERROR: party_unlock: libmonosgen-2.0 base not found; aborting\n");
            return false;
        }
        sh_cave = inject_cave(sh_pid, da_base, caves::k_shellui_cave_bin);
        if (sh_cave == 0) {
            log_printf("ERROR: party_unlock: failed to inject shellui_cave\n");
            return false;
        }
        shellui_cave_addr_ = sh_cave;

        const uint64_t sh_magic = 0x3130485356504455ULL; // "UDPVSH01"
        bool sh_ok = true;
        sh_ok &= write_u64(sh_pid, sh_cave + 0x00, sh_magic, "sh_magic");
        sh_ok &= write_u64(sh_pid, sh_cave + 0x08, da_base, "da_base");
        sh_ok &= write_u64(sh_pid, sh_cave + 0x10, mono_base + offsets->mono_domain_get,
                           "mono_domain_get");
        sh_ok &= write_u64(sh_pid, sh_cave + 0x18, mono_base + offsets->mono_string_new,
                           "mono_string_new");
        sh_ok &= write_u64(sh_pid, sh_cave + 0x20, mono_base + offsets->mono_gc_wbarrier,
                           "mono_gc_wbarrier");
        sh_ok &= write_u64(sh_pid, sh_cave + 0x30, da_base + offsets->sh_on_np_state_changed,
                           "fn_on_np_state");
        sh_ok &= write_u32(sh_pid, sh_cave + 0x68, offsets->csus_by_ptr ? 1u : 0u,
                           "csus_is_dword");
        if (mdbg_copyin(sh_pid, token, static_cast<intptr_t>(sh_cave + 0x70), sizeof(token)) != 0 ||
            mdbg_copyin(sh_pid, token_type, static_cast<intptr_t>(sh_cave + 0x170),
                        sizeof(token_type)) != 0) {
            log_printf("ERROR: party_unlock: shellui_cave token init failed\n");
            sh_ok = false;
        }
        if (!sh_ok) {
            log_printf("ERROR: party_unlock: shellui_cave context incomplete; aborting\n");
            return false;
        }
    } else {
        log_printf("WARNING: party_unlock: SceShellUI not found; no Shell UI hooks installed\n");
    }

    // ---- Verification pass: no bytes are written until every prologue of a
    // hook we intend to install has matched. A wrong firmware offset aborts
    // here, before any target is modified.
    struct Verify {
        const char* name;
        int32_t pid;
        uint64_t addr;
        HookPrologue pro;
    };
    std::vector<Verify> checks;
    checks.push_back({"pd_join_request_start", party_daemon_pid_,
                      pd_base + offsets->pd_join_request_start, prologues->join_start});
    checks.push_back({"pd_get_user_ctx", party_daemon_pid_,
                      pd_base + offsets->pd_get_user_ctx, prologues->get_user_ctx});
    checks.push_back({"pd_token_job_run", party_daemon_pid_,
                      pd_base + offsets->pd_token_job_run, prologues->token_job});
    if (sh_cave != 0) {
        checks.push_back({"sh_is_signin", sh_pid, da_base + offsets->sh_is_signin,
                          prologues->is_signin});
        checks.push_back({"sh_check_availability", sh_pid,
                          da_base + offsets->sh_check_availability,
                          prologues->check_availability});
        checks.push_back({"sh_get_availability_info", sh_pid,
                          da_base + offsets->sh_get_availability_info,
                          prologues->get_availability_info});
        checks.push_back({"sh_get_account_link_status", sh_pid,
                          da_base + offsets->sh_get_account_link_status,
                          prologues->account_link_status});
        checks.push_back({"sh_get_csus_status", sh_pid, da_base + offsets->sh_get_csus_status,
                          prologues->csus_status});
        checks.push_back({"sh_get_discord_access_token", sh_pid,
                          da_base + offsets->sh_get_discord_access_token,
                          prologues->discord_access_token});
    }
    bool verified = true;
    for (const auto& c : checks) {
        if (!verify_prologue(c.pid, c.addr, c.pro.bytes, c.pro.len, c.name)) {
            verified = false;
        }
    }
    if (!verified) {
        log_printf("ERROR: party_unlock: prologue verification failed; installing no hooks\n");
        return false;
    }

    // ---- Install pass.
    if (!write_detour(party_daemon_pid_, pd_base + offsets->pd_join_request_start,
                      party_cave_addr_ + caves::PD_SYM_HOOK_JOIN_START, "pd_join_request_start",
                      prologues->join_start.bytes, prologues->join_start.len)) {
        log_printf("ERROR: party_unlock: failed to install pd_join_request_start; aborting\n");
        return false;
    }
    if (!install_userctx_trampoline(
            party_daemon_pid_, pd_base + offsets->pd_get_user_ctx,
            party_cave_addr_ + caves::PD_SYM_HOOK_GET_USER_CTX,
            party_cave_addr_ + caves::k_party_cave_bin.size(), party_cave_addr_ + 0x28,
            pd_base + offsets->pd_canary_ptr, "pd_get_user_ctx",
            prologues->get_user_ctx.bytes, prologues->get_user_ctx.len)) {
        log_printf("ERROR: party_unlock: failed to install pd_get_user_ctx; aborting\n");
        return false;
    }
    if (!write_detour(party_daemon_pid_, pd_base + offsets->pd_token_job_run,
                      party_cave_addr_ + caves::PD_SYM_HOOK_TOKEN_JOB_RUN, "pd_token_job_run",
                      prologues->token_job.bytes, prologues->token_job.len)) {
        log_printf("ERROR: party_unlock: failed to install pd_token_job_run; aborting\n");
        return false;
    }
    if (!write_detour_unverified(party_daemon_pid_, pd_base + offsets->pd_discord_join,
                                 party_cave_addr_ + caves::PD_SYM_HOOK_DISCORD_JOIN,
                                 "pd_discord_join")) {
        log_printf("WARNING: party_unlock: pd_discord_join not installed; party-join trigger "
                   "will not fire\n");
    }

    if (sh_cave != 0) {
        struct ShHook {
            const char* name;
            uint64_t addr;
            uint64_t hook;
            HookPrologue pro;
        };
        const ShHook hooks[] = {
            {"sh_is_signin", da_base + offsets->sh_is_signin,
             sh_cave + caves::SH_SYM_HOOK_IS_SIGNIN, prologues->is_signin},
            {"sh_check_availability", da_base + offsets->sh_check_availability,
             sh_cave + caves::SH_SYM_HOOK_CHECK_AVAIL, prologues->check_availability},
            {"sh_get_account_link_status", da_base + offsets->sh_get_account_link_status,
             sh_cave + caves::SH_SYM_HOOK_KEEP_ALIVE, prologues->account_link_status},
            {"sh_get_csus_status", da_base + offsets->sh_get_csus_status,
             sh_cave + caves::SH_SYM_HOOK_KEEP_ALIVE, prologues->csus_status},
            {"sh_get_discord_access_token", da_base + offsets->sh_get_discord_access_token,
             sh_cave + caves::SH_SYM_HOOK_GET_TOKEN, prologues->discord_access_token},
        };
        for (const auto& h : hooks) {
            if (!write_detour(sh_pid, h.addr, h.hook, h.name, h.pro.bytes, h.pro.len)) {
                log_printf("ERROR: party_unlock: failed to install %s; aborting\n", h.name);
                return false;
            }
        }
        if (!install_getavail_trampoline(
                sh_pid, da_base + offsets->sh_get_availability_info,
                sh_cave + caves::SH_SYM_HOOK_GET_AVAIL,
                sh_cave + caves::k_shellui_cave_bin.size(), sh_cave + 0x28,
                da_base + offsets->da_avail_flag, "sh_get_availability_info",
                prologues->get_availability_info.bytes, prologues->get_availability_info.len)) {
            log_printf("ERROR: party_unlock: failed to install sh_get_availability_info; aborting\n");
            return false;
        }
    }

    log_printf("party_unlock: ScePartyDaemon (pid=%d) hooked at cave 0x%llx\n",
               party_daemon_pid_, static_cast<unsigned long long>(party_cave_addr_));
    if (sh_cave != 0) {
        log_printf("party_unlock: SceShellUI (pid=%d) hooked at cave 0x%llx\n",
                   sh_pid, static_cast<unsigned long long>(sh_cave));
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
    if (mdbg_copyout(party_daemon_pid_, static_cast<intptr_t>(party_cave_addr_ + 0x178), &joined,
                     sizeof(joined)) == 0) {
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
    mdbg_copyin(party_daemon_pid_, &zero, static_cast<intptr_t>(party_cave_addr_ + 0x178),
                sizeof(zero));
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
        const bool read_get_token = mdbg_copyout(shell_ui_pid_, static_cast<intptr_t>(shellui_cave_addr_ + 0x60), &cnt_get_token, sizeof(cnt_get_token)) == 0;
        if (read_signin && read_check && read_avail && read_get_token &&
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

#ifdef PS5TONET_PROBE_ONLY

namespace {

// How the payload uses the address, which decides what "correct" means here.
// Hook: a detour is written at the entry, so the bytes must match the reference
//       prologue, or at minimum be a canonical function entry.
// Call: the address is handed to a cave and only ever called, so any valid code
//       address works. Canonical shape is reported but never enforced.
// Data: a pointer or flag is dereferenced, so the bytes themselves are the value.
enum class ProbeKind { Hook, Call, Data };

struct ProbeTarget {
    const char* name;
    int32_t pid;
    uint64_t base;      // 0 when the module base could not be resolved
    uint64_t offset;
    const HookPrologue* expect;   // nullptr: site has no reference prologue
    ProbeKind kind;
};

bool canonical_entry(const uint8_t* cur) {
    const bool push_rbp = cur[0] == 0x55 && cur[1] == 0x48 &&
                          ((cur[2] == 0x89 && cur[3] == 0xe5) ||
                           (cur[2] == 0x8b && cur[3] == 0xec));
    const bool sub_rsp_first = cur[0] == 0x48 && cur[1] == 0x83 && cur[2] == 0xec;
    const bool mov_store_first = cur[0] == 0x48 && cur[1] == 0x89 &&
                                 (cur[2] == 0x5c || cur[2] == 0x54);
    return push_rbp || sub_rsp_first || mov_store_first;
}

} // namespace

#ifdef __PROSPERO__
bool run_offset_probe() {
    const uint32_t raw_fw = kernel_get_fw_version();
    const uint32_t fw = raw_fw >> 16;
    log_printf("probe: firmware raw=0x%08x -> 0x%04x\n",
               raw_fw, fw);

    auto offsets = select_offsets(fw);
    auto prologues = select_prologues(fw);
    if (!offsets || !prologues) {
        log_printf("probe: UNRESOLVED unsupported firmware 0x%04x; "
                   "no exact offset table (13.20/13.60 only)\n", fw);
        return false;
    }
    const PartyOffsets& off = *offsets;
    const PartyPrologues& pro = *prologues;

    const int32_t pd_pid = find_pid_by_name("ScePartyDaemon");
    const int32_t sh_pid = find_pid_by_name("SceShellUI");
    const uint64_t pd_base = pd_pid >= 0 ? find_module_base(pd_pid, "eboot.bin") : 0;
    const uint64_t da_base = sh_pid >= 0
        ? find_module_base(sh_pid, "Sce.Vsh.DiscordAccessor.dll.sprx") : 0;
    const uint64_t mono_base = sh_pid >= 0
        ? find_module_base(sh_pid, "libmonosgen-2.0.sprx") : 0;

    log_printf("probe: ScePartyDaemon pid=%d eboot.bin base=0x%llx\n",
               pd_pid, static_cast<unsigned long long>(pd_base));
    log_printf("probe: SceShellUI pid=%d DiscordAccessor base=0x%llx %s\n",
               sh_pid, static_cast<unsigned long long>(da_base),
               sh_pid >= 0 ? "" : "(not found)");
    log_printf("probe: SceShellUI pid=%d libmonosgen-2.0 base=0x%llx\n",
               sh_pid, static_cast<unsigned long long>(mono_base));
    probe_shellcore();

    const ProbeTarget targets[] = {
        {"pd_join_request_start", pd_pid, pd_base, off.pd_join_request_start,
         &pro.join_start, ProbeKind::Hook},
        {"pd_on_csus_resp", pd_pid, pd_base, off.pd_on_csus_resp, nullptr,
         ProbeKind::Call},
        {"pd_get_user_ctx", pd_pid, pd_base, off.pd_get_user_ctx,
         &pro.get_user_ctx, ProbeKind::Hook},
        {"pd_token_job_run", pd_pid, pd_base, off.pd_token_job_run,
         &pro.token_job, ProbeKind::Hook},
        {"pd_discord_join", pd_pid, pd_base, off.pd_discord_join, nullptr,
         ProbeKind::Hook},
        {"pd_canary_ptr", pd_pid, pd_base, off.pd_canary_ptr, nullptr,
         ProbeKind::Data},
        {"pd_str_assign_heap", pd_pid, pd_base, off.pd_str_assign_heap,
         nullptr, ProbeKind::Call},
        {"pd_get_cur_sec", pd_pid, pd_base, off.pd_get_cur_sec, nullptr,
         ProbeKind::Call},
        {"sh_on_np_state_changed", sh_pid, da_base, off.sh_on_np_state_changed,
         nullptr, ProbeKind::Call},
        {"sh_is_signin", sh_pid, da_base, off.sh_is_signin,
         &pro.is_signin, ProbeKind::Hook},
        {"sh_check_availability", sh_pid, da_base, off.sh_check_availability,
         &pro.check_availability, ProbeKind::Hook},
        {"sh_get_availability_info", sh_pid, da_base,
         off.sh_get_availability_info, &pro.get_availability_info, ProbeKind::Hook},
        {"sh_get_account_link_status", sh_pid, da_base,
         off.sh_get_account_link_status, &pro.account_link_status, ProbeKind::Hook},
        {"sh_get_csus_status", sh_pid, da_base, off.sh_get_csus_status,
         &pro.csus_status, ProbeKind::Hook},
        {"sh_get_discord_access_token", sh_pid, da_base,
         off.sh_get_discord_access_token, &pro.discord_access_token, ProbeKind::Hook},
        {"da_avail_flag", sh_pid, da_base, off.da_avail_flag, nullptr,
         ProbeKind::Data},
        {"mono_domain_get", sh_pid, mono_base, off.mono_domain_get, nullptr,
         ProbeKind::Call},
        {"mono_string_new", sh_pid, mono_base, off.mono_string_new, nullptr,
         ProbeKind::Call},
        {"mono_gc_wbarrier", sh_pid, mono_base, off.mono_gc_wbarrier, nullptr,
         ProbeKind::Call},
    };

    unsigned pass = 0, mismatch = 0, unresolved = 0;
    unsigned canon = 0, not_canon = 0, data_ok = 0, call_noncanon = 0;

    log_printf("probe: ---- candidate offset / prologue dump ----\n");
    for (const auto& t : targets) {
        if (t.base == 0 || t.pid < 0) {
            log_printf("probe: %-28s UNRESOLVED (module base not found)\n", t.name);
            ++unresolved;
            continue;
        }
        const uint64_t addr = t.base + t.offset;
        uint8_t cur[32]{};
        const size_t want = t.expect ? t.expect->len : 16;
        if (want > sizeof(cur)) {
            log_printf("probe: %-28s UNRESOLVED (prologue longer than 32)\n", t.name);
            ++unresolved;
            continue;
        }
        if (mdbg_copyout(t.pid, static_cast<intptr_t>(addr), cur, want) != 0) {
            log_printf("probe: %-28s UNRESOLVED (read failed @0x%llx)\n", t.name,
                       static_cast<unsigned long long>(addr));
            ++unresolved;
            continue;
        }

        // Dump only the bytes actually read. Printing a fixed 16 showed the
        // zeroed tail of `cur` on short prologues and looked like real data.
        char hex[3 * 32 + 1];
        for (size_t i = 0; i < want; ++i) {
            std::snprintf(&hex[i * 3], 4, "%02x ", cur[i]);
        }
        hex[want * 3] = '\0';

        if (t.kind == ProbeKind::Data) {
            log_printf("probe: %-28s @0x%llx DATA %s\n", t.name,
                       static_cast<unsigned long long>(addr), hex);
            ++data_ok;
            continue;
        }
        if (t.expect) {
            const bool ok = std::memcmp(cur, t.expect->bytes, t.expect->len) == 0;
            log_printf("probe: %-28s @0x%llx %s %s\n", t.name,
                       static_cast<unsigned long long>(addr),
                       ok ? "PASS    " : "MISMATCH", hex);
            if (ok) {
                ++pass;
            } else {
                ++mismatch;
                log_printf("probe:   expected:");
                for (size_t i = 0; i < t.expect->len; ++i) {
                    log_printf(" %02x", t.expect->bytes[i]);
                }
                log_printf("\n");
            }
            continue;
        }
        // No reference prologue. A hook must still land on a function entry;
        // a call-only address may legitimately be a thunk, so it is reported
        // and counted but never fails the verdict.
        const bool can = canonical_entry(cur);
        log_printf("probe: %-28s @0x%llx %s %s\n", t.name,
                   static_cast<unsigned long long>(addr),
                   can ? "CANON   " : "NOT-CANON", hex);
        if (can) {
            ++canon;
        } else if (t.kind == ProbeKind::Hook) {
            ++not_canon;
        } else {
            ++call_noncanon;
            log_printf("probe:   note: call-only site, not a function entry "
                       "(not a failure)\n");
        }
    }

    log_printf("probe: ---- summary ----\n");
    log_printf("probe: targets=%zu pass=%u mismatch=%u unresolved=%u "
               "canonical=%u hook-not-canonical=%u call-thunk=%u data=%u\n",
               sizeof(targets) / sizeof(targets[0]), pass, mismatch, unresolved,
               canon, not_canon, call_noncanon, data_ok);
    // A hook that lands on a non-entry, a prologue mismatch, or an unresolved
    // base are real failures. Call-only thunks and data sites are not.
    const bool ok = mismatch == 0 && unresolved == 0 && not_canon == 0;
    log_printf("probe: %s\n", ok ? "VERDICT: PASS (read-only, nothing written)"
                                 : "VERDICT: PROBLEMS (see lines above)");
    return ok;
}
#else
bool run_offset_probe() {
    log_printf("probe: non-PS5 host build, stubbed\n");
    return false;
}
#endif

#endif // PS5TONET_PROBE_ONLY

} // namespace uv
