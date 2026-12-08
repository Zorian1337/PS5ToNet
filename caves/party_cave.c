/* Position-independent hook cave for ScePartyDaemon (NPXS40109/eboot.bin).
 * Adapted from gotay2423-sys/ps5-discord-ng for ps5-udpvoice.
 * Compiled freestanding with prospero-clang -O2 -fPIC -ffreestanding -nostdlib.
 */
#include <stddef.h>
#include <stdint.h>

typedef void (*fn_on_csus_resp)(void *req, uint64_t req_id, int32_t err, uint8_t restricted);
typedef void (*fn_on_csus_resp_ptr)(void *req, uint64_t req_id, int32_t err, const void *restricted_struct);
typedef void *(*fn_str_assign_heap)(void *str_obj, uint64_t len, const char *src);
typedef uint64_t (*fn_get_cur_sec)(void);
typedef int32_t (*fn_get_user_ctx_orig)(void *core, uint32_t user_id, uint64_t *out);

struct party_ctx {
    uint64_t magic;                 /* 0x00: "UDPVPD01" */
    uint64_t pd_base;               /* 0x08: ScePartyDaemon eboot base */
    uint64_t fn_on_csus_resp;       /* 0x10: OnValidateCommunicationRestrictionStatusResponse */
    uint64_t fn_str_assign_heap;    /* 0x18: std::string heap assign helper */
    uint64_t fn_get_cur_sec;        /* 0x20: current time seconds helper */
    uint64_t orig_get_user_ctx;     /* 0x28: trampoline to UserManager::GetUserContext */

    /* Diagnostics / counters */
    uint64_t cnt_join_start;        /* 0x30 */
    uint64_t cnt_get_user_ctx;      /* 0x38 */
    uint64_t cnt_token_job;         /* 0x40 */
    uint32_t last_user_id;          /* 0x48 */
    uint32_t csus_by_ptr;           /* 0x4c: 0=<=13.20 (u8 val), 1=>=13.40 (ptr to {u8 csus, u8 age}) */

    /* Placeholder token strings so PartyDaemon never blocks on PSN WebApi */
    char token[256];                /* 0x50 */
    char token_type[32];            /* 0x150 */

    /* Party-join trigger for custom udpvoice server */
    uint64_t cnt_party_join;        /* 0x170 */
    uint32_t party_joined;          /* 0x178: 1 when user joined party via UI */
    uint32_t reserved0;             /* 0x17c */
};

_Static_assert(offsetof(struct party_ctx, csus_by_ptr) == 0x4c, "party_ctx csus_by_ptr offset");
_Static_assert(offsetof(struct party_ctx, token) == 0x50, "party_ctx token offset");
_Static_assert(offsetof(struct party_ctx, token_type) == 0x150, "party_ctx token_type offset");
_Static_assert(offsetof(struct party_ctx, cnt_party_join) == 0x170, "party_ctx cnt_party_join offset");
_Static_assert(offsetof(struct party_ctx, party_joined) == 0x178, "party_ctx party_joined offset");

__attribute__((section(".ctx"), used))
volatile struct party_ctx g_ctx;

static inline uint64_t cstr_len(const volatile char *s) {
    uint64_t n = 0;
    while (s[n] != '\0') n++;
    return n;
}

static void assign_std_string(uint8_t *str_obj, const volatile char *src) {
    uint64_t len = cstr_len(src);
    if (len < 16) {
        for (uint64_t i = 0; i < len; i++) {
            str_obj[i] = (uint8_t)src[i];
        }
        str_obj[len] = 0;
        *(uint64_t *)(str_obj + 0x10) = len;
        *(uint64_t *)(str_obj + 0x18) = 0xf;
    } else {
        fn_str_assign_heap assign_heap = (fn_str_assign_heap)g_ctx.fn_str_assign_heap;
        if (!assign_heap) {
            /* No heap assigner configured: keep the value in SSO storage by
             * truncating instead of calling a null function pointer. */
            for (uint64_t i = 0; i < 15; i++) {
                str_obj[i] = (uint8_t)src[i];
            }
            str_obj[15] = 0;
            *(uint64_t *)(str_obj + 0x10) = 15;
            *(uint64_t *)(str_obj + 0x18) = 0xf;
            return;
        }
        assign_heap(str_obj, len, (const char *)src);
    }
}

/* JoinRequest::Start: bypass IsUserReady and CSUS WebAPI check. */
__attribute__((used))
void hook_join_start(void *req) {
    g_ctx.cnt_join_start++;
    if (!req) return;
    /* Without a response callback we cannot complete the handshake; bail out
     * before mutating state rather than calling a null pointer. */
    if (!g_ctx.fn_on_csus_resp) return;
    uint8_t *p = (uint8_t *)req;
    if (*(uint32_t *)(p + 0x18) != 0) return;

    g_ctx.last_user_id = *(uint32_t *)(p + 0x30);
    /* State = 2 (CSUS pending), running = 1 */
    *(uint64_t *)(p + 0x18) = 0x200000001ULL;

    uint64_t req_id = *(uint64_t *)(p + 0x10);
    if (g_ctx.csus_by_ptr) {
        uint8_t unrestricted[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        fn_on_csus_resp_ptr on_resp = (fn_on_csus_resp_ptr)g_ctx.fn_on_csus_resp;
        on_resp(req, req_id, 0, unrestricted);
    } else {
        fn_on_csus_resp on_resp = (fn_on_csus_resp)g_ctx.fn_on_csus_resp;
        on_resp(req, req_id, 0, 0);
    }
}

/* UserManager::GetUserContext: return dummy context when PSN is absent. */
__attribute__((used))
int32_t hook_get_user_ctx(void *core, uint32_t user_id, uint64_t *out) {
    g_ctx.cnt_get_user_ctx++;
    fn_get_user_ctx_orig orig = (fn_get_user_ctx_orig)g_ctx.orig_get_user_ctx;
    if (!orig) {
        /* Trampoline missing: still satisfy the hook's contract. */
        if (out) *out = 0x1337133713371337ULL;
        return 0;
    }
    int32_t rc = orig(core, user_id, out);
    if (rc < 0 && out) {
        *out = 0x1337133713371337ULL;
        return 0;
    }
    return rc;
}

/* GetDiscordAccessTokenJob::Run: return dummy token without PSN WebAPI call. */
__attribute__((used))
int32_t hook_token_job_run(void *job) {
    g_ctx.cnt_token_job++;
    if (!job) return -1;
    uint8_t *p = (uint8_t *)job;

    uint32_t user_id = *(uint32_t *)(p + 0x50);
    *(uint32_t *)(p + 0xe8) = user_id;
    g_ctx.last_user_id = user_id;

    assign_std_string(p + 0xf0, g_ctx.token);
    assign_std_string(p + 0x110, g_ctx.token_type);

    fn_get_cur_sec get_sec = (fn_get_cur_sec)g_ctx.fn_get_cur_sec;
    if (get_sec) {
        *(uint64_t *)(p + 0x130) = get_sec();
    }
    *(uint64_t *)(p + 0x138) = 0x7fffffffULL;
    return 0;
}

/* DiscordDaemonCore::Join: primary party-join trigger.
 * Marks party_joined = 1 and suppresses SceDiscordDaemon WebRTC session
 * so our udpvoice payload owns sceAudioInOpen / sceAudioOutOpen.
 */
__attribute__((used))
int32_t hook_discord_join(void *core) {
    (void)core;
    g_ctx.cnt_party_join++;
    g_ctx.party_joined = 1;
    return 0;
}
