#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x0A000007
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <shellapi.h>
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// Zero-CRT Memory Primitives (No libc, No HeapAlloc, No Floating-Point Math)
// ============================================================================

#pragma function(memset, memcpy)
#pragma optimize("", off)
void* __cdecl memset(void* dst, int c, size_t n) {
    volatile uint8_t* p = (volatile uint8_t*)dst;
    uint8_t b = (uint8_t)c;
    while (n--) {
        *p++ = b;
    }
    return dst;
}

void* __cdecl memcpy(void* dst, const void* src, size_t n) {
    volatile uint8_t* d = (volatile uint8_t*)dst;
    const volatile uint8_t* s = (const volatile uint8_t*)src;
    while (n--) {
        *d++ = *s++;
    }
    return dst;
}
#pragma optimize("", on)

// ============================================================================
// NT & Win32 Native Structs / Dynamic Syscall Binding
// ============================================================================

typedef LONG MY_NTSTATUS;
#define MY_STATUS_SUCCESS ((MY_NTSTATUS)0x00000000L)
#define MY_STATUS_INFO_LENGTH_MISMATCH ((MY_NTSTATUS)0xC0000004L)
#define MY_SYSTEM_PROCESS_INFORMATION_CLASS 5

typedef struct _MY_UNICODE_STRING {
    uint16_t Length;
    uint16_t MaximumLength;
    uint32_t _pad;
    const uint16_t* Buffer;
} MY_UNICODE_STRING;

typedef struct _MY_SYSTEM_PROCESS_INFORMATION {
    uint32_t NextEntryOffset;
    uint32_t NumberOfThreads;
    int64_t WorkingSetPrivateSize;
    uint32_t HardFaultCount;
    uint32_t NumberOfThreadsHighWatermark;
    uint64_t CycleTime;
    int64_t CreateTime;
    int64_t UserTime;
    int64_t KernelTime;
    MY_UNICODE_STRING ImageName;
    int32_t BasePriority;
    uint32_t _pad_pri;
    size_t UniqueProcessId;
    size_t InheritedFromUniqueProcessId;
    uint32_t HandleCount;
    uint32_t SessionId;
    size_t UniqueProcessKey;
    size_t PeakVirtualSize;
    size_t VirtualSize;
    uint32_t PageFaultCount;
    uint32_t _pad_pf;
    size_t PeakWorkingSetSize;
    size_t WorkingSetSize;
    size_t QuotaPeakPagedPoolUsage;
    size_t QuotaPagedPoolUsage;
    size_t QuotaPeakNonPagedPoolUsage;
    size_t QuotaNonPagedPoolUsage;
    size_t PagefileUsage;
    size_t PeakPagefileUsage;
    size_t PrivatePageCount;
    int64_t ReadOperationCount;
    int64_t WriteOperationCount;
    int64_t OtherOperationCount;
    int64_t ReadTransferCount;
    int64_t WriteTransferCount;
    int64_t OtherTransferCount;
} MY_SYSTEM_PROCESS_INFORMATION;

typedef char assert_spi_256[sizeof(MY_SYSTEM_PROCESS_INFORMATION) == 256 ? 1 : -1];

typedef MY_NTSTATUS (NTAPI *PFN_NtQuerySystemInformation)(
    ULONG SystemInformationClass,
    PVOID SystemInformation,
    ULONG SystemInformationLength,
    PULONG ReturnLength
);

static PFN_NtQuerySystemInformation g_NtQuerySystemInformation = NULL;

typedef MY_NTSTATUS (NTAPI *PFN_NtQueryInformationProcess)(
    HANDLE ProcessHandle,
    ULONG ProcessInformationClass,
    PVOID ProcessInformation,
    ULONG ProcessInformationLength,
    PULONG ReturnLength
);
typedef BOOL (WINAPI *PFN_GetSystemCpuSetInformation)(
    PVOID Information,
    ULONG BufferLength,
    PULONG ReturnedLength,
    HANDLE Process,
    ULONG Flags
);
typedef BOOL (WINAPI *PFN_SetProcessDefaultCpuSets)(
    HANDLE Process,
    const ULONG* CpuSetIds,
    ULONG CpuSetIdCount
);
typedef BOOL (WINAPI *PFN_SetProcessInformation)(
    HANDLE hProcess,
    int ProcessInformationClass,
    PVOID ProcessInformation,
    DWORD ProcessInformationSize
);

#define MY_PROCESS_COMMAND_LINE_INFORMATION 60
#define MY_PROCESS_POWER_THROTTLING_CLASS 4
#define MY_PROCESS_POWER_THROTTLING_CURRENT_VERSION 1
#define MY_PROCESS_POWER_THROTTLING_EXECUTION_SPEED 0x1U

typedef struct _MY_PROCESS_POWER_THROTTLING_STATE {
    uint32_t Version;
    uint32_t ControlMask;
    uint32_t StateMask;
} MY_PROCESS_POWER_THROTTLING_STATE;

typedef char assert_ppts_12[sizeof(MY_PROCESS_POWER_THROTTLING_STATE) == 12 ? 1 : -1];

static PFN_NtQueryInformationProcess g_NtQueryInformationProcess = NULL;
static PFN_GetSystemCpuSetInformation g_GetSystemCpuSetInformation = NULL;
static PFN_SetProcessDefaultCpuSets g_SetProcessDefaultCpuSets = NULL;
static PFN_SetProcessInformation g_SetProcessInformation = NULL;

#define MY_IOCTL_STORAGE_QUERY_PROPERTY 0x002D1400U
#define MY_IOCTL_STORAGE_CHECK_VERIFY2  0x002D0800U
#define MY_BUS_TYPE_USB 7U

typedef struct _MY_STORAGE_PROPERTY_QUERY {
    uint32_t PropertyId;
    uint32_t QueryType;
    uint8_t AdditionalParameters[4];
} MY_STORAGE_PROPERTY_QUERY;

typedef char assert_spq_12[sizeof(MY_STORAGE_PROPERTY_QUERY) == 12 ? 1 : -1];

typedef struct _MY_STORAGE_DEVICE_DESCRIPTOR_HDR {
    uint32_t Version;
    uint32_t Size;
    uint8_t DeviceType;
    uint8_t DeviceTypeModifier;
    uint8_t RemovableMedia;
    uint8_t CommandQueueing;
    uint32_t VendorIdOffset;
    uint32_t ProductIdOffset;
    uint32_t ProductRevisionOffset;
    uint32_t SerialNumberOffset;
    uint32_t BusType;
} MY_STORAGE_DEVICE_DESCRIPTOR_HDR;

typedef char assert_sdd_bustype[offsetof(MY_STORAGE_DEVICE_DESCRIPTOR_HDR, BusType) == 28 ? 1 : -1];

// ============================================================================
// Constants & Identifiers
// ============================================================================

#define IDI_APP_LOGO 1
#define ID_TRAY_MAIN 1
#define TIMER_REFRESH_ID 100
#define WM_TRAY_ICON (WM_APP + 1)
#define WM_CLAUDE_FALLBACK (WM_APP + 2)
#define HOTKEY_KILL_SWITCH_ID 1

#define CMD_REFRESH 1001
#define CMD_EXPORT_TSV 1002
#define CMD_OPEN_KILL_SWITCH 1004
#define CMD_TOGGLE_AUTORUN 1005

#define CMD_SURGE_SENSITIVE 1010
#define CMD_SURGE_NORMAL    1011
#define CMD_SURGE_RELAXED   1012
#define CMD_SURGE_TEST      1013

#define CMD_CPU_70 1030
#define CMD_CPU_85 1031
#define CMD_CPU_95 1032
#define CMD_CPU_10_TEST 1033

#define CMD_RAM_75 1040
#define CMD_RAM_85 1041
#define CMD_RAM_92 1042
#define CMD_RAM_20_TEST 1043

#define CMD_DISK_10 1050
#define CMD_DISK_15 1051
#define CMD_DISK_20 1052
#define CMD_DISK_30 1053
#define CMD_DISK_50_TEST 1054
#define CMD_TOGGLE_VIRTUAL_DISK 1055
#define CMD_TOGGLE_USB_WAKE 1056
#define CMD_WAKE_USB_NOW 1057
#define CMD_TOGGLE_CLAUDE_GUARD 1058
#define CMD_CLEAR_FALLBACK_ALERT 1059
#define CMD_PRIO_AGY_LOW 1060
#define CMD_PRIO_AGY_NORMAL 1061
#define CMD_PRIO_AGY_HIGH 1062
#define CMD_PRIO_CLD_LOW 1063
#define CMD_PRIO_CLD_NORMAL 1064
#define CMD_PRIO_CLD_HIGH 1065

#define CMD_KILL_SURGING 2000
#define CMD_KILL_CLAUDE 2001
#define CMD_KILL_AGY_CHILDREN 2002
#define CMD_KILL_TERM 2003
#define CMD_SHUTDOWN_WSL 2004
#define CMD_KILL_ALL_NUCLEAR 2009

#define CMD_EXIT 1099

#define MAX_PROCS 1024
#define HASH_CAP 2048
#define MAX_KILL_PIDS 256

typedef enum {
    BUCKET_AGY = 0,
    BUCKET_CLAUDE = 1,
    BUCKET_TERM = 2,
    BUCKET_WSL = 3
} Bucket;

typedef enum {
    KIND_OTHER = 0,
    KIND_AGY_ROOT = 1,
    KIND_CLAUDE_ROOT = 2,
    KIND_WSL = 3,
    KIND_TERM_ROOT = 4
} ProcKind;

typedef enum {
    ALERT_NORMAL = 0,
    ALERT_ORANGE_DISK = 1,
    ALERT_RED_SYSTEM = 2
} GlobalAlertLevel;

typedef struct {
    uint32_t pid;
    uint32_t ppid;
    int64_t create_time;
    int64_t cpu_100ns;
    uint64_t private_bytes;
    uint64_t working_set;
    uint64_t io_bytes;
    ProcKind kind;
} ProcSlot;

typedef struct {
    uint8_t occupied;
    uint32_t pid;
    uint16_t proc_idx;
} PidMapSlot;

typedef struct {
    uint8_t occupied;
    uint32_t pid;
    int64_t create_time;
    int64_t cpu_100ns;
    uint64_t io_bytes;
    uint8_t prio_mode_applied; // 0xFF = unknown/untouched, 0 = Low, 1 = Normal, 2 = High
} HistSlot;

typedef struct {
    uint32_t proc_count;
    uint64_t private_bytes;
    uint64_t working_set;
    uint64_t io_bytes;
    uint64_t io_rate_bps;
    uint64_t cpu_tenths; // 0..1000
    uint32_t pids[MAX_KILL_PIDS];
    uint32_t pid_len;
    uint32_t agy_child_pids[MAX_KILL_PIDS];
    uint32_t agy_child_len;
    uint64_t agy_child_bytes;
} BucketStats;

typedef struct {
    uint8_t active;
    uint8_t letter;
    uint8_t is_virtual;
    uint8_t is_usb;
    uint8_t wake_status; // 0 = idle/disabled, 1 = write+flush wake ok, 2 = bus-verify ok, 3 = wake failed
    uint16_t label_len;
    wchar_t label[64];
    uint64_t total_bytes;
    uint64_t free_bytes;
    uint32_t free_bp; // basis points 0..10000 (100.00%)
    uint32_t used_bp; // basis points 0..10000
} DiskSlot;

typedef struct {
    DiskSlot slots[26];
} DiskSnapshot;

#define SURGE_RING_LEN 6

typedef struct {
    uint8_t initialized;
    uint8_t head;
    uint8_t samples_seen;
    uint8_t streak;
    uint8_t hold_ticks;
    uint8_t is_surging;
    uint64_t ring_bytes[SURGE_RING_LEN];
    uint64_t ring_ms[SURGE_RING_LEN];
    uint64_t ema_rate_bps;
    uint64_t last_rate_bps;
    uint64_t surge_rate_bps;
    uint64_t surge_base_bytes;
    uint64_t surge_peak_bytes;
} FamilySurgeState;

typedef struct {
    uint32_t surge_sensitivity; // 0=Sensitive, 1=Normal, 2=Relaxed, 3=Test
    uint32_t cpu_red_pct;
    uint32_t ram_red_pct;
    uint32_t disk_orange_free_pct;
    uint8_t ignore_virtual_disks;
    uint8_t keep_usb_awake;
    uint8_t auto_stop_model_fallback;
    uint8_t agy_prio_mode;    // 0=Low/E-Cores, 1=Normal, 2=High
    uint8_t claude_prio_mode; // 0=Low/E-Cores, 1=Normal, 2=High
} AlertConfig;

typedef struct {
    uint8_t active;
    uint64_t hash;
    uint64_t last_offset;
    uint64_t last_ms;
} JsonlTrack;

typedef struct {
    uint8_t active;
    char timestamp[32];
    char orig_model[48];
    char fallback_model[48];
    char category[32];
    char session_id[48];
    char slug_uuid[48];
    char cwd[256];
    uint32_t killed_procs;
} FallbackEvent;

typedef struct {
    uint8_t global_red;
    uint8_t surge_red;
    uint8_t disk_orange;
    GlobalAlertLevel level;
    uint8_t has_fullest;
    DiskSlot fullest_disk;
} AlertEval;

// ============================================================================
// Global Pre-Allocated BSS State (Zero Dynamic Heap Allocations, Zero __chkstk)
// ============================================================================

static SRWLOCK g_disk_lock = SRWLOCK_INIT;
static DiskSnapshot g_shared_disks;
static DiskSnapshot g_worker_disks;
static DWORD g_worker_prev_mask = 0;
static HANDLE g_disk_wake_event = NULL;
static volatile LONG g_keep_usb_awake_flag = 1;
static volatile LONG g_force_usb_wake_flag = 0;

static uint8_t* g_nt_buf = NULL;
static size_t g_nt_cap = 0;
static ProcSlot g_procs[MAX_PROCS];
static PidMapSlot g_pid_map[HASH_CAP];
static HistSlot g_hist_a[HASH_CAP];
static HistSlot g_hist_b[HASH_CAP];
static HistSlot* g_hist_curr = g_hist_a;
static HistSlot* g_hist_next = g_hist_b;

static uint64_t g_prev_tick_ms = 0;
static uint64_t g_prev_sys_idle = 0;
static uint64_t g_prev_sys_kernel = 0;
static uint64_t g_prev_sys_user = 0;
static DWORD g_num_cpus = 1;
static DWORD g_self_pid = 0;

static uint64_t g_cpu_tenths = 0;
static DWORD g_ram_load_pct = 0;
static uint64_t g_ram_total_bytes = 0;
static uint64_t g_ram_used_bytes = 0;
static DiskSnapshot g_last_disks;
static BucketStats g_buckets[4];
static FamilySurgeState g_surge[4];
static uint64_t g_surge_last_ms = 0;
static size_t g_last_proc_count = 0;

static uint32_t g_ecore_ids[64];
static uint32_t g_ecore_count = 0;
static uint8_t g_cpu_topo_buf[16384];
static uint8_t g_cmdline_buf[8192];

static SRWLOCK g_fallback_lock = SRWLOCK_INIT;
static FallbackEvent g_pending_fallback;
static FallbackEvent g_last_fallback;
static JsonlTrack g_jsonl_tracks[32];
static uint64_t g_seen_event_hashes[16];
static uint32_t g_seen_event_idx = 0;
static char g_start_utc_iso[24];
static uint8_t g_dir_notify_buf[16384];
static char g_jsonl_tail_buf[65536];
static wchar_t g_guard_dir[320];
static wchar_t g_guard_file[520];
static volatile LONG g_auto_stop_fallback_flag = 1;
static HANDLE g_guard_dir_handle = INVALID_HANDLE_VALUE;

static void update_surge_detector(uint64_t now_ms);

static HWND g_hwnd = NULL;
static HINSTANCE g_hinst = NULL;
static AlertConfig g_cfg;
static int g_icon_size = 32;
static HFONT g_font = NULL;
static HICON g_hicon = NULL;
static UINT g_taskbar_created_msg = 0;
static uint8_t g_in_menu = 0;
static uint8_t g_tray_promoted_ok = 0;
static uint8_t g_tray_promote_checks = 0;

static uint8_t g_inside_mask[4096]; // max 64*64 icon size
static uint8_t g_mask_bits[512];    // max 64*64/8 bytes

// Shared scratch buffers for UI & CLI formatting (kept off thread stack)
static wchar_t g_wide_line[512];
static wchar_t g_wide_path[512];
static wchar_t g_wide_tmp[520];
static wchar_t g_cli_out[512];
static char g_utf8_out[8192];

// ============================================================================
// Pure Zero-CRT String & Wide/UTF-8 Formatting Helpers
// ============================================================================

static size_t my_wcslen(const wchar_t* s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n] != 0) n++;
    return n;
}

static size_t my_strlen_a(const char* s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n] != 0) n++;
    return n;
}

static wchar_t ascii_lower_w(wchar_t c) {
    return (c >= L'A' && c <= L'Z') ? (wchar_t)(c + 32) : c;
}

static uint8_t ascii_lower_a(uint8_t c) {
    return (c >= 'A' && c <= 'Z') ? (uint8_t)(c + 32) : c;
}

static int eq_wstr_ci_n(const wchar_t* a, size_t a_len, const char* ascii_lower) {
    size_t i = 0;
    while (ascii_lower[i] != 0) {
        if (i >= a_len || a[i] > 127) return 0;
        if (ascii_lower_a((uint8_t)a[i]) != (uint8_t)ascii_lower[i]) return 0;
        i++;
    }
    return i == a_len;
}

static int eq_wstr_ci(const wchar_t* a, const wchar_t* b) {
    size_t i = 0;
    if (!a || !b) return 0;
    while (a[i] != 0 && b[i] != 0) {
        if (ascii_lower_w(a[i]) != ascii_lower_w(b[i])) return 0;
        i++;
    }
    return a[i] == 0 && b[i] == 0;
}

static int ends_with_wstr_ci(const wchar_t* s, size_t s_len, const wchar_t* suffix, size_t suf_len) {
    if (s_len < suf_len) return 0;
    const wchar_t* tail = s + (s_len - suf_len);
    for (size_t i = 0; i < suf_len; i++) {
        if (ascii_lower_w(tail[i]) != ascii_lower_w(suffix[i])) return 0;
    }
    return 1;
}

static int contains_wstr_ci(const wchar_t* hay, size_t hay_len, const char* needle_lower) {
    size_t n_len = my_strlen_a(needle_lower);
    if (n_len == 0 || hay_len < n_len) return 0;
    for (size_t i = 0; i <= hay_len - n_len; i++) {
        if (eq_wstr_ci_n(hay + i, n_len, needle_lower)) return 1;
    }
    return 0;
}

typedef struct {
    wchar_t* buf;
    size_t cap;
    size_t len;
} WBuf;

static void wb_init(WBuf* wb, wchar_t* buf, size_t cap) {
    wb->buf = buf;
    wb->cap = cap;
    wb->len = 0;
    if (cap > 0) buf[0] = 0;
}

static void wb_ch(WBuf* wb, wchar_t ch) {
    if (wb->len + 1 < wb->cap) {
        wb->buf[wb->len++] = ch;
        wb->buf[wb->len] = 0;
    }
}

static void wb_wstr(WBuf* wb, const wchar_t* s) {
    if (!s) return;
    while (*s) {
        wb_ch(wb, *s++);
    }
}

static void wb_wstr_n(WBuf* wb, const wchar_t* s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        wb_ch(wb, s[i]);
    }
}

static void wb_u64(WBuf* wb, uint64_t v) {
    wchar_t tmp[24];
    size_t n = 0;
    if (v == 0) {
        wb_ch(wb, L'0');
        return;
    }
    while (v > 0 && n < 24) {
        tmp[n++] = (wchar_t)(L'0' + (v % 10));
        v /= 10;
    }
    while (n > 0) {
        wb_ch(wb, tmp[--n]);
    }
}

static size_t u64_digits(uint64_t v) {
    size_t n = 1;
    while (v >= 10) {
        v /= 10;
        n++;
    }
    return n;
}

static void wb_u64_pad(WBuf* wb, uint64_t v, size_t width, wchar_t pad_ch) {
    size_t d = u64_digits(v);
    for (size_t i = d; i < width; i++) {
        wb_ch(wb, pad_ch);
    }
    wb_u64(wb, v);
}

static void wb_tenths_pad(WBuf* wb, uint64_t tenths, size_t whole_width, wchar_t pad_ch) {
    uint64_t whole = tenths / 10;
    uint64_t frac = tenths % 10;
    wb_u64_pad(wb, whole, whole_width, pad_ch);
    wb_ch(wb, L'.');
    wb_u64(wb, frac);
}

static void wb_compact_mem(WBuf* wb, uint64_t bytes, uint32_t procs, size_t pad_width) {
    wchar_t tmp[16];
    WBuf t;
    wb_init(&t, tmp, 16);
    if (procs == 0 && bytes == 0) {
        wb_wstr(&t, L"0M");
    } else {
        uint64_t mb_times10 = (bytes * 10ULL) >> 20;
        if (mb_times10 < 1000) {
            uint64_t m = (bytes + 524288ULL) >> 20;
            if (m < 1) m = 1;
            wb_u64(&t, m);
            wb_ch(&t, L'M');
        } else {
            uint64_t gb_tenths = (bytes * 10ULL + (1ULL << 29)) >> 30;
            if (gb_tenths < 100) {
                wb_u64(&t, gb_tenths / 10);
                wb_ch(&t, L'.');
                wb_u64(&t, gb_tenths % 10);
                wb_ch(&t, L'G');
            } else {
                uint64_t gb = (gb_tenths + 5) / 10;
                wb_u64(&t, gb);
                wb_ch(&t, L'G');
            }
        }
    }
    for (size_t i = t.len; i < pad_width; i++) {
        wb_ch(wb, L'\x2007');
    }
    wb_wstr_n(wb, t.buf, t.len);
}

static void wb_icon_gb(WBuf* wb, uint64_t bytes, uint32_t procs) {
    if (procs == 0 && bytes == 0) {
        wb_wstr(wb, L"0.0");
        return;
    }
    uint64_t gb_tenths = (bytes * 10ULL + (1ULL << 29)) >> 30;
    if (gb_tenths < 100) {
        wb_u64(wb, gb_tenths / 10);
        wb_ch(wb, L'.');
        wb_u64(wb, gb_tenths % 10);
    } else {
        wb_u64(wb, (gb_tenths + 5) / 10);
    }
}

static void wb_human_mem_pad(WBuf* wb, uint64_t bytes, size_t pad_width) {
    wchar_t tmp[24];
    WBuf t;
    wb_init(&t, tmp, 24);
    if (bytes >= (1ULL << 30)) {
        uint64_t mb = (bytes + 524288ULL) >> 20;
        uint64_t gb_hundredths = (mb * 100ULL + 512ULL) >> 10;
        wb_u64(&t, gb_hundredths / 100);
        wb_ch(&t, L'.');
        wb_u64_pad(&t, gb_hundredths % 100, 2, L'0');
        wb_wstr(&t, L" GB");
    } else {
        uint64_t mb = (bytes + 524288ULL) >> 20;
        wb_u64(&t, mb);
        wb_wstr(&t, L" MB");
    }
    for (size_t i = t.len; i < pad_width; i++) {
        wb_ch(wb, L' ');
    }
    wb_wstr_n(wb, t.buf, t.len);
}

static void wb_io_rate(WBuf* wb, uint64_t bps) {
    if (bps < 1024ULL) {
        wb_wstr(wb, L"0 KB/s");
    } else if (bps < 1048576ULL) {
        wb_u64(wb, (bps + 512ULL) >> 10);
        wb_wstr(wb, L" KB/s");
    } else {
        uint64_t tenths = (bps * 10ULL + (1ULL << 19)) >> 20;
        wb_tenths_pad(wb, tenths, 1, L'0');
        wb_wstr(wb, L" MB/s");
    }
}

typedef struct {
    char* buf;
    size_t cap;
    size_t len;
} ABuf;

static void ab_init(ABuf* ab, char* buf, size_t cap) {
    ab->buf = buf;
    ab->cap = cap;
    ab->len = 0;
    if (cap > 0) buf[0] = 0;
}

static void ab_ch(ABuf* ab, char c) {
    if (ab->len + 1 < ab->cap) {
        ab->buf[ab->len++] = c;
        ab->buf[ab->len] = 0;
    }
}

static void ab_str(ABuf* ab, const char* s) {
    if (!s) return;
    while (*s) ab_ch(ab, *s++);
}

static void ab_u64(ABuf* ab, uint64_t v) {
    char tmp[24];
    size_t n = 0;
    if (v == 0) {
        ab_ch(ab, '0');
        return;
    }
    while (v > 0 && n < 24) {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (n > 0) ab_ch(ab, tmp[--n]);
}

static void ab_hundredths(ABuf* ab, uint64_t v) {
    ab_u64(ab, v / 100);
    ab_ch(ab, '.');
    uint64_t frac = v % 100;
    ab_ch(ab, (char)('0' + (frac / 10)));
    ab_ch(ab, (char)('0' + (frac % 10)));
}

static void ab_tenths(ABuf* ab, uint64_t v) {
    ab_u64(ab, v / 10);
    ab_ch(ab, '.');
    ab_ch(ab, (char)('0' + (v % 10)));
}

static void ab_wstr_utf8(ABuf* ab, const wchar_t* ws, size_t wlen) {
    if (!ws || wlen == 0) return;
    int need = WideCharToMultiByte(CP_UTF8, 0, ws, (int)wlen, NULL, 0, NULL, NULL);
    if (need <= 0 || ab->len + (size_t)need + 1 >= ab->cap) return;
    int written = WideCharToMultiByte(CP_UTF8, 0, ws, (int)wlen, ab->buf + ab->len, need, NULL, NULL);
    if (written > 0) {
        ab->len += (size_t)written;
        ab->buf[ab->len] = 0;
    }
}

static void write_stdout_utf8(const char* text, size_t len) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == NULL || h == INVALID_HANDLE_VALUE) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            h = GetStdHandle(STD_OUTPUT_HANDLE);
        }
    }
    if (h != NULL && h != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(h, text, (DWORD)len, &written, NULL);
    }
}

// ============================================================================
// Process Classifier & Fixed-Memory Hash Tables (Zero Heap Allocations)
// ============================================================================

static ProcKind classify_u16_name(const uint16_t* s, size_t len) {
    const wchar_t* w = (const wchar_t*)s;
    if (eq_wstr_ci_n(w, len, "antigravity.exe") || eq_wstr_ci_n(w, len, "agy.exe")) {
        return KIND_AGY_ROOT;
    }
    if (eq_wstr_ci_n(w, len, "claude.exe") || eq_wstr_ci_n(w, len, "claude-code.exe")) {
        return KIND_CLAUDE_ROOT;
    }
    if (eq_wstr_ci_n(w, len, "vmmemwsl")
        || eq_wstr_ci_n(w, len, "vmmemwsl.exe")
        || eq_wstr_ci_n(w, len, "vmmem")
        || eq_wstr_ci_n(w, len, "vmmem.exe")
        || eq_wstr_ci_n(w, len, "wsl.exe")
        || eq_wstr_ci_n(w, len, "wslhost.exe")
        || eq_wstr_ci_n(w, len, "wslservice.exe")
        || eq_wstr_ci_n(w, len, "wslrelay.exe")) {
        return KIND_WSL;
    }
    if (eq_wstr_ci_n(w, len, "windowsterminal.exe")
        || eq_wstr_ci_n(w, len, "wt.exe")
        || eq_wstr_ci_n(w, len, "pwsh.exe")
        || eq_wstr_ci_n(w, len, "powershell.exe")
        || eq_wstr_ci_n(w, len, "cmd.exe")
        || eq_wstr_ci_n(w, len, "conhost.exe")
        || eq_wstr_ci_n(w, len, "openconsole.exe")
        || eq_wstr_ci_n(w, len, "alacritty.exe")
        || eq_wstr_ci_n(w, len, "wezterm-gui.exe")
        || eq_wstr_ci_n(w, len, "mintty.exe")) {
        return KIND_TERM_ROOT;
    }
    return KIND_OTHER;
}

static uint32_t hash_pid(uint32_t pid) {
    return (pid * 2654435761U) & (HASH_CAP - 1);
}

static void pid_map_insert(uint32_t pid, uint16_t proc_idx) {
    uint32_t idx = hash_pid(pid);
    for (uint32_t i = 0; i < HASH_CAP; i++) {
        PidMapSlot* slot = &g_pid_map[idx];
        if (!slot->occupied || slot->pid == pid) {
            slot->occupied = 1;
            slot->pid = pid;
            slot->proc_idx = proc_idx;
            return;
        }
        idx = (idx + 1) & (HASH_CAP - 1);
    }
}

static int pid_map_lookup(uint32_t pid) {
    uint32_t idx = hash_pid(pid);
    for (uint32_t i = 0; i < HASH_CAP; i++) {
        const PidMapSlot* slot = &g_pid_map[idx];
        if (!slot->occupied) return -1;
        if (slot->pid == pid) return (int)slot->proc_idx;
        idx = (idx + 1) & (HASH_CAP - 1);
    }
    return -1;
}

static int hist_lookup(uint32_t pid, int64_t create_time, int64_t* out_cpu, uint64_t* out_io, uint8_t* out_prio) {
    uint32_t idx = hash_pid(pid);
    for (uint32_t i = 0; i < HASH_CAP; i++) {
        const HistSlot* slot = &g_hist_curr[idx];
        if (!slot->occupied) return 0;
        if (slot->pid == pid && slot->create_time == create_time) {
            *out_cpu = slot->cpu_100ns;
            *out_io = slot->io_bytes;
            if (out_prio) *out_prio = slot->prio_mode_applied;
            return 1;
        }
        idx = (idx + 1) & (HASH_CAP - 1);
    }
    return 0;
}

static void hist_insert_next(uint32_t pid, int64_t create_time, int64_t cpu_100ns, uint64_t io_bytes, uint8_t prio_mode) {
    uint32_t idx = hash_pid(pid);
    for (uint32_t i = 0; i < HASH_CAP; i++) {
        HistSlot* slot = &g_hist_next[idx];
        if (!slot->occupied) {
            slot->occupied = 1;
            slot->pid = pid;
            slot->create_time = create_time;
            slot->cpu_100ns = cpu_100ns;
            slot->io_bytes = io_bytes;
            slot->prio_mode_applied = prio_mode;
            return;
        }
        idx = (idx + 1) & (HASH_CAP - 1);
    }
}

static void reset_applied_priorities(void) {
    for (uint32_t i = 0; i < HASH_CAP; i++) {
        if (g_hist_curr[i].occupied) {
            g_hist_curr[i].prio_mode_applied = 0xFE;
        }
    }
}

static void init_cpu_topology(void) {
    g_ecore_count = 0;
    if (!g_GetSystemCpuSetInformation) return;
    ULONG ret_len = 0;
    g_GetSystemCpuSetInformation(NULL, 0, &ret_len, NULL, 0);
    if (ret_len == 0 || ret_len > sizeof(g_cpu_topo_buf)) return;
    if (!g_GetSystemCpuSetInformation(g_cpu_topo_buf, ret_len, &ret_len, NULL, 0)) return;

    uint8_t min_eff = 255;
    uint8_t max_eff = 0;
    ULONG off = 0;
    while (off + 20 <= ret_len) {
        uint32_t sz = *(const uint32_t*)(g_cpu_topo_buf + off);
        uint32_t ty = *(const uint32_t*)(g_cpu_topo_buf + off + 4);
        if (sz == 0 || off + sz > ret_len) break;
        if (ty == 0) {
            uint8_t eff = g_cpu_topo_buf[off + 18];
            if (eff < min_eff) min_eff = eff;
            if (eff > max_eff) max_eff = eff;
        }
        off += sz;
    }

    if (max_eff <= min_eff) return;

    off = 0;
    while (off + 20 <= ret_len && g_ecore_count < 64) {
        uint32_t sz = *(const uint32_t*)(g_cpu_topo_buf + off);
        uint32_t ty = *(const uint32_t*)(g_cpu_topo_buf + off + 4);
        if (sz == 0 || off + sz > ret_len) break;
        if (ty == 0 && g_cpu_topo_buf[off + 18] == min_eff) {
            uint32_t id = *(const uint32_t*)(g_cpu_topo_buf + off + 8);
            g_ecore_ids[g_ecore_count++] = id;
        }
        off += sz;
    }
}

static int query_proc_cmdline_w(uint32_t pid, const wchar_t** out_buf, size_t* out_len) {
    *out_buf = NULL;
    *out_len = 0;
    if (!g_NtQueryInformationProcess || pid == 0) return 0;

    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return 0;
    ULONG ret = 0;
    MY_NTSTATUS st = g_NtQueryInformationProcess(
        h, MY_PROCESS_COMMAND_LINE_INFORMATION,
        g_cmdline_buf, (ULONG)sizeof(g_cmdline_buf), &ret
    );
    CloseHandle(h);
    if (st != MY_STATUS_SUCCESS || ret < sizeof(MY_UNICODE_STRING)) return 0;

    const MY_UNICODE_STRING* u = (const MY_UNICODE_STRING*)g_cmdline_buf;
    if (!u->Buffer || u->Length == 0) return 0;
    const uint8_t* ptr = (const uint8_t*)u->Buffer;
    if (ptr < g_cmdline_buf || ptr + u->Length > g_cmdline_buf + sizeof(g_cmdline_buf)) return 0;

    *out_buf = (const wchar_t*)u->Buffer;
    *out_len = (size_t)u->Length / sizeof(wchar_t);
    return 1;
}

static int is_claude_electron_ui_cmd(const wchar_t* cmd, size_t len) {
    if (!cmd || len == 0) return 0;
    if (contains_wstr_ci(cmd, len, "--type=")) return 1;
    if (contains_wstr_ci(cmd, len, "--restarted-by-app")) return 1;
    if (contains_wstr_ci(cmd, len, "\\windowsapps\\claude_")) return 1;
    return 0;
}

static int is_claude_electron_ui(uint32_t pid) {
    const wchar_t* cmd = NULL;
    size_t len = 0;
    if (!query_proc_cmdline_w(pid, &cmd, &len)) return 0;
    return is_claude_electron_ui_cmd(cmd, len);
}

static int apply_process_priority(uint32_t pid, uint8_t mode) {
    HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_SET_LIMITED_INFORMATION, FALSE, pid);
    if (!h) h = OpenProcess(PROCESS_SET_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return 0;

    DWORD prio = NORMAL_PRIORITY_CLASS;
    MY_PROCESS_POWER_THROTTLING_STATE ppts;
    ppts.Version = MY_PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    ppts.ControlMask = MY_PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    ppts.StateMask = 0;

    if (mode == 0) {
        prio = BELOW_NORMAL_PRIORITY_CLASS;
        ppts.StateMask = MY_PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    } else if (mode == 2) {
        prio = ABOVE_NORMAL_PRIORITY_CLASS;
    }

    BOOL ok = SetPriorityClass(h, prio);
    if (g_SetProcessInformation) {
        g_SetProcessInformation(h, MY_PROCESS_POWER_THROTTLING_CLASS, &ppts, (DWORD)sizeof(ppts));
    }
    if (g_SetProcessDefaultCpuSets) {
        if (mode == 0 && g_ecore_count > 0) {
            g_SetProcessDefaultCpuSets(h, (const ULONG*)g_ecore_ids, (ULONG)g_ecore_count);
        } else {
            g_SetProcessDefaultCpuSets(h, NULL, 0);
        }
    }
    CloseHandle(h);
    return ok ? 1 : 0;
}

// ============================================================================
// Isolated Background Disk Worker (64 KB Stack, Non-Blocking SRWLock)
// ============================================================================

static uint8_t is_usb_volume(uint8_t letter) {
    wchar_t dev[8] = { L'\\', L'\\', L'.', L'\\', (wchar_t)letter, L':', 0 };
    HANDLE h = CreateFileW(
        dev, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, 0, NULL
    );
    if (h == INVALID_HANDLE_VALUE) return 0;

    MY_STORAGE_PROPERTY_QUERY q;
    memset(&q, 0, sizeof(q));
    uint8_t desc_buf[128];
    memset(desc_buf, 0, sizeof(desc_buf));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(
        h, MY_IOCTL_STORAGE_QUERY_PROPERTY,
        &q, (DWORD)sizeof(q),
        desc_buf, (DWORD)sizeof(desc_buf),
        &ret, NULL
    );
    CloseHandle(h);
    if (ok && ret >= 32) {
        const MY_STORAGE_DEVICE_DESCRIPTOR_HDR* hdr = (const MY_STORAGE_DEVICE_DESCRIPTOR_HDR*)desc_buf;
        if (hdr->BusType == MY_BUS_TYPE_USB) return 1;
    }
    return 0;
}

static uint8_t wake_usb_disk(uint8_t letter) {
    wchar_t dev[8] = { L'\\', L'\\', L'.', L'\\', (wchar_t)letter, L':', 0 };
    DWORD ret = 0;
    int bus_ok = 0;

    HANDLE h_dev = CreateFileW(
        dev, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, 0, NULL
    );
    if (h_dev != INVALID_HANDLE_VALUE) {
        if (DeviceIoControl(h_dev, MY_IOCTL_STORAGE_CHECK_VERIFY2, NULL, 0, NULL, 0, &ret, NULL)) {
            bus_ok = 1;
        }
        CloseHandle(h_dev);
    }

    wchar_t path[40] = {
        (wchar_t)letter, L':', L'\\',
        L'.', L'a', L'g', L'e', L'n', L't', L'_', L'w', L'a', L't', L'c', L'h', L'd', L'o', L'g',
        L'_', L'k', L'e', L'e', L'p', L'a', L'l', L'i', L'v', L'e', 0
    };
    HANDLE h_file = CreateFileW(
        path,
        GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_WRITE_THROUGH | FILE_FLAG_DELETE_ON_CLOSE,
        NULL
    );
    if (h_file != INVALID_HANDLE_VALUE) {
        static const char prefix[] = "AGENT_WATCHDOG_USB_KEEPALIVE ";
        uint8_t payload[64];
        size_t pos = 0;
        for (size_t i = 0; i < sizeof(prefix) - 1 && pos < 64; i++) {
            payload[pos++] = (uint8_t)prefix[i];
        }
        uint64_t ticks = GetTickCount64();
        char rev[24];
        size_t rlen = 0;
        if (ticks == 0) {
            rev[rlen++] = '0';
        } else {
            while (ticks > 0 && rlen < 24) {
                rev[rlen++] = (char)('0' + (ticks % 10));
                ticks /= 10;
            }
        }
        while (rlen > 0 && pos < 63) {
            payload[pos++] = (uint8_t)rev[--rlen];
        }
        while (pos < 63) {
            payload[pos++] = (uint8_t)' ';
        }
        payload[63] = (uint8_t)'\n';

        DWORD written = 0;
        BOOL wok = WriteFile(h_file, payload, (DWORD)sizeof(payload), &written, NULL);
        BOOL fok = wok && written == (DWORD)sizeof(payload) && FlushFileBuffers(h_file);
        CloseHandle(h_file);
        if (fok) return 1;
    }

    return bus_ok ? 2 : 3;
}

static void poll_disks_into(DiskSnapshot* snap, DWORD* prev_mask, int do_usb_wake) {
    DWORD mask = GetLogicalDrives();
    int mask_changed = (mask != *prev_mask);
    *prev_mask = mask;

    for (uint32_t bit = 0; bit < 26; bit++) {
        DiskSlot* slot = &snap->slots[bit];
        if ((mask & (1U << bit)) == 0) {
            slot->active = 0;
            slot->is_usb = 0;
            slot->wake_status = 0;
            continue;
        }
        uint8_t letter = (uint8_t)('A' + bit);
        wchar_t root[4] = { (wchar_t)letter, L':', L'\\', 0 };
        if (GetDriveTypeW(root) != DRIVE_FIXED) {
            slot->active = 0;
            slot->is_usb = 0;
            slot->wake_status = 0;
            continue;
        }

        if (!slot->active || mask_changed) {
            wchar_t vol_buf[64];
            DWORD serial = 0, max_comp = 0, flags = 0;
            vol_buf[0] = 0;
            if (GetVolumeInformationW(root, vol_buf, 64, &serial, &max_comp, &flags, NULL, 0)) {
                size_t l = my_wcslen(vol_buf);
                if (l > 63) l = 63;
                memcpy(slot->label, vol_buf, l * sizeof(wchar_t));
                slot->label[l] = 0;
                slot->label_len = (uint16_t)l;
            } else {
                slot->label[0] = 0;
                slot->label_len = 0;
            }
            slot->is_virtual = (uint8_t)(
                contains_wstr_ci(slot->label, slot->label_len, "google drive")
                || contains_wstr_ci(slot->label, slot->label_len, "onedrive")
                || contains_wstr_ci(slot->label, slot->label_len, "dropbox")
            );
            slot->is_usb = slot->is_virtual ? 0 : is_usb_volume(letter);
            slot->wake_status = 0;
        }

        ULARGE_INTEGER free_avail = {0}, total_bytes = {0}, total_free = {0};
        if (!GetDiskFreeSpaceExW(root, &free_avail, &total_bytes, &total_free) || total_bytes.QuadPart == 0) {
            slot->active = 0;
            slot->is_usb = 0;
            slot->wake_status = 0;
            continue;
        }

        slot->active = 1;
        slot->letter = letter;
        slot->total_bytes = total_bytes.QuadPart;
        slot->free_bytes = free_avail.QuadPart;

        uint64_t f = free_avail.QuadPart;
        uint64_t t = total_bytes.QuadPart;
        if (t > (1ULL << 44)) {
            f >>= 10;
            t >>= 10;
        }
        uint32_t bp = t ? (uint32_t)((f * 10000ULL + (t / 2)) / t) : 10000U;
        if (bp > 10000U) bp = 10000U;
        slot->free_bp = bp;
        slot->used_bp = 10000U - bp;

        if (slot->is_usb && !slot->is_virtual) {
            if (do_usb_wake) {
                slot->wake_status = wake_usb_disk(letter);
            } else if (!InterlockedCompareExchange(&g_keep_usb_awake_flag, 0, 0)) {
                slot->wake_status = 0;
            }
        } else {
            slot->wake_status = 0;
        }
    }
}

static DWORD WINAPI disk_worker_proc(LPVOID param) {
    (void)param;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    uint32_t tick = 0;
    for (;;) {
        LONG forced = InterlockedExchange(&g_force_usb_wake_flag, 0);
        LONG keep_on = InterlockedCompareExchange(&g_keep_usb_awake_flag, 0, 0);
        int do_wake = (forced != 0) || (keep_on != 0 && (tick % 2 == 0));

        poll_disks_into(&g_worker_disks, &g_worker_prev_mask, do_wake);
        AcquireSRWLockExclusive(&g_disk_lock);
        memcpy(&g_shared_disks, &g_worker_disks, sizeof(g_shared_disks));
        ReleaseSRWLockExclusive(&g_disk_lock);

        if (g_disk_wake_event) {
            WaitForSingleObject(g_disk_wake_event, 30000);
        } else {
            Sleep(30000);
        }
        tick++;
    }
}

// ============================================================================
// Sampler Initialization & Per-Tick Update
// ============================================================================

static uint64_t filetime_to_u64(FILETIME ft) {
    return (((uint64_t)ft.dwHighDateTime) << 32) | (uint64_t)ft.dwLowDateTime;
}

static void sampler_init(void) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    g_num_cpus = si.dwNumberOfProcessors > 0 ? si.dwNumberOfProcessors : 1;
    g_self_pid = GetCurrentProcessId();

    FILETIME idle = {0}, kernel = {0}, user = {0};
    GetSystemTimes(&idle, &kernel, &user);
    g_prev_sys_idle = filetime_to_u64(idle);
    g_prev_sys_kernel = filetime_to_u64(kernel);
    g_prev_sys_user = filetime_to_u64(user);
    g_prev_tick_ms = GetTickCount64();

    // Start compact at 256 KB; expands cleanly if needed
    g_nt_cap = 256 * 1024;
    g_nt_buf = (uint8_t*)VirtualAlloc(NULL, g_nt_cap, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_nt_buf) g_nt_cap = 0;
}

static void sampler_free(void) {
    if (g_nt_buf) {
        VirtualFree(g_nt_buf, 0, MEM_RELEASE);
        g_nt_buf = NULL;
        g_nt_cap = 0;
    }
}

static size_t query_processes_inplace(void) {
    if (!g_nt_buf || !g_NtQuerySystemInformation) return 0;

    for (;;) {
        ULONG ret_len = 0;
        MY_NTSTATUS st = g_NtQuerySystemInformation(
            MY_SYSTEM_PROCESS_INFORMATION_CLASS,
            g_nt_buf,
            (ULONG)g_nt_cap,
            &ret_len
        );
        if (st == MY_STATUS_INFO_LENGTH_MISMATCH) {
            size_t needed = (size_t)ret_len + 64 * 1024;
            size_t next_cap = g_nt_cap * 2;
            if (needed > next_cap) next_cap = needed;
            uint8_t* next_ptr = (uint8_t*)VirtualAlloc(NULL, next_cap, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (!next_ptr) {
                // OOM guard: preserve existing buffer and skip tick safely
                return 0;
            }
            VirtualFree(g_nt_buf, 0, MEM_RELEASE);
            g_nt_buf = next_ptr;
            g_nt_cap = next_cap;
            continue;
        }
        if (st != MY_STATUS_SUCCESS) {
            return 0;
        }
        break;
    }

    size_t count = 0;
    size_t offset = 0;
    memset(g_pid_map, 0, sizeof(g_pid_map));

    while (offset + sizeof(MY_SYSTEM_PROCESS_INFORMATION) <= g_nt_cap && count < MAX_PROCS) {
        const MY_SYSTEM_PROCESS_INFORMATION* e = (const MY_SYSTEM_PROCESS_INFORMATION*)(g_nt_buf + offset);
        uint32_t pid = (uint32_t)e->UniqueProcessId;
        uint32_t ppid = (uint32_t)e->InheritedFromUniqueProcessId;

        ProcKind kind = KIND_OTHER;
        if (e->ImageName.Length > 0 && e->ImageName.Buffer != NULL) {
            size_t char_len = (size_t)e->ImageName.Length / 2;
            kind = classify_u16_name(e->ImageName.Buffer, char_len);
        }

        int64_t r_xfer = e->ReadTransferCount > 0 ? e->ReadTransferCount : 0;
        int64_t w_xfer = e->WriteTransferCount > 0 ? e->WriteTransferCount : 0;

        g_procs[count].pid = pid;
        g_procs[count].ppid = ppid;
        g_procs[count].create_time = e->CreateTime;
        g_procs[count].cpu_100ns = e->UserTime + e->KernelTime;
        g_procs[count].private_bytes = (uint64_t)e->PagefileUsage;
        g_procs[count].working_set = (uint64_t)e->WorkingSetSize;
        g_procs[count].io_bytes = (uint64_t)r_xfer + (uint64_t)w_xfer;
        g_procs[count].kind = kind;

        pid_map_insert(pid, (uint16_t)count);
        count++;

        if (e->NextEntryOffset == 0) break;
        size_t next_off = offset + (size_t)e->NextEntryOffset;
        if (next_off <= offset) break;
        offset = next_off;
    }
    return count;
}

static void sample_global_inplace(void) {
    MEMORYSTATUSEX mem;
    memset(&mem, 0, sizeof(mem));
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);

    FILETIME idle = {0}, kernel = {0}, user = {0};
    GetSystemTimes(&idle, &kernel, &user);

    uint64_t idle_now = filetime_to_u64(idle);
    uint64_t kernel_now = filetime_to_u64(kernel);
    uint64_t user_now = filetime_to_u64(user);

    uint64_t d_idle = idle_now >= g_prev_sys_idle ? idle_now - g_prev_sys_idle : 0;
    uint64_t d_kernel = kernel_now >= g_prev_sys_kernel ? kernel_now - g_prev_sys_kernel : 0;
    uint64_t d_user = user_now >= g_prev_sys_user ? user_now - g_prev_sys_user : 0;

    g_prev_sys_idle = idle_now;
    g_prev_sys_kernel = kernel_now;
    g_prev_sys_user = user_now;

    uint64_t d_total = d_kernel + d_user;
    if (d_total > 0) {
        uint64_t busy = d_total > d_idle ? (d_total - d_idle) : 0;
        uint64_t tenths = (busy * 1000ULL + (d_total / 2)) / d_total;
        g_cpu_tenths = tenths > 1000ULL ? 1000ULL : tenths;
    } else {
        g_cpu_tenths = 0;
    }

    if (TryAcquireSRWLockShared(&g_disk_lock)) {
        memcpy(&g_last_disks, &g_shared_disks, sizeof(g_last_disks));
        ReleaseSRWLockShared(&g_disk_lock);
    }

    g_ram_load_pct = mem.dwMemoryLoad;
    g_ram_total_bytes = mem.ullTotalPhys;
    g_ram_used_bytes = mem.ullTotalPhys >= mem.ullAvailPhys ? (mem.ullTotalPhys - mem.ullAvailPhys) : 0;
}

static void sampler_tick(void) {
    uint64_t now_ms = GetTickCount64();
    uint64_t elapsed_ms = now_ms >= g_prev_tick_ms ? (now_ms - g_prev_tick_ms) : 0;
    g_prev_tick_ms = now_ms;

    sample_global_inplace();
    size_t count = query_processes_inplace();
    g_last_proc_count = count;
    if (count == 0) return;

    memset(g_hist_next, 0, sizeof(g_hist_a));
    memset(g_buckets, 0, sizeof(g_buckets));

    uint64_t d_cpu_sum[4] = {0, 0, 0, 0};
    uint64_t d_io_sum[4] = {0, 0, 0, 0};

    for (size_t idx = 0; idx < count; idx++) {
        const ProcSlot* p = &g_procs[idx];
        int64_t prev_cpu = 0;
        uint64_t prev_io = 0;
        uint8_t prev_prio = 0xFF;
        int had_hist = hist_lookup(p->pid, p->create_time, &prev_cpu, &prev_io, &prev_prio);
        uint8_t next_prio = had_hist ? prev_prio : 0xFF;

        if (p->pid == 0 || p->pid == 4 || p->pid == g_self_pid) {
            hist_insert_next(p->pid, p->create_time, p->cpu_100ns, p->io_bytes, next_prio);
            continue;
        }

        size_t chain[64];
        uint32_t visited_pids[64];
        size_t chain_len = 0;
        size_t cur_idx = idx;

        while (chain_len < 64) {
            const ProcSlot* cur = &g_procs[cur_idx];
            int seen = 0;
            for (size_t v = 0; v < chain_len; v++) {
                if (visited_pids[v] == cur->pid) {
                    seen = 1;
                    break;
                }
            }
            if (seen) break;

            visited_pids[chain_len] = cur->pid;
            chain[chain_len++] = cur_idx;

            if (cur->ppid == 0 || cur->ppid == 4 || cur->ppid == cur->pid) break;
            int parent_idx = pid_map_lookup(cur->ppid);
            if (parent_idx >= 0 && g_procs[parent_idx].create_time <= cur->create_time) {
                cur_idx = (size_t)parent_idx;
            } else {
                break;
            }
        }

        int chosen = -1;
        for (size_t c = 0; c < chain_len; c++) {
            if (g_procs[chain[c]].kind == KIND_WSL) {
                chosen = BUCKET_WSL;
                break;
            }
        }
        if (chosen < 0) {
            for (size_t c = 0; c < chain_len; c++) {
                ProcKind k = g_procs[chain[c]].kind;
                if (k == KIND_AGY_ROOT) { chosen = BUCKET_AGY; break; }
                if (k == KIND_CLAUDE_ROOT) { chosen = BUCKET_CLAUDE; break; }
            }
        }
        if (chosen < 0) {
            for (size_t c = 0; c < chain_len; c++) {
                if (g_procs[chain[c]].kind == KIND_TERM_ROOT) {
                    chosen = BUCKET_TERM;
                    break;
                }
            }
        }

        if (chosen >= 0) {
            BucketStats* b = &g_buckets[chosen];
            b->proc_count++;
            b->private_bytes += p->private_bytes;
            b->working_set += p->working_set;
            b->io_bytes += p->io_bytes;

            if (b->pid_len < MAX_KILL_PIDS) {
                b->pids[b->pid_len++] = p->pid;
            }
            if (chosen == BUCKET_AGY && p->kind != KIND_AGY_ROOT) {
                b->agy_child_bytes += p->private_bytes;
                if (b->agy_child_len < MAX_KILL_PIDS) {
                    b->agy_child_pids[b->agy_child_len++] = p->pid;
                }
            }

            if (had_hist) {
                if (p->cpu_100ns > prev_cpu) {
                    d_cpu_sum[chosen] += (uint64_t)(p->cpu_100ns - prev_cpu);
                }
                if (p->io_bytes > prev_io) {
                    d_io_sum[chosen] += (p->io_bytes - prev_io);
                }
            }

            if (chosen == BUCKET_AGY || chosen == BUCKET_CLAUDE) {
                uint8_t desired = (chosen == BUCKET_AGY) ? g_cfg.agy_prio_mode : g_cfg.claude_prio_mode;
                if (next_prio != desired) {
                    if (next_prio == 0xFF && desired == 1) {
                        next_prio = 1;
                    } else if (desired == 0 && (
                        (chosen == BUCKET_AGY && p->kind == KIND_AGY_ROOT)
                        || (chosen == BUCKET_CLAUDE && p->kind == KIND_CLAUDE_ROOT && is_claude_electron_ui(p->pid))
                    )) {
                        // In Low mode, keep interactive GUI windows responsive
                        next_prio = 0;
                    } else {
                        if (apply_process_priority(p->pid, desired)) {
                            next_prio = desired;
                        } else if (next_prio == 0xFE) {
                            next_prio = desired;
                        }
                    }
                }
            }
        }
        hist_insert_next(p->pid, p->create_time, p->cpu_100ns, p->io_bytes, next_prio);
    }

    if (elapsed_ms > 0) {
        uint64_t denom = elapsed_ms * 10000ULL * (uint64_t)g_num_cpus;
        for (int i = 0; i < 4; i++) {
            if (denom > 0) {
                g_buckets[i].cpu_tenths = (d_cpu_sum[i] * 1000ULL + (denom / 2)) / denom;
            }
            g_buckets[i].io_rate_bps = (d_io_sum[i] * 1000ULL) / elapsed_ms;
        }
    }

    HistSlot* tmp = g_hist_curr;
    g_hist_curr = g_hist_next;
    g_hist_next = tmp;
    update_surge_detector(now_ms);
}

static void get_surge_params(uint32_t sens, uint64_t* out_floor_bps, uint64_t* out_min_bytes) {
    switch (sens) {
        case 0: // Sensitive
            *out_floor_bps = 100ULL << 20;
            *out_min_bytes = 400ULL << 20;
            break;
        case 2: // Relaxed
            *out_floor_bps = 400ULL << 20;
            *out_min_bytes = 1500ULL << 20;
            break;
        case 3: // Test
            *out_floor_bps = 20ULL << 20;
            *out_min_bytes = 80ULL << 20;
            break;
        default: // 1: Normal
            *out_floor_bps = 200ULL << 20;
            *out_min_bytes = 800ULL << 20;
            break;
    }
}

static void clear_family_surge(int idx) {
    if (idx < 0 || idx >= 4) return;
    FamilySurgeState* s = &g_surge[idx];
    s->is_surging = 0;
    s->hold_ticks = 0;
    s->streak = 0;
    s->surge_rate_bps = 0;
    s->surge_base_bytes = 0;
    s->surge_peak_bytes = 0;
}

static void update_surge_detector(uint64_t now_ms) {
    if (g_surge_last_ms != 0 && now_ms >= g_surge_last_ms && (now_ms - g_surge_last_ms) < 1500ULL) {
        for (int i = 0; i < 4; i++) {
            if (g_surge[i].is_surging && g_buckets[i].proc_count == 0) {
                clear_family_surge(i);
            }
        }
        return;
    }

    uint64_t dt_ms = (g_surge_last_ms != 0 && now_ms > g_surge_last_ms) ? (now_ms - g_surge_last_ms) : 2000ULL;
    g_surge_last_ms = now_ms;

    uint64_t floor_bps = 0;
    uint64_t min_surge_bytes = 0;
    get_surge_params(g_cfg.surge_sensitivity, &floor_bps, &min_surge_bytes);

    for (int i = 0; i < 4; i++) {
        FamilySurgeState* s = &g_surge[i];
        uint64_t cur = g_buckets[i].private_bytes;

        if (!s->initialized) {
            for (int k = 0; k < SURGE_RING_LEN; k++) {
                s->ring_bytes[k] = cur;
                s->ring_ms[k] = now_ms;
            }
            s->head = 0;
            s->samples_seen = 1;
            s->initialized = 1;
            continue;
        }

        uint64_t prev = s->ring_bytes[s->head];
        uint64_t delta_bytes = (cur > prev) ? (cur - prev) : 0ULL;
        uint64_t rate_bps = (delta_bytes * 1000ULL) / dt_ms;
        s->last_rate_bps = rate_bps;

        uint8_t oldest = (uint8_t)((s->head + 1) % SURGE_RING_LEN);
        uint64_t win_base = s->ring_bytes[oldest];
        uint64_t win_delta = (cur > win_base) ? (cur - win_base) : 0ULL;
        s->ring_bytes[oldest] = cur;
        s->ring_ms[oldest] = now_ms;
        s->head = oldest;
        if (s->samples_seen < SURGE_RING_LEN) {
            s->samples_seen++;
        }

        uint64_t dyn = s->ema_rate_bps * 4ULL;
        uint64_t trigger_bps = (dyn > floor_bps) ? dyn : floor_bps;
        int fast_tick = (rate_bps >= trigger_bps);

        if (fast_tick) {
            if (s->streak < 255) s->streak++;
        } else {
            s->streak = 0;
        }

        if (!fast_tick && !s->is_surging) {
            s->ema_rate_bps = (s->ema_rate_bps * 15ULL + rate_bps) >> 4;
        }

        if (s->samples_seen >= 2) {
            int sustained_surge = (s->streak >= 2 && win_delta >= min_surge_bytes);
            int extreme_burst = (rate_bps >= trigger_bps * 3ULL && delta_bytes >= min_surge_bytes);

            if (sustained_surge || extreme_burst) {
                if (!s->is_surging) {
                    s->surge_base_bytes = win_base;
                    s->surge_peak_bytes = cur;
                    s->surge_rate_bps = rate_bps;
                } else {
                    if (cur > s->surge_peak_bytes) s->surge_peak_bytes = cur;
                    if (rate_bps > s->surge_rate_bps) s->surge_rate_bps = rate_bps;
                }
                s->is_surging = 1;
                s->hold_ticks = 5;
            } else if (s->is_surging) {
                uint64_t rise = (s->surge_peak_bytes > s->surge_base_bytes)
                    ? (s->surge_peak_bytes - s->surge_base_bytes)
                    : 0ULL;
                if (g_buckets[i].proc_count == 0 || (rise > 0 && cur + (rise / 4ULL) <= s->surge_peak_bytes)) {
                    clear_family_surge(i);
                } else if (s->hold_ticks > 0) {
                    s->hold_ticks--;
                    if (s->hold_ticks == 0) {
                        clear_family_surge(i);
                    }
                }
            }
        }
    }
}

// ============================================================================
// Registry Persistence (Preferences + Autorun + Windows 11 Tray Promotion)
// ============================================================================

static int reg_read_dword(HKEY hkey, const wchar_t* name, uint32_t* out_val) {
    uint32_t val = 0;
    DWORD cb = sizeof(uint32_t);
    DWORD ty = 0;
    if (RegQueryValueExW(hkey, name, NULL, &ty, (BYTE*)&val, &cb) == ERROR_SUCCESS
        && ty == REG_DWORD && cb == sizeof(uint32_t)) {
        *out_val = val;
        return 1;
    }
    return 0;
}

static void reg_write_dword(HKEY hkey, const wchar_t* name, uint32_t val) {
    RegSetValueExW(hkey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(uint32_t));
}

static void cfg_set_defaults(AlertConfig* cfg) {
    cfg->surge_sensitivity = 1;
    cfg->cpu_red_pct = 85;
    cfg->ram_red_pct = 85;
    cfg->disk_orange_free_pct = 20;
    cfg->ignore_virtual_disks = 1;
    cfg->keep_usb_awake = 1;
    cfg->auto_stop_model_fallback = 1;
    cfg->agy_prio_mode = 1;
    cfg->claude_prio_mode = 1;
}

static void cfg_load_from_registry(AlertConfig* cfg) {
    cfg_set_defaults(cfg);
    HKEY hkey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\AgentWatchdog", 0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS) {
        return;
    }
    uint32_t v = 0;
    if (reg_read_dword(hkey, L"SurgeSensitivity", &v) && v <= 3) cfg->surge_sensitivity = v;
    if (reg_read_dword(hkey, L"CpuRedPct", &v) && v >= 5 && v <= 100) cfg->cpu_red_pct = v;
    if (reg_read_dword(hkey, L"RamRedPct", &v) && v >= 5 && v <= 100) cfg->ram_red_pct = v;
    if (reg_read_dword(hkey, L"DiskOrangeFreePct", &v) && v >= 1 && v <= 95) cfg->disk_orange_free_pct = v;
    if (reg_read_dword(hkey, L"IgnoreVirtualDisks", &v)) cfg->ignore_virtual_disks = (v != 0) ? 1 : 0;
    if (reg_read_dword(hkey, L"KeepUsbAwake", &v)) cfg->keep_usb_awake = (v != 0) ? 1 : 0;
    if (reg_read_dword(hkey, L"AutoStopModelFallback", &v)) cfg->auto_stop_model_fallback = (v != 0) ? 1 : 0;
    if (reg_read_dword(hkey, L"AgyPrioMode", &v) && v <= 2) cfg->agy_prio_mode = (uint8_t)v;
    if (reg_read_dword(hkey, L"ClaudePrioMode", &v) && v <= 2) cfg->claude_prio_mode = (uint8_t)v;
    RegCloseKey(hkey);
}

static void cfg_save_to_registry(const AlertConfig* cfg) {
    HKEY hkey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\AgentWatchdog", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hkey, NULL) != ERROR_SUCCESS) {
        return;
    }
    reg_write_dword(hkey, L"SurgeSensitivity", cfg->surge_sensitivity);
    reg_write_dword(hkey, L"CpuRedPct", cfg->cpu_red_pct);
    reg_write_dword(hkey, L"RamRedPct", cfg->ram_red_pct);
    reg_write_dword(hkey, L"DiskOrangeFreePct", cfg->disk_orange_free_pct);
    reg_write_dword(hkey, L"IgnoreVirtualDisks", cfg->ignore_virtual_disks ? 1U : 0U);
    reg_write_dword(hkey, L"KeepUsbAwake", cfg->keep_usb_awake ? 1U : 0U);
    reg_write_dword(hkey, L"AutoStopModelFallback", cfg->auto_stop_model_fallback ? 1U : 0U);
    reg_write_dword(hkey, L"AgyPrioMode", (uint32_t)cfg->agy_prio_mode);
    reg_write_dword(hkey, L"ClaudePrioMode", (uint32_t)cfg->claude_prio_mode);
    RegCloseKey(hkey);
}

static size_t get_current_exe_path(wchar_t* buf, size_t cap) {
    DWORD len = GetModuleFileNameW(NULL, buf, (DWORD)cap);
    if (len == 0 || len >= cap) {
        buf[0] = 0;
        return 0;
    }
    return (size_t)len;
}

static int is_autorun_enabled(void) {
    size_t exe_len = get_current_exe_path(g_wide_path, 512);
    if (exe_len == 0) return 0;

    WBuf wb;
    wb_init(&wb, g_wide_tmp, 520);
    wb_ch(&wb, L'"');
    wb_wstr_n(&wb, g_wide_path, exe_len);
    wb_ch(&wb, L'"');

    HKEY hkey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS) {
        return 0;
    }
    DWORD cb = (DWORD)sizeof(g_wide_line);
    DWORD ty = 0;
    LSTATUS rc = RegQueryValueExW(hkey, L"AgentWatchdog", NULL, &ty, (BYTE*)g_wide_line, &cb);
    RegCloseKey(hkey);
    if (rc != ERROR_SUCCESS || ty != REG_SZ || cb < 2) return 0;

    size_t u16_len = cb / sizeof(wchar_t);
    if (u16_len >= 512) u16_len = 511;
    g_wide_line[u16_len] = 0;
    return eq_wstr_ci(g_wide_line, g_wide_tmp) || eq_wstr_ci(g_wide_line, g_wide_path);
}

static void set_autorun_enabled(int enable) {
    HKEY hkey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                        0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hkey, NULL) != ERROR_SUCCESS) {
        return;
    }
    if (enable) {
        size_t exe_len = get_current_exe_path(g_wide_path, 512);
        if (exe_len > 0) {
            WBuf wb;
            wb_init(&wb, g_wide_tmp, 520);
            wb_ch(&wb, L'"');
            wb_wstr_n(&wb, g_wide_path, exe_len);
            wb_ch(&wb, L'"');
            RegSetValueExW(hkey, L"AgentWatchdog", 0, REG_SZ,
                           (const BYTE*)g_wide_tmp, (DWORD)((wb.len + 1) * sizeof(wchar_t)));
        }
    } else {
        RegDeleteValueW(hkey, L"AgentWatchdog");
    }
    RegCloseKey(hkey);
}

static void ensure_tray_icon_promoted(size_t* out_matched, int* out_updated) {
    *out_matched = 0;
    *out_updated = 0;

    size_t exe_len = get_current_exe_path(g_wide_path, 512);
    if (exe_len == 0) return;

    HKEY h_root = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\NotifyIconSettings", 0, KEY_READ, &h_root) != ERROR_SUCCESS) {
        return;
    }

    DWORD index = 0;
    for (;;) {
        wchar_t sub_name[128];
        DWORD sub_len = 128;
        if (RegEnumKeyExW(h_root, index++, sub_name, &sub_len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) {
            break;
        }
        HKEY h_sub = NULL;
        if (RegOpenKeyExW(h_root, sub_name, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, &h_sub) != ERROR_SUCCESS) {
            continue;
        }
        DWORD cb = (DWORD)sizeof(g_wide_tmp);
        DWORD ty = 0;
        if (RegQueryValueExW(h_sub, L"ExecutablePath", NULL, &ty, (BYTE*)g_wide_tmp, &cb) == ERROR_SUCCESS && ty == REG_SZ) {
            size_t len = cb / sizeof(wchar_t);
            if (len >= 520) len = 519;
            g_wide_tmp[len] = 0;
            size_t actual_len = my_wcslen(g_wide_tmp);

            int path_match = 0;
            if (actual_len > 0 && g_wide_tmp[0] == L'{') {
                size_t k = 1;
                while (k < actual_len && g_wide_tmp[k] != L'}') k++;
                if (k + 1 < actual_len && g_wide_tmp[k] == L'}' && g_wide_tmp[k + 1] == L'\\') {
                    size_t tail_len = actual_len - (k + 1);
                    path_match = ends_with_wstr_ci(g_wide_path, exe_len, g_wide_tmp + k + 1, tail_len);
                }
            } else {
                path_match = eq_wstr_ci(g_wide_tmp, g_wide_path);
            }

            if (path_match) {
                uint32_t uid = 0;
                int has_uid = reg_read_dword(h_sub, L"UID", &uid);
                if (!has_uid || uid == ID_TRAY_MAIN) {
                    (*out_matched)++;
                    uint32_t promoted = 0;
                    if (!reg_read_dword(h_sub, L"IsPromoted", &promoted) || promoted != 1) {
                        reg_write_dword(h_sub, L"IsPromoted", 1);
                        *out_updated = 1;
                    }
                }
            }
        }
        RegCloseKey(h_sub);
    }
    RegCloseKey(h_root);
}

// ============================================================================
// High-Contrast Monochrome Icon + Red/Orange Global Alert Backgrounds
// ============================================================================

static COLORREF colorref_from_rgb(uint32_t rgb) {
    return RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

static void draw_pixel_glyph(uint32_t* pixels, int w, int h, int ox, int oy, int scale, char ch, uint32_t rgb) {
    static const uint8_t glyph_a[5] = { 0x0E, 0x11, 0x1F, 0x11, 0x11 };
    static const uint8_t glyph_c[5] = { 0x0E, 0x11, 0x10, 0x11, 0x0E };
    const uint8_t* rows = (ch == 'A') ? glyph_a : glyph_c;

    for (int ry = 0; ry < 5; ry++) {
        uint8_t mask = rows[ry];
        for (int rx = 0; rx < 5; rx++) {
            if ((mask & (1 << (4 - rx))) != 0) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        int px = ox + rx * scale + sx;
                        int py = oy + ry * scale + sy;
                        if (px >= 0 && px < w && py >= 0 && py < h) {
                            pixels[py * w + px] = 0xFF000000U | rgb;
                        }
                    }
                }
            }
        }
    }
}

static HICON render_monochrome_icon(
    const wchar_t* top_w, int top_len,
    const wchar_t* bot_w, int bot_len,
    GlobalAlertLevel alert
) {
    int w = g_icon_size;
    if (w < 32) w = 32;
    if (w > 64) w = 64;
    int h = w;
    int half = h / 2;

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC hdc_screen = GetDC(NULL);
    HDC hdc_mem = CreateCompatibleDC(hdc_screen);
    uint32_t* pixels = NULL;
    HBITMAP hbm_color = CreateDIBSection(hdc_screen, &bmi, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
    if (!hbm_color || !pixels) {
        if (hbm_color) DeleteObject(hbm_color);
        DeleteDC(hdc_mem);
        ReleaseDC(NULL, hdc_screen);
        return NULL;
    }

    uint32_t bg_col = 0x151922, border_col = 0x475569, div_col = 0x293244, text_col = 0xF1F5F9;
    if (alert == ALERT_RED_SYSTEM) {
        bg_col = 0xDC2626; border_col = 0xFCA5A5; div_col = 0x991B1B; text_col = 0xFFFFFF;
    } else if (alert == ALERT_ORANGE_DISK) {
        bg_col = 0xD97706; border_col = 0xFDBA74; div_col = 0x92400E; text_col = 0xFFFFFF;
    }

    int pixel_count = w * h;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = y * w + x;
            int is_corner = (x == 0 || x == w - 1) && (y == 0 || y == h - 1);
            if (is_corner) {
                pixels[idx] = 0x00000000U;
                g_inside_mask[idx] = 0;
                continue;
            }
            g_inside_mask[idx] = 1;
            int is_border = (x == 0 || x == w - 1 || y == 0 || y == h - 1);
            uint32_t col = is_border ? border_col : (y == half ? div_col : bg_col);
            pixels[idx] = 0xFF000000U | col;
        }
    }

    int scale = w / 32;
    if (scale < 1) scale = 1;
    int glyph_x = 3 * scale;
    int top_gy = (half - 5 * scale) / 2 + 1;
    int bot_gy = half + (h - half - 5 * scale) / 2 - 1;
    uint32_t glyph_col = (alert == ALERT_NORMAL) ? 0x94A3B8U : 0xFFFFFFU;

    draw_pixel_glyph(pixels, w, h, glyph_x, top_gy, scale, 'A', glyph_col);
    draw_pixel_glyph(pixels, w, h, glyph_x, bot_gy, scale, 'C', glyph_col);

    HGDIOBJ old_bmp = SelectObject(hdc_mem, hbm_color);
    HGDIOBJ old_font = SelectObject(hdc_mem, g_font);
    SetBkMode(hdc_mem, TRANSPARENT);
    SetTextColor(hdc_mem, colorref_from_rgb(text_col));

    int text_left = 9 * scale;
    RECT rc_top = { text_left, 1, w - 2 * scale, half };
    RECT rc_bot = { text_left, half, w - 2 * scale, h - 1 };

    DrawTextW(hdc_mem, top_w, top_len, &rc_top, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    DrawTextW(hdc_mem, bot_w, bot_len, &rc_bot, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(hdc_mem, old_font);
    SelectObject(hdc_mem, old_bmp);

    for (int i = 0; i < pixel_count; i++) {
        pixels[i] = g_inside_mask[i] ? (pixels[i] | 0xFF000000U) : 0x00000000U;
    }

    int stride_bytes = ((w + 15) / 16) * 2;
    memset(g_mask_bits, 0, sizeof(g_mask_bits));
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (!g_inside_mask[y * w + x]) {
                int byte_idx = y * stride_bytes + (x / 8);
                int bit = 7 - (x % 8);
                g_mask_bits[byte_idx] |= (uint8_t)(1 << bit);
            }
        }
    }

    HBITMAP hbm_mask = CreateBitmap(w, h, 1, 1, g_mask_bits);
    ICONINFO ii;
    ii.fIcon = TRUE;
    ii.xHotspot = 0;
    ii.yHotspot = 0;
    ii.hbmMask = hbm_mask;
    ii.hbmColor = hbm_color;
    HICON hicon = CreateIconIndirect(&ii);

    DeleteObject(hbm_mask);
    DeleteObject(hbm_color);
    DeleteDC(hdc_mem);
    ReleaseDC(NULL, hdc_screen);
    return hicon;
}

// ============================================================================
// Alerts, Tooltip, Kill Switch, Details Menu & Snapshot Export
// ============================================================================

static AlertEval evaluate_alerts(void) {
    AlertEval ev;
    memset(&ev, 0, sizeof(ev));

    int any_fam_surge = 0;
    for (int i = 0; i < 4; i++) {
        if (g_surge[i].is_surging) {
            any_fam_surge = 1;
            break;
        }
    }

    ev.surge_red = (uint8_t)any_fam_surge;
    ev.global_red = (uint8_t)(
        g_cpu_tenths >= (uint64_t)g_cfg.cpu_red_pct * 10ULL
        || g_ram_load_pct >= g_cfg.ram_red_pct
        || any_fam_surge
    );

    uint32_t orange_bp = g_cfg.disk_orange_free_pct * 100U;
    for (int i = 0; i < 26; i++) {
        const DiskSlot* d = &g_last_disks.slots[i];
        if (!d->active) continue;
        if (g_cfg.ignore_virtual_disks && d->is_virtual) continue;
        if (d->free_bp <= orange_bp) {
            ev.disk_orange = 1;
        }
        if (!ev.has_fullest || d->free_bp < ev.fullest_disk.free_bp) {
            ev.has_fullest = 1;
            ev.fullest_disk = *d;
        }
    }

    if (ev.global_red) ev.level = ALERT_RED_SYSTEM;
    else if (ev.disk_orange) ev.level = ALERT_ORANGE_DISK;
    else ev.level = ALERT_NORMAL;
    return ev;
}

static void format_tooltip_buf(const AlertEval* ev, wchar_t dst[128]) {
    const BucketStats* agy = &g_buckets[BUCKET_AGY];
    const BucketStats* cld = &g_buckets[BUCKET_CLAUDE];
    const BucketStats* trm = &g_buckets[BUCKET_TERM];
    const BucketStats* wsl = &g_buckets[BUCKET_WSL];

    WBuf wb;
    wb_init(&wb, dst, 128);
    const wchar_t* tag = (ev->level == ALERT_RED_SYSTEM) ? L"[RED] "
        : (ev->level == ALERT_ORANGE_DISK ? L"[DSK] " : L"Sys   ");

    uint64_t cpu_round = (g_cpu_tenths + 5) / 10;
    uint64_t ram_used_g = (g_ram_used_bytes + (1ULL << 29)) >> 30;

    wb_wstr(&wb, tag);
    wb_wstr(&wb, L"CPU ");
    wb_u64_pad(&wb, cpu_round, 2, L'\x2007');
    wb_wstr(&wb, L"% | RAM ");
    wb_u64(&wb, g_ram_load_pct);
    wb_wstr(&wb, L"% (");
    wb_u64(&wb, ram_used_g);
    wb_wstr(&wb, L"G)\nAgent ");
    wb_wstr(&wb, L"AGY ");
    wb_compact_mem(&wb, agy->private_bytes, agy->proc_count, 4);
    wb_wstr(&wb, L" | CLD ");
    wb_compact_mem(&wb, cld->private_bytes, cld->proc_count, 0);
    wb_wstr(&wb, L"\nShell ");
    wb_wstr(&wb, L"TRM ");
    wb_compact_mem(&wb, trm->private_bytes, trm->proc_count, 4);
    wb_wstr(&wb, L" | WSL ");
    wb_compact_mem(&wb, wsl->private_bytes, wsl->proc_count, 0);
    wb_wstr(&wb, L"\nDisk  ");

    if (ev->has_fullest) {
        uint64_t used_round = ((uint64_t)ev->fullest_disk.used_bp + 50) / 100;
        uint64_t free_g = (ev->fullest_disk.free_bytes + (1ULL << 29)) >> 30;
        wb_ch(&wb, (wchar_t)ev->fullest_disk.letter);
        wb_wstr(&wb, L": ");
        wb_u64_pad(&wb, used_round, 2, L'\x2007');
        wb_wstr(&wb, L"% | Free ");
        wb_u64(&wb, free_g);
        wb_ch(&wb, L'G');
    } else {
        wb_wstr(&wb, L"--");
    }
}

static HICON build_live_icon(const AlertEval* ev) {
    wchar_t top_w[16], bot_w[16];
    WBuf wt, wb;
    wb_init(&wt, top_w, 16);
    wb_init(&wb, bot_w, 16);
    wb_icon_gb(&wt, g_buckets[BUCKET_AGY].private_bytes, g_buckets[BUCKET_AGY].proc_count);
    wb_icon_gb(&wb, g_buckets[BUCKET_CLAUDE].private_bytes, g_buckets[BUCKET_CLAUDE].proc_count);
    return render_monochrome_icon(top_w, (int)wt.len, bot_w, (int)wb.len, ev->level);
}

static void make_nid(NOTIFYICONDATAW* nid, const AlertEval* ev, HICON hicon) {
    memset(nid, 0, sizeof(*nid));
    nid->cbSize = sizeof(NOTIFYICONDATAW);
    nid->hWnd = g_hwnd;
    nid->uID = ID_TRAY_MAIN;
    nid->uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid->uCallbackMessage = WM_TRAY_ICON;
    nid->hIcon = hicon;
    format_tooltip_buf(ev, nid->szTip);
}

static void register_tray_icon(void) {
    g_tray_promoted_ok = 0;
    g_tray_promote_checks = 0;

    AlertEval ev = evaluate_alerts();
    HICON new_icon = build_live_icon(&ev);
    HICON old_icon = g_hicon;
    g_hicon = new_icon;

    NOTIFYICONDATAW nid;
    make_nid(&nid, &ev, g_hicon);

    size_t matched_before = 0;
    int updated_before = 0;
    ensure_tray_icon_promoted(&matched_before, &updated_before);
    if (updated_before) {
        SendNotifyMessageW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"TraySettings");
    }

    Shell_NotifyIconW(NIM_ADD, &nid);

    if (matched_before > 0 && !updated_before) {
        g_tray_promoted_ok = 1;
    } else {
        for (int attempt = 0; attempt < 12; attempt++) {
            Sleep(100);
            size_t m = 0;
            int u = 0;
            ensure_tray_icon_promoted(&m, &u);
            if (m >= 1) {
                if (u || updated_before) {
                    SendNotifyMessageW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"TraySettings");
                    Sleep(50);
                    Shell_NotifyIconW(NIM_DELETE, &nid);
                    Shell_NotifyIconW(NIM_ADD, &nid);
                }
                g_tray_promoted_ok = 1;
                break;
            }
        }
    }

    if (old_icon) DestroyIcon(old_icon);
}

static void refresh_and_update(void) {
    sampler_tick();
    AlertEval ev = evaluate_alerts();
    HICON new_icon = build_live_icon(&ev);
    HICON old_icon = g_hicon;
    g_hicon = new_icon;

    NOTIFYICONDATAW nid;
    make_nid(&nid, &ev, g_hicon);
    Shell_NotifyIconW(NIM_MODIFY, &nid);

    if (!g_tray_promoted_ok && g_tray_promote_checks < 5) {
        g_tray_promote_checks++;
        size_t m = 0;
        int u = 0;
        ensure_tray_icon_promoted(&m, &u);
        if (m >= 1) {
            g_tray_promoted_ok = 1;
            if (u) {
                SendNotifyMessageW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"TraySettings");
                Sleep(50);
                Shell_NotifyIconW(NIM_DELETE, &nid);
                Shell_NotifyIconW(NIM_ADD, &nid);
            }
        }
    }

    if (old_icon) DestroyIcon(old_icon);
}

static void terminate_pids(const uint32_t* pids, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        uint32_t pid = pids[i];
        if (pid == 0) continue;
        HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
        if (h) {
            TerminateProcess(h, 1);
            CloseHandle(h);
        }
    }
}

static void run_wsl_shutdown(void) {
    wchar_t cmd[] = L"wsl.exe --shutdown";
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

static size_t render_snapshot_utf8(char* out_buf, size_t cap) {
    static const char* bucket_tags[4] = { "AGY", "CLD", "TRM", "WSL" };
    AlertEval ev = evaluate_alerts();
    ABuf ab;
    ab_init(&ab, out_buf, cap);

    ab_str(&ab, "# GLOBAL\tcpu_pct\tram_load_pct\tram_used_bytes\tram_total_bytes\tglobal_red\tdisk_orange\n");
    ab_str(&ab, "GLOBAL\t");
    ab_tenths(&ab, g_cpu_tenths);
    ab_ch(&ab, '0');
    ab_ch(&ab, '\t');
    ab_u64(&ab, g_ram_load_pct);
    ab_ch(&ab, '\t');
    ab_u64(&ab, g_ram_used_bytes);
    ab_ch(&ab, '\t');
    ab_u64(&ab, g_ram_total_bytes);
    ab_ch(&ab, '\t');
    ab_str(&ab, ev.global_red ? "true" : "false");
    ab_ch(&ab, '\t');
    ab_str(&ab, ev.disk_orange ? "true" : "false");
    ab_ch(&ab, '\n');

    ab_str(&ab, "# DISK\tdrive\tlabel\tfree_bytes\ttotal_bytes\tfree_pct\tused_pct\tvirtual_ignored\tis_usb\n");
    for (int i = 0; i < 26; i++) {
        const DiskSlot* d = &g_last_disks.slots[i];
        if (!d->active) continue;
        ab_str(&ab, "DISK\t");
        ab_ch(&ab, (char)d->letter);
        ab_str(&ab, ":\t");
        if (d->label_len == 0) {
            ab_ch(&ab, '-');
        } else {
            ab_wstr_utf8(&ab, d->label, d->label_len);
        }
        ab_ch(&ab, '\t');
        ab_u64(&ab, d->free_bytes);
        ab_ch(&ab, '\t');
        ab_u64(&ab, d->total_bytes);
        ab_ch(&ab, '\t');
        ab_hundredths(&ab, d->free_bp);
        ab_ch(&ab, '\t');
        ab_hundredths(&ab, d->used_bp);
        ab_ch(&ab, '\t');
        ab_str(&ab, (g_cfg.ignore_virtual_disks && d->is_virtual) ? "true" : "false");
        ab_ch(&ab, '\t');
        ab_str(&ab, d->is_usb ? "true" : "false");
        ab_ch(&ab, '\n');
    }

    ab_str(&ab, "# SUMMARY\tbucket\tprocs\tprivate_bytes\tworking_set_bytes\tio_bytes\tio_rate_bps\tmem_rate_bps\tsurging\n");
    for (int i = 0; i < 4; i++) {
        const BucketStats* b = &g_buckets[i];
        ab_str(&ab, "SUMMARY\t");
        ab_str(&ab, bucket_tags[i]);
        ab_ch(&ab, '\t');
        ab_u64(&ab, b->proc_count);
        ab_ch(&ab, '\t');
        ab_u64(&ab, b->private_bytes);
        ab_ch(&ab, '\t');
        ab_u64(&ab, b->working_set);
        ab_ch(&ab, '\t');
        ab_u64(&ab, b->io_bytes);
        ab_ch(&ab, '\t');
        ab_u64(&ab, b->io_rate_bps);
        ab_str(&ab, ".0\t");
        ab_u64(&ab, g_surge[i].last_rate_bps);
        ab_ch(&ab, '\t');
        ab_str(&ab, g_surge[i].is_surging ? "true" : "false");
        ab_ch(&ab, '\n');
    }
    return ab.len;
}

static int export_tsv_to_downloads(wchar_t* out_path, size_t path_cap) {
    wchar_t profile[260];
    DWORD plen = GetEnvironmentVariableW(L"USERPROFILE", profile, 260);
    WBuf wb;
    wb_init(&wb, out_path, path_cap);
    if (plen > 0 && plen < 260) {
        wb_wstr_n(&wb, profile, plen);
    } else {
        wb_wstr(&wb, L"C:\\Users\\Public");
    }
    wb_wstr(&wb, L"\\Downloads\\watchdog_snapshot_");
    wb_u64(&wb, GetTickCount64());
    wb_wstr(&wb, L".tsv");

    size_t len = render_snapshot_utf8(g_utf8_out, sizeof(g_utf8_out));
    HANDLE hf = CreateFileW(out_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    DWORD written = 0;
    BOOL ok = WriteFile(hf, g_utf8_out, (DWORD)len, &written, NULL);
    CloseHandle(hf);
    return ok && written == (DWORD)len;
}

static void execute_menu_cmd(UINT cmd);

static void wb_surge_tag(WBuf* wb, int idx) {
    if (idx < 0 || idx >= 4 || !g_surge[idx].is_surging) return;
    uint64_t bps = g_surge[idx].surge_rate_bps;
    wb_wstr(wb, L" [SURGE +");
    if (bps >= (1ULL << 30)) {
        uint64_t tenths = (bps * 10ULL + (1ULL << 29)) >> 30;
        wb_tenths_pad(wb, tenths, 1, L'0');
        wb_wstr(wb, L"G/s]");
    } else {
        uint64_t mb = (bps + 524288ULL) >> 20;
        if (mb < 1) mb = 1;
        wb_u64(wb, mb);
        wb_wstr(wb, L"M/s]");
    }
}

static void show_kill_switch_menu(POINT anchor) {
    if (g_in_menu) return;
    g_in_menu = 1;
    refresh_and_update();

    int any_surging = 0;
    uint64_t surge_total = 0;
    for (int i = 0; i < 4; i++) {
        if (g_surge[i].is_surging) {
            any_surging = 1;
            surge_total += g_buckets[i].private_bytes;
        }
    }

    const BucketStats* agy = &g_buckets[BUCKET_AGY];
    const BucketStats* cld = &g_buckets[BUCKET_CLAUDE];
    const BucketStats* trm = &g_buckets[BUCKET_TERM];
    const BucketStats* wsl = &g_buckets[BUCKET_WSL];

    HMENU hmenu = CreatePopupMenu();
    if (!hmenu) {
        g_in_menu = 0;
        return;
    }

    AppendMenuW(hmenu, MF_STRING, 0, L"KILL SWITCH (Press 1-4)");
    AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);

    WBuf wb;
    if (any_surging) {
        wb_init(&wb, g_wide_line, 512);
        wb_wstr(&wb, L"[!] Kill Surging Families  (Free ");
        wb_human_mem_pad(&wb, surge_total, 0);
        wb_ch(&wb, L')');
        AppendMenuW(hmenu, MF_STRING, CMD_KILL_SURGING, g_wide_line);
    }

    wb_init(&wb, g_wide_line, 512);
    wb_wstr(&wb, L"[&1] Kill Claude Family        ");
    wb_human_mem_pad(&wb, cld->private_bytes, 0);
    wb_wstr(&wb, L" (");
    wb_u64(&wb, cld->proc_count);
    wb_wstr(&wb, L" procs)");
    wb_surge_tag(&wb, BUCKET_CLAUDE);
    AppendMenuW(hmenu, MF_STRING, CMD_KILL_CLAUDE, g_wide_line);

    wb_init(&wb, g_wide_line, 512);
    wb_wstr(&wb, L"[&2] Kill Antigravity Tools    ");
    wb_human_mem_pad(&wb, agy->agy_child_bytes, 0);
    wb_wstr(&wb, L" (");
    wb_u64(&wb, agy->agy_child_len);
    wb_wstr(&wb, L" procs, keeps window)");
    wb_surge_tag(&wb, BUCKET_AGY);
    AppendMenuW(hmenu, MF_STRING, CMD_KILL_AGY_CHILDREN, g_wide_line);

    wb_init(&wb, g_wide_line, 512);
    wb_wstr(&wb, L"[&3] Kill Standalone Terminals ");
    wb_human_mem_pad(&wb, trm->private_bytes, 0);
    wb_wstr(&wb, L" (");
    wb_u64(&wb, trm->proc_count);
    wb_wstr(&wb, L" procs)");
    wb_surge_tag(&wb, BUCKET_TERM);
    AppendMenuW(hmenu, MF_STRING, CMD_KILL_TERM, g_wide_line);

    wb_init(&wb, g_wide_line, 512);
    wb_wstr(&wb, L"[&4] Shutdown WSL              ");
    wb_human_mem_pad(&wb, wsl->private_bytes, 0);
    wb_wstr(&wb, L" (");
    wb_u64(&wb, wsl->proc_count);
    wb_wstr(&wb, L" procs)");
    wb_surge_tag(&wb, BUCKET_WSL);
    AppendMenuW(hmenu, MF_STRING, CMD_SHUTDOWN_WSL, g_wide_line);

    AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hmenu, MF_STRING, CMD_KILL_ALL_NUCLEAR, L"[&9] Kill All (Confirm)");

    SetForegroundWindow(g_hwnd);
    UINT chosen = (UINT)TrackPopupMenu(
        hmenu,
        TPM_RIGHTALIGN | TPM_BOTTOMALIGN | TPM_RETURNCMD | TPM_NONOTIFY,
        anchor.x, anchor.y, 0, g_hwnd, NULL
    );
    DestroyMenu(hmenu);
    g_in_menu = 0;

    if (chosen != 0) execute_menu_cmd(chosen);
}

static void append_family_line(HMENU hmenu, const wchar_t* name_pad, int idx) {
    const BucketStats* b = &g_buckets[idx];
    WBuf wb;
    wb_init(&wb, g_wide_line, 512);
    wb_wstr(&wb, name_pad);
    wb_wstr(&wb, L" (");
    wb_u64_pad(&wb, b->proc_count, 2, L' ');
    wb_wstr(&wb, L")  ");
    wb_human_mem_pad(&wb, b->private_bytes, 8);
    wb_wstr(&wb, L" | CPU ");
    wb_tenths_pad(&wb, b->cpu_tenths, 2, L' ');
    wb_wstr(&wb, L"% | IO ");
    wb_io_rate(&wb, b->io_rate_bps);
    wb_surge_tag(&wb, idx);
    if (idx == BUCKET_AGY) {
        if (g_cfg.agy_prio_mode == 0) wb_wstr(&wb, L" [Low/E-Core]");
        else if (g_cfg.agy_prio_mode == 2) wb_wstr(&wb, L" [High]");
    } else if (idx == BUCKET_CLAUDE) {
        if (g_cfg.claude_prio_mode == 0) wb_wstr(&wb, L" [Low/E-Core]");
        else if (g_cfg.claude_prio_mode == 2) wb_wstr(&wb, L" [High]");
    }
    AppendMenuW(hmenu, MF_STRING, 0, g_wide_line);
}

static void wb_ascii_str(WBuf* wb, const char* s) {
    if (!s) return;
    while (*s) {
        wb_ch(wb, (wchar_t)(uint8_t)(*s++));
    }
}

static void show_details_menu(POINT anchor) {
    if (g_in_menu) return;
    g_in_menu = 1;

    AlertEval ev = evaluate_alerts();
    HMENU hmenu = CreatePopupMenu();
    if (!hmenu) {
        g_in_menu = 0;
        return;
    }

    WBuf wb;
    if (g_last_fallback.active) {
        wb_init(&wb, g_wide_line, 512);
        wb_wstr(&wb, L"[FALLBACK] ");
        wb_ascii_str(&wb, g_last_fallback.orig_model[0] ? g_last_fallback.orig_model : "unknown");
        wb_wstr(&wb, L" -> ");
        wb_ascii_str(&wb, g_last_fallback.fallback_model[0] ? g_last_fallback.fallback_model : "unknown");
        if (g_last_fallback.category[0]) {
            wb_wstr(&wb, L" [");
            wb_ascii_str(&wb, g_last_fallback.category);
            wb_ch(&wb, L']');
        }
        wb_wstr(&wb, L" (Stopped ");
        wb_u64(&wb, g_last_fallback.killed_procs);
        wb_ch(&wb, L')');
        AppendMenuW(hmenu, MF_STRING, 0, g_wide_line);
        AppendMenuW(hmenu, MF_STRING, CMD_CLEAR_FALLBACK_ALERT, L"Clear Fallback Notice");
        AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);
    }

    wb_init(&wb, g_wide_line, 512);
    if (ev.surge_red) wb_wstr(&wb, L"[RED: SURGE] ");
    else if (ev.global_red) wb_wstr(&wb, L"[RED] ");
    else if (ev.disk_orange) wb_wstr(&wb, L"[DISK] ");
    wb_wstr(&wb, L"System Load  CPU ");
    wb_tenths_pad(&wb, g_cpu_tenths, 2, L' ');
    wb_wstr(&wb, L"% | RAM ");
    wb_u64_pad(&wb, g_ram_load_pct, 2, L' ');
    wb_wstr(&wb, L"% (");
    wb_human_mem_pad(&wb, g_ram_used_bytes, 0);
    wb_wstr(&wb, L" / ");
    wb_human_mem_pad(&wb, g_ram_total_bytes, 0);
    wb_ch(&wb, L')');
    AppendMenuW(hmenu, MF_STRING, 0, g_wide_line);
    AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);

    append_family_line(hmenu, L"Antigravity", BUCKET_AGY);
    append_family_line(hmenu, L"Claude     ", BUCKET_CLAUDE);
    append_family_line(hmenu, L"Terminals  ", BUCKET_TERM);
    append_family_line(hmenu, L"WSL        ", BUCKET_WSL);
    AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);

    uint32_t orange_bp = g_cfg.disk_orange_free_pct * 100U;
    for (int i = 0; i < 26; i++) {
        const DiskSlot* d = &g_last_disks.slots[i];
        if (!d->active) continue;
        uint64_t free_g = (d->free_bytes + (1ULL << 29)) >> 30;
        uint64_t total_g = (d->total_bytes + (1ULL << 29)) >> 30;
        uint32_t used_tenths = (d->used_bp + 5) / 10;

        wb_init(&wb, g_wide_line, 512);
        wb_ch(&wb, (wchar_t)d->letter);
        wb_wstr(&wb, L": ");
        if (d->label_len == 0) {
            wb_wstr(&wb, d->letter == 'C' ? L"System" : L"Local Disk");
        } else {
            wb_wstr_n(&wb, d->label, d->label_len);
        }
        wb_wstr(&wb, L"  Used ");
        wb_tenths_pad(&wb, used_tenths, 2, L' ');
        wb_wstr(&wb, L"% | Free ");
        wb_u64(&wb, free_g);
        wb_wstr(&wb, L" / ");
        wb_u64(&wb, total_g);
        wb_wstr(&wb, L" GB");
        if (g_cfg.ignore_virtual_disks && d->is_virtual) {
            wb_wstr(&wb, L" [Virtual - Ignored]");
        } else if (d->free_bp <= orange_bp) {
            wb_wstr(&wb, L" [Orange Alert!]");
        }
        if (d->is_usb) {
            if (d->wake_status == 1) wb_wstr(&wb, L" [USB Awake]");
            else if (d->wake_status == 2) wb_wstr(&wb, L" [USB Bus-Wake]");
            else if (d->wake_status == 3) wb_wstr(&wb, L" [USB Wake Err]");
            else wb_wstr(&wb, L" [USB]");
        }
        AppendMenuW(hmenu, MF_STRING, 0, g_wide_line);
    }

    AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);

    HMENU hsub_pref = CreatePopupMenu();
    AppendMenuW(hsub_pref, MF_STRING, 0, L"Version: Agent Watchdog v1.3.0");
    AppendMenuW(hsub_pref, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hsub_pref, MF_STRING | (is_autorun_enabled() ? MF_CHECKED : 0),
                CMD_TOGGLE_AUTORUN, L"Start with Windows (Current Path)");
    AppendMenuW(hsub_pref, MF_STRING | (g_cfg.auto_stop_model_fallback ? MF_CHECKED : 0),
                CMD_TOGGLE_CLAUDE_GUARD, L"Auto-Stop Claude on Model Downgrade");
    AppendMenuW(hsub_pref, MF_STRING | (g_cfg.keep_usb_awake ? MF_CHECKED : 0),
                CMD_TOGGLE_USB_WAKE, L"Keep USB Disks Awake (60s Pulse)");
    AppendMenuW(hsub_pref, MF_STRING, CMD_WAKE_USB_NOW, L"Wake USB Disks Now");
    AppendMenuW(hsub_pref, MF_STRING, CMD_REFRESH, L"Refresh Now");
    AppendMenuW(hsub_pref, MF_STRING, CMD_EXPORT_TSV, L"Export Snapshot to Downloads (.tsv)");
    AppendMenuW(hsub_pref, MF_SEPARATOR, 0, NULL);

    HMENU hsub_red = CreatePopupMenu();
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.cpu_red_pct == 70 ? MF_CHECKED : 0), CMD_CPU_70, L"System CPU >= 70%");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.cpu_red_pct == 85 ? MF_CHECKED : 0), CMD_CPU_85, L"System CPU >= 85% (Default)");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.cpu_red_pct == 95 ? MF_CHECKED : 0), CMD_CPU_95, L"System CPU >= 95%");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.cpu_red_pct == 10 ? MF_CHECKED : 0), CMD_CPU_10_TEST, L"System CPU >= 10% (Test Red Alert)");
    AppendMenuW(hsub_red, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.ram_red_pct == 75 ? MF_CHECKED : 0), CMD_RAM_75, L"System RAM >= 75%");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.ram_red_pct == 85 ? MF_CHECKED : 0), CMD_RAM_85, L"System RAM >= 85% (Default)");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.ram_red_pct == 92 ? MF_CHECKED : 0), CMD_RAM_92, L"System RAM >= 92%");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.ram_red_pct == 20 ? MF_CHECKED : 0), CMD_RAM_20_TEST, L"System RAM >= 20% (Test Red Alert)");
    AppendMenuW(hsub_red, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.surge_sensitivity == 0 ? MF_CHECKED : 0),
                CMD_SURGE_SENSITIVE, L"Memory Surge: Sensitive (>= 100 MB/s, +400 MB)");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.surge_sensitivity == 1 ? MF_CHECKED : 0),
                CMD_SURGE_NORMAL, L"Memory Surge: Normal (>= 200 MB/s, +800 MB) (Default)");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.surge_sensitivity == 2 ? MF_CHECKED : 0),
                CMD_SURGE_RELAXED, L"Memory Surge: Relaxed (>= 400 MB/s, +1.5 GB)");
    AppendMenuW(hsub_red, MF_STRING | (g_cfg.surge_sensitivity == 3 ? MF_CHECKED : 0),
                CMD_SURGE_TEST, L"Memory Surge: Test (>= 20 MB/s, +80 MB)");
    AppendMenuW(hsub_pref, MF_POPUP, (UINT_PTR)hsub_red, L"Red Alert Thresholds (CPU / RAM / Surge)");

    HMENU hsub_orange = CreatePopupMenu();
    AppendMenuW(hsub_orange, MF_STRING | (g_cfg.disk_orange_free_pct == 10 ? MF_CHECKED : 0), CMD_DISK_10, L"Disk Free <= 10%");
    AppendMenuW(hsub_orange, MF_STRING | (g_cfg.disk_orange_free_pct == 15 ? MF_CHECKED : 0), CMD_DISK_15, L"Disk Free <= 15%");
    AppendMenuW(hsub_orange, MF_STRING | (g_cfg.disk_orange_free_pct == 20 ? MF_CHECKED : 0), CMD_DISK_20, L"Disk Free <= 20% (Default)");
    AppendMenuW(hsub_orange, MF_STRING | (g_cfg.disk_orange_free_pct == 30 ? MF_CHECKED : 0), CMD_DISK_30, L"Disk Free <= 30%");
    AppendMenuW(hsub_orange, MF_STRING | (g_cfg.disk_orange_free_pct == 50 ? MF_CHECKED : 0), CMD_DISK_50_TEST, L"Disk Free <= 50% (Test Orange Alert)");
    AppendMenuW(hsub_orange, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hsub_orange, MF_STRING | (g_cfg.ignore_virtual_disks ? MF_CHECKED : 0),
                CMD_TOGGLE_VIRTUAL_DISK, L"Ignore Virtual Drives (e.g. Google Drive)");
    AppendMenuW(hsub_pref, MF_POPUP, (UINT_PTR)hsub_orange, L"Orange Alert Thresholds (Free Disk)");

    HMENU hsub_prio = CreatePopupMenu();
    AppendMenuW(hsub_prio, MF_STRING | (g_cfg.agy_prio_mode == 2 ? MF_CHECKED : 0),
                CMD_PRIO_AGY_HIGH, L"Antigravity: High (Above Normal / P-Cores)");
    AppendMenuW(hsub_prio, MF_STRING | (g_cfg.agy_prio_mode == 1 ? MF_CHECKED : 0),
                CMD_PRIO_AGY_NORMAL, L"Antigravity: Normal (Default)");
    AppendMenuW(hsub_prio, MF_STRING | (g_cfg.agy_prio_mode == 0 ? MF_CHECKED : 0),
                CMD_PRIO_AGY_LOW, L"Antigravity: Low (Below Normal / E-Cores)");
    AppendMenuW(hsub_prio, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hsub_prio, MF_STRING | (g_cfg.claude_prio_mode == 2 ? MF_CHECKED : 0),
                CMD_PRIO_CLD_HIGH, L"Claude: High (Above Normal / P-Cores)");
    AppendMenuW(hsub_prio, MF_STRING | (g_cfg.claude_prio_mode == 1 ? MF_CHECKED : 0),
                CMD_PRIO_CLD_NORMAL, L"Claude: Normal (Default)");
    AppendMenuW(hsub_prio, MF_STRING | (g_cfg.claude_prio_mode == 0 ? MF_CHECKED : 0),
                CMD_PRIO_CLD_LOW, L"Claude: Low (Below Normal / E-Cores)");

    AppendMenuW(hmenu, MF_STRING, CMD_OPEN_KILL_SWITCH, L"Open Kill Switch (Left-Click / Ctrl+Alt+End)");
    AppendMenuW(hmenu, MF_POPUP, (UINT_PTR)hsub_prio, L"Process Priority");
    AppendMenuW(hmenu, MF_POPUP, (UINT_PTR)hsub_pref, L"Preferences");
    AppendMenuW(hmenu, MF_STRING, CMD_EXIT, L"Exit Watchdog");

    SetForegroundWindow(g_hwnd);
    UINT chosen = (UINT)TrackPopupMenu(
        hmenu,
        TPM_RIGHTALIGN | TPM_BOTTOMALIGN | TPM_RETURNCMD | TPM_NONOTIFY,
        anchor.x, anchor.y, 0, g_hwnd, NULL
    );
    DestroyMenu(hmenu);
    g_in_menu = 0;

    if (chosen == CMD_OPEN_KILL_SWITCH) {
        show_kill_switch_menu(anchor);
    } else if (chosen != 0) {
        execute_menu_cmd(chosen);
    }
}

static void cleanup_app(void) {
    UnregisterHotKey(g_hwnd, HOTKEY_KILL_SWITCH_ID);
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(NOTIFYICONDATAW);
    nid.hWnd = g_hwnd;
    nid.uID = ID_TRAY_MAIN;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    if (g_hicon) {
        DestroyIcon(g_hicon);
        g_hicon = NULL;
    }
    if (g_font) {
        DeleteObject(g_font);
        g_font = NULL;
    }
    if (g_disk_wake_event) {
        CloseHandle(g_disk_wake_event);
        g_disk_wake_event = NULL;
    }
    if (g_guard_dir_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(g_guard_dir_handle);
        g_guard_dir_handle = INVALID_HANDLE_VALUE;
    }
    sampler_free();
}

static void execute_menu_cmd(UINT cmd) {
    switch (cmd) {
        case CMD_REFRESH:
            if (g_disk_wake_event) SetEvent(g_disk_wake_event);
            refresh_and_update();
            break;
        case CMD_TOGGLE_CLAUDE_GUARD:
            g_cfg.auto_stop_model_fallback = g_cfg.auto_stop_model_fallback ? 0 : 1;
            cfg_save_to_registry(&g_cfg);
            InterlockedExchange(&g_auto_stop_fallback_flag, g_cfg.auto_stop_model_fallback ? 1 : 0);
            break;
        case CMD_CLEAR_FALLBACK_ALERT:
            memset(&g_last_fallback, 0, sizeof(g_last_fallback));
            break;
        case CMD_PRIO_AGY_LOW:    g_cfg.agy_prio_mode = 0; cfg_save_to_registry(&g_cfg); reset_applied_priorities(); refresh_and_update(); break;
        case CMD_PRIO_AGY_NORMAL: g_cfg.agy_prio_mode = 1; cfg_save_to_registry(&g_cfg); reset_applied_priorities(); refresh_and_update(); break;
        case CMD_PRIO_AGY_HIGH:   g_cfg.agy_prio_mode = 2; cfg_save_to_registry(&g_cfg); reset_applied_priorities(); refresh_and_update(); break;
        case CMD_PRIO_CLD_LOW:    g_cfg.claude_prio_mode = 0; cfg_save_to_registry(&g_cfg); reset_applied_priorities(); refresh_and_update(); break;
        case CMD_PRIO_CLD_NORMAL: g_cfg.claude_prio_mode = 1; cfg_save_to_registry(&g_cfg); reset_applied_priorities(); refresh_and_update(); break;
        case CMD_PRIO_CLD_HIGH:   g_cfg.claude_prio_mode = 2; cfg_save_to_registry(&g_cfg); reset_applied_priorities(); refresh_and_update(); break;
        case CMD_TOGGLE_USB_WAKE:
            g_cfg.keep_usb_awake = g_cfg.keep_usb_awake ? 0 : 1;
            cfg_save_to_registry(&g_cfg);
            InterlockedExchange(&g_keep_usb_awake_flag, g_cfg.keep_usb_awake ? 1 : 0);
            if (g_cfg.keep_usb_awake) {
                InterlockedExchange(&g_force_usb_wake_flag, 1);
                if (g_disk_wake_event) SetEvent(g_disk_wake_event);
            }
            break;
        case CMD_WAKE_USB_NOW:
            InterlockedExchange(&g_force_usb_wake_flag, 1);
            if (g_disk_wake_event) SetEvent(g_disk_wake_event);
            break;
        case CMD_TOGGLE_AUTORUN: {
            int next = !is_autorun_enabled();
            set_autorun_enabled(next);
            break;
        }
        case CMD_EXPORT_TSV: {
            if (export_tsv_to_downloads(g_wide_path, 512)) {
                WBuf wb;
                wb_init(&wb, g_wide_line, 512);
                wb_wstr(&wb, L"Exported snapshot to:\n");
                wb_wstr(&wb, g_wide_path);
                MessageBoxW(g_hwnd, g_wide_line, L"Agent Watchdog v1.3", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
            } else {
                MessageBoxW(g_hwnd, L"Failed to write snapshot to Downloads.", L"Agent Watchdog v1.3", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
            }
            break;
        }
        case CMD_SURGE_SENSITIVE: g_cfg.surge_sensitivity = 0; cfg_save_to_registry(&g_cfg); for (int i = 0; i < 4; i++) clear_family_surge(i); refresh_and_update(); break;
        case CMD_SURGE_NORMAL: g_cfg.surge_sensitivity = 1; cfg_save_to_registry(&g_cfg); for (int i = 0; i < 4; i++) clear_family_surge(i); refresh_and_update(); break;
        case CMD_SURGE_RELAXED: g_cfg.surge_sensitivity = 2; cfg_save_to_registry(&g_cfg); for (int i = 0; i < 4; i++) clear_family_surge(i); refresh_and_update(); break;
        case CMD_SURGE_TEST: g_cfg.surge_sensitivity = 3; cfg_save_to_registry(&g_cfg); for (int i = 0; i < 4; i++) clear_family_surge(i); refresh_and_update(); break;
        case CMD_CPU_70: g_cfg.cpu_red_pct = 70; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_CPU_85: g_cfg.cpu_red_pct = 85; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_CPU_95: g_cfg.cpu_red_pct = 95; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_CPU_10_TEST: g_cfg.cpu_red_pct = 10; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_RAM_75: g_cfg.ram_red_pct = 75; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_RAM_85: g_cfg.ram_red_pct = 85; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_RAM_92: g_cfg.ram_red_pct = 92; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_RAM_20_TEST: g_cfg.ram_red_pct = 20; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_DISK_10: g_cfg.disk_orange_free_pct = 10; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_DISK_15: g_cfg.disk_orange_free_pct = 15; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_DISK_20: g_cfg.disk_orange_free_pct = 20; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_DISK_30: g_cfg.disk_orange_free_pct = 30; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_DISK_50_TEST: g_cfg.disk_orange_free_pct = 50; cfg_save_to_registry(&g_cfg); refresh_and_update(); break;
        case CMD_TOGGLE_VIRTUAL_DISK:
            g_cfg.ignore_virtual_disks = g_cfg.ignore_virtual_disks ? 0 : 1;
            cfg_save_to_registry(&g_cfg);
            refresh_and_update();
            break;
        case CMD_KILL_SURGING: {
            int kill_wsl = 0;
            for (int i = 0; i < 4; i++) {
                const BucketStats* b = &g_buckets[i];
                if (g_surge[i].is_surging) {
                    if (i == BUCKET_AGY) {
                        terminate_pids(b->agy_child_pids, b->agy_child_len);
                    } else if (i == BUCKET_WSL) {
                        kill_wsl = 1;
                    } else {
                        terminate_pids(b->pids, b->pid_len);
                    }
                    clear_family_surge(i);
                }
            }
            if (kill_wsl) run_wsl_shutdown();
            refresh_and_update();
            break;
        }
        case CMD_KILL_CLAUDE: {
            const BucketStats* b = &g_buckets[BUCKET_CLAUDE];
            terminate_pids(b->pids, b->pid_len);
            clear_family_surge(BUCKET_CLAUDE);
            refresh_and_update();
            break;
        }
        case CMD_KILL_AGY_CHILDREN: {
            const BucketStats* b = &g_buckets[BUCKET_AGY];
            terminate_pids(b->agy_child_pids, b->agy_child_len);
            clear_family_surge(BUCKET_AGY);
            refresh_and_update();
            break;
        }
        case CMD_KILL_TERM: {
            const BucketStats* b = &g_buckets[BUCKET_TERM];
            terminate_pids(b->pids, b->pid_len);
            clear_family_surge(BUCKET_TERM);
            refresh_and_update();
            break;
        }
        case CMD_SHUTDOWN_WSL:
            run_wsl_shutdown();
            clear_family_surge(BUCKET_WSL);
            refresh_and_update();
            break;
        case CMD_KILL_ALL_NUCLEAR:
            if (MessageBoxW(
                    g_hwnd,
                    L"Terminate Claude, standalone terminals, WSL, and Antigravity child processes now?\n(The Antigravity main window will stay open.)",
                    L"KILL SWITCH - Kill All",
                    MB_YESNO | MB_ICONWARNING | MB_SETFOREGROUND) == IDYES) {
                terminate_pids(g_buckets[BUCKET_CLAUDE].pids, g_buckets[BUCKET_CLAUDE].pid_len);
                terminate_pids(g_buckets[BUCKET_TERM].pids, g_buckets[BUCKET_TERM].pid_len);
                terminate_pids(g_buckets[BUCKET_AGY].agy_child_pids, g_buckets[BUCKET_AGY].agy_child_len);
                run_wsl_shutdown();
                for (int i = 0; i < 4; i++) clear_family_surge(i);
                refresh_and_update();
            }
            break;
        case CMD_EXIT:
            KillTimer(g_hwnd, TIMER_REFRESH_ID);
            cleanup_app();
            PostQuitMessage(0);
            break;
        default:
            break;
    }
}

// ============================================================================
// Claude Model-Downgrade Guard (Zero-CPU ReadDirectoryChangesW Watcher)
// ============================================================================

static uint64_t fnv1a_bytes(const void* data, size_t len) {
    const uint8_t* p = (const uint8_t*)data;
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static int find_bytes_sub(const char* hay, size_t hay_len, const char* needle) {
    size_t n_len = my_strlen_a(needle);
    if (n_len == 0 || hay_len < n_len) return -1;
    for (size_t i = 0; i <= hay_len - n_len; i++) {
        size_t j = 0;
        while (j < n_len && hay[i + j] == needle[j]) j++;
        if (j == n_len) return (int)i;
    }
    return -1;
}

static int extract_json_str(const char* line, size_t line_len, const char* key_quoted, char* dst, size_t dst_cap) {
    if (dst_cap == 0) return 0;
    dst[0] = 0;
    int pos = find_bytes_sub(line, line_len, key_quoted);
    if (pos < 0) return 0;
    size_t i = (size_t)pos + my_strlen_a(key_quoted);
    while (i < line_len && (line[i] == ' ' || line[i] == '\t')) i++;
    if (i >= line_len || line[i] != ':') return 0;
    i++;
    while (i < line_len && (line[i] == ' ' || line[i] == '\t')) i++;
    if (i >= line_len || line[i] != '"') return 0;
    i++;

    size_t o = 0;
    while (i < line_len && line[i] != '"') {
        char c = line[i++];
        if (c == '\\' && i < line_len) {
            char next = line[i++];
            if (next == '\\' || next == '"' || next == '/') c = next;
            else if (next == 'n') c = ' ';
            else c = next;
        }
        if (o + 1 < dst_cap) dst[o++] = c;
    }
    dst[o] = 0;
    return o > 0 ? 1 : 0;
}

static void extract_slug_uuid(const char* slug, char* dst, size_t dst_cap) {
    if (dst_cap == 0) return;
    dst[0] = 0;
    size_t slen = my_strlen_a(slug);
    int idx = find_bytes_sub(slug, slen, "-of-");
    if (idx < 0) return;
    size_t start = (size_t)idx + 4;
    size_t o = 0;
    while (start + o < slen && o + 1 < dst_cap) {
        dst[o] = slug[start + o];
        o++;
    }
    dst[o] = 0;
}

static int cmp_ascii_prefix(const char* a, const char* b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] == 0 && b[i] == 0) return 0;
        if (a[i] < b[i]) return -1;
        if (a[i] > b[i]) return 1;
    }
    return 0;
}

static int event_seen_or_record(uint64_t hash) {
    for (int i = 0; i < 16; i++) {
        if (g_seen_event_hashes[i] == hash) return 1;
    }
    g_seen_event_hashes[g_seen_event_idx & 15] = hash;
    g_seen_event_idx++;
    return 0;
}

static void format_utc_now_iso(char out_buf[24]) {
    SYSTEMTIME st;
    GetSystemTime(&st);
    out_buf[0] = (char)('0' + (st.wYear / 1000) % 10);
    out_buf[1] = (char)('0' + (st.wYear / 100) % 10);
    out_buf[2] = (char)('0' + (st.wYear / 10) % 10);
    out_buf[3] = (char)('0' + st.wYear % 10);
    out_buf[4] = '-';
    out_buf[5] = (char)('0' + (st.wMonth / 10) % 10);
    out_buf[6] = (char)('0' + st.wMonth % 10);
    out_buf[7] = '-';
    out_buf[8] = (char)('0' + (st.wDay / 10) % 10);
    out_buf[9] = (char)('0' + st.wDay % 10);
    out_buf[10] = 'T';
    out_buf[11] = (char)('0' + (st.wHour / 10) % 10);
    out_buf[12] = (char)('0' + st.wHour % 10);
    out_buf[13] = ':';
    out_buf[14] = (char)('0' + (st.wMinute / 10) % 10);
    out_buf[15] = (char)('0' + st.wMinute % 10);
    out_buf[16] = ':';
    out_buf[17] = (char)('0' + (st.wSecond / 10) % 10);
    out_buf[18] = (char)('0' + st.wSecond % 10);
    out_buf[19] = 0;
}

static void parse_jsonl_line_for_fallback(const char* line, size_t line_len) {
    if (find_bytes_sub(line, line_len, "\"model_refusal_fallback\"") < 0) return;
    if (find_bytes_sub(line, line_len, "\"subtype\"") < 0) return;

    char ts[32];
    if (!extract_json_str(line, line_len, "\"timestamp\"", ts, sizeof(ts))) return;
    if (g_start_utc_iso[0] != 0 && cmp_ascii_prefix(ts, g_start_utc_iso, 19) < 0) return;

    char ev_id[64];
    if (!extract_json_str(line, line_len, "\"uuid\"", ev_id, sizeof(ev_id))) {
        extract_json_str(line, line_len, "\"sessionId\"", ev_id, sizeof(ev_id));
    }
    uint64_t h = fnv1a_bytes(ts, my_strlen_a(ts)) ^ fnv1a_bytes(ev_id, my_strlen_a(ev_id));
    if (event_seen_or_record(h)) return;

    char slug_buf[128];
    FallbackEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.active = 1;
    memcpy(ev.timestamp, ts, my_strlen_a(ts) + 1);
    extract_json_str(line, line_len, "\"originalModel\"", ev.orig_model, sizeof(ev.orig_model));
    extract_json_str(line, line_len, "\"fallbackModel\"", ev.fallback_model, sizeof(ev.fallback_model));
    extract_json_str(line, line_len, "\"apiRefusalCategory\"", ev.category, sizeof(ev.category));
    extract_json_str(line, line_len, "\"sessionId\"", ev.session_id, sizeof(ev.session_id));
    if (extract_json_str(line, line_len, "\"slug\"", slug_buf, sizeof(slug_buf))) {
        extract_slug_uuid(slug_buf, ev.slug_uuid, sizeof(ev.slug_uuid));
    }
    extract_json_str(line, line_len, "\"cwd\"", ev.cwd, sizeof(ev.cwd));

    AcquireSRWLockExclusive(&g_fallback_lock);
    memcpy(&g_pending_fallback, &ev, sizeof(ev));
    ReleaseSRWLockExclusive(&g_fallback_lock);

    if (g_hwnd) PostMessageW(g_hwnd, WM_CLAUDE_FALLBACK, 0, 0);
}

static void scan_jsonl_file(const wchar_t* full_path, uint64_t path_hash) {
    HANDLE hf = CreateFileW(
        full_path, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (hf == INVALID_HANDLE_VALUE) return;

    LARGE_INTEGER li;
    if (!GetFileSizeEx(hf, &li) || li.QuadPart <= 0) {
        CloseHandle(hf);
        return;
    }
    uint64_t file_size = (uint64_t)li.QuadPart;
    uint64_t now_ms = GetTickCount64();

    int slot_idx = -1;
    int lru_idx = 0;
    uint64_t oldest_ms = ~0ULL;
    for (int i = 0; i < 32; i++) {
        if (!g_jsonl_tracks[i].active) {
            slot_idx = i;
            break;
        }
        if (g_jsonl_tracks[i].hash == path_hash) {
            slot_idx = i;
            break;
        }
        if (g_jsonl_tracks[i].last_ms < oldest_ms) {
            oldest_ms = g_jsonl_tracks[i].last_ms;
            lru_idx = i;
        }
    }
    if (slot_idx < 0) {
        slot_idx = lru_idx;
        g_jsonl_tracks[slot_idx].active = 0;
    }

    uint64_t start_off = 0;
    if (!g_jsonl_tracks[slot_idx].active || g_jsonl_tracks[slot_idx].hash != path_hash) {
        start_off = (file_size > 65536ULL) ? (file_size - 65536ULL) : 0ULL;
        g_jsonl_tracks[slot_idx].active = 1;
        g_jsonl_tracks[slot_idx].hash = path_hash;
        g_jsonl_tracks[slot_idx].last_offset = start_off;
    } else {
        start_off = g_jsonl_tracks[slot_idx].last_offset;
        if (file_size < start_off) start_off = 0ULL;
    }
    g_jsonl_tracks[slot_idx].last_ms = now_ms;

    if (file_size <= start_off) {
        CloseHandle(hf);
        return;
    }

    LARGE_INTEGER seek_pos;
    seek_pos.QuadPart = (LONGLONG)start_off;
    if (!SetFilePointerEx(hf, seek_pos, NULL, FILE_BEGIN)) {
        CloseHandle(hf);
        return;
    }

    uint64_t cur_off = start_off;
    while (cur_off < file_size) {
        DWORD to_read = (DWORD)((file_size - cur_off) > (sizeof(g_jsonl_tail_buf) - 1)
            ? (sizeof(g_jsonl_tail_buf) - 1) : (file_size - cur_off));
        DWORD nread = 0;
        if (!ReadFile(hf, g_jsonl_tail_buf, to_read, &nread, NULL) || nread == 0) break;
        g_jsonl_tail_buf[nread] = 0;

        size_t line_start = 0;
        size_t last_nl = 0;
        int has_nl = 0;
        for (size_t i = 0; i < (size_t)nread; i++) {
            if (g_jsonl_tail_buf[i] == '\n') {
                size_t line_len = i - line_start;
                if (line_len > 0 && g_jsonl_tail_buf[line_start + line_len - 1] == '\r') line_len--;
                if (line_len > 0) {
                    parse_jsonl_line_for_fallback(g_jsonl_tail_buf + line_start, line_len);
                }
                line_start = i + 1;
                last_nl = i + 1;
                has_nl = 1;
            }
        }
        if (has_nl) {
            cur_off += (uint64_t)last_nl;
            if (last_nl < (size_t)nread) {
                seek_pos.QuadPart = (LONGLONG)cur_off;
                SetFilePointerEx(hf, seek_pos, NULL, FILE_BEGIN);
            }
        } else {
            if (nread == (DWORD)(sizeof(g_jsonl_tail_buf) - 1)) {
                cur_off += (uint64_t)nread;
            } else {
                break;
            }
        }
    }

    g_jsonl_tracks[slot_idx].last_offset = cur_off;
    CloseHandle(hf);
}

static DWORD WINAPI claude_guard_proc(LPVOID param) {
    (void)param;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);

    wchar_t profile[220];
    DWORD plen = GetEnvironmentVariableW(L"USERPROFILE", profile, 220);
    if (plen == 0 || plen >= 220) return 0;

    WBuf wb;
    wb_init(&wb, g_guard_dir, 320);
    wb_wstr_n(&wb, profile, plen);
    wb_wstr(&wb, L"\\.claude\\projects");

    for (;;) {
        HANDLE h_dir = CreateFileW(
            g_guard_dir,
            FILE_LIST_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL,
            OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS,
            NULL
        );
        if (h_dir == INVALID_HANDLE_VALUE) {
            Sleep(10000);
            continue;
        }
        g_guard_dir_handle = h_dir;

        for (;;) {
            DWORD bytes_ret = 0;
            BOOL ok = ReadDirectoryChangesW(
                h_dir,
                g_dir_notify_buf,
                (DWORD)sizeof(g_dir_notify_buf),
                TRUE,
                FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_FILE_NAME,
                &bytes_ret,
                NULL,
                NULL
            );
            if (!ok || bytes_ret == 0) break;

            DWORD off = 0;
            while (off + sizeof(FILE_NOTIFY_INFORMATION) <= bytes_ret) {
                const FILE_NOTIFY_INFORMATION* fni = (const FILE_NOTIFY_INFORMATION*)(g_dir_notify_buf + off);
                size_t name_chars = (size_t)fni->FileNameLength / sizeof(wchar_t);
                if (name_chars >= 6 && ends_with_wstr_ci(fni->FileName, name_chars, L".jsonl", 6)) {
                    WBuf fb;
                    wb_init(&fb, g_guard_file, 520);
                    wb_wstr(&fb, g_guard_dir);
                    wb_ch(&fb, L'\\');
                    wb_wstr_n(&fb, fni->FileName, name_chars);
                    uint64_t ph = fnv1a_bytes(g_guard_file, fb.len * sizeof(wchar_t));
                    scan_jsonl_file(g_guard_file, ph);
                }
                if (fni->NextEntryOffset == 0) break;
                DWORD next = off + fni->NextEntryOffset;
                if (next <= off) break;
                off = next;
            }
        }
        CloseHandle(h_dir);
        g_guard_dir_handle = INVALID_HANDLE_VALUE;
        Sleep(2000);
    }
}

static uint32_t stop_claude_session_workers(const FallbackEvent* ev) {
    uint32_t matched_roots[32];
    uint32_t matched_len = 0;
    uint32_t single_no_resume_pid = 0;
    uint32_t no_resume_count = 0;

    for (size_t i = 0; i < g_last_proc_count; i++) {
        const ProcSlot* p = &g_procs[i];
        if (p->kind != KIND_CLAUDE_ROOT) continue;
        const wchar_t* cmd = NULL;
        size_t cmd_len = 0;
        if (!query_proc_cmdline_w(p->pid, &cmd, &cmd_len)) continue;
        if (is_claude_electron_ui_cmd(cmd, cmd_len)) continue;

        int hit = 0;
        if (ev->session_id[0] && contains_wstr_ci(cmd, cmd_len, ev->session_id)) hit = 1;
        if (!hit && ev->slug_uuid[0] && contains_wstr_ci(cmd, cmd_len, ev->slug_uuid)) hit = 1;

        if (hit && matched_len < 32) {
            matched_roots[matched_len++] = p->pid;
        } else if (!hit && contains_wstr_ci(cmd, cmd_len, "stream-json") && !contains_wstr_ci(cmd, cmd_len, "--resume=")) {
            single_no_resume_pid = p->pid;
            no_resume_count++;
        }
    }

    if (matched_len == 0 && no_resume_count == 1 && single_no_resume_pid != 0) {
        matched_roots[matched_len++] = single_no_resume_pid;
    }
    if (matched_len == 0) return 0;

    uint32_t kill_pids[MAX_KILL_PIDS];
    uint32_t kill_len = 0;
    for (size_t i = 0; i < g_last_proc_count && kill_len < MAX_KILL_PIDS; i++) {
        const ProcSlot* p = &g_procs[i];
        if (p->pid == 0 || p->pid == 4 || p->pid == g_self_pid) continue;

        size_t cur_idx = i;
        uint32_t depth = 0;
        int under_target = 0;
        while (depth < 32) {
            const ProcSlot* cur = &g_procs[cur_idx];
            for (uint32_t m = 0; m < matched_len; m++) {
                if (cur->pid == matched_roots[m]) {
                    under_target = 1;
                    break;
                }
            }
            if (under_target) break;
            if (cur->ppid == 0 || cur->ppid == 4 || cur->ppid == cur->pid) break;
            int parent_idx = pid_map_lookup(cur->ppid);
            if (parent_idx >= 0 && g_procs[parent_idx].create_time <= cur->create_time) {
                cur_idx = (size_t)parent_idx;
            } else {
                break;
            }
            depth++;
        }
        if (under_target) {
            kill_pids[kill_len++] = p->pid;
        }
    }

    terminate_pids(kill_pids, kill_len);
    clear_family_surge(BUCKET_CLAUDE);
    return kill_len;
}

static void show_fallback_balloon(const FallbackEvent* ev) {
    AlertEval aev = evaluate_alerts();
    NOTIFYICONDATAW nid;
    make_nid(&nid, &aev, g_hicon);
    nid.uFlags |= NIF_INFO;
    nid.dwInfoFlags = NIIF_WARNING;

    WBuf wt;
    wb_init(&wt, nid.szInfoTitle, 64);
    wb_wstr(&wt, ev->killed_procs > 0 ? L"Claude Downgraded - Stopped" : L"Claude Model Downgraded");

    WBuf wb;
    wb_init(&wb, nid.szInfo, 256);
    wb_ascii_str(&wb, ev->orig_model[0] ? ev->orig_model : "unknown");
    wb_wstr(&wb, L" -> ");
    wb_ascii_str(&wb, ev->fallback_model[0] ? ev->fallback_model : "unknown");
    if (ev->category[0]) {
        wb_wstr(&wb, L" [");
        wb_ascii_str(&wb, ev->category);
        wb_ch(&wb, L']');
    }
    if (ev->killed_procs > 0) {
        wb_wstr(&wb, L"\nStopped ");
        wb_u64(&wb, ev->killed_procs);
        wb_wstr(&wb, L" worker procs");
    }
    if (ev->cwd[0]) {
        wb_ch(&wb, L'\n');
        wb_ascii_str(&wb, ev->cwd);
    }

    MessageBeep(MB_ICONEXCLAMATION);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void handle_claude_fallback_on_ui(void) {
    AcquireSRWLockExclusive(&g_fallback_lock);
    memcpy(&g_last_fallback, &g_pending_fallback, sizeof(g_last_fallback));
    memset(&g_pending_fallback, 0, sizeof(g_pending_fallback));
    ReleaseSRWLockExclusive(&g_fallback_lock);

    if (!g_last_fallback.active) return;

    sampler_tick();
    if (g_cfg.auto_stop_model_fallback) {
        g_last_fallback.killed_procs = stop_claude_session_workers(&g_last_fallback);
    } else {
        g_last_fallback.killed_procs = 0;
    }
    show_fallback_balloon(&g_last_fallback);
    refresh_and_update();
}

// ============================================================================
// Window Procedure & Zero-Allocation CLI Mode
// ============================================================================

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (g_hwnd && msg == g_taskbar_created_msg && g_taskbar_created_msg != 0) {
        register_tray_icon();
        return 0;
    }
    switch (msg) {
        case WM_HOTKEY:
            if ((int)wparam == HOTKEY_KILL_SWITCH_ID) {
                RECT wa;
                SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
                POINT anchor = { wa.right - 24, wa.bottom - 8 };
                show_kill_switch_menu(anchor);
                return 0;
            }
            break;
        case WM_TIMER:
            if (wparam == TIMER_REFRESH_ID) {
                refresh_and_update();
            }
            return 0;
        case WM_CLAUDE_FALLBACK:
            handle_claude_fallback_on_ui();
            return 0;
        case WM_TRAY_ICON: {
            UINT ev = (UINT)lparam;
            if (ev == WM_LBUTTONUP) {
                POINT pt = {0};
                GetCursorPos(&pt);
                show_kill_switch_menu(pt);
            } else if (ev == WM_RBUTTONUP) {
                POINT pt = {0};
                GetCursorPos(&pt);
                show_details_menu(pt);
            }
            return 0;
        }
        case WM_COMMAND:
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd, TIMER_REFRESH_ID);
            cleanup_app();
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

static int parse_cli_flags(int* out_version, int* out_snapshot, int* out_has_file) {
    const wchar_t* p = GetCommandLineW();
    *out_version = 0;
    *out_snapshot = 0;
    *out_has_file = 0;
    g_cli_out[0] = 0;

    int expect_out_file = 0;
    int arg_idx = 0;
    while (*p) {
        while (*p == L' ' || *p == L'\t') p++;
        if (*p == 0) break;

        wchar_t tok[512];
        size_t tlen = 0;
        if (*p == L'"') {
            p++;
            while (*p && *p != L'"') {
                if (tlen + 1 < 512) tok[tlen++] = *p;
                p++;
            }
            if (*p == L'"') p++;
        } else {
            while (*p && *p != L' ' && *p != L'\t') {
                if (tlen + 1 < 512) tok[tlen++] = *p;
                p++;
            }
        }
        tok[tlen] = 0;

        if (arg_idx > 0) {
            if (expect_out_file) {
                memcpy(g_cli_out, tok, (tlen + 1) * sizeof(wchar_t));
                *out_has_file = (tlen > 0);
                expect_out_file = 0;
            } else if (eq_wstr_ci(tok, L"--version") || eq_wstr_ci(tok, L"-V")) {
                *out_version = 1;
            } else if (eq_wstr_ci(tok, L"--snapshot")) {
                *out_snapshot = 1;
            } else if (eq_wstr_ci(tok, L"--out")) {
                expect_out_file = 1;
            }
        }
        arg_idx++;
    }
    return (*out_version || *out_snapshot);
}

static int run_snapshot_cli(int has_out_file) {
    cfg_load_from_registry(&g_cfg);
    poll_disks_into(&g_shared_disks, &g_worker_prev_mask, 0);
    sampler_init();
    sampler_tick();
    size_t len = render_snapshot_utf8(g_utf8_out, sizeof(g_utf8_out));
    sampler_free();

    if (has_out_file) {
        HANDLE hf = CreateFileW(g_cli_out, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hf != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(hf, g_utf8_out, (DWORD)len, &written, NULL);
            CloseHandle(hf);
            return 0;
        }
        return 1;
    } else {
        write_stdout_utf8(g_utf8_out, len);
        return 0;
    }
}

// ============================================================================
// Native WinMainCRTStartup Entry Point
// ============================================================================

void __stdcall WinMainCRTStartup(void) {
    HMODULE h_ntdll = GetModuleHandleW(L"ntdll.dll");
    if (h_ntdll) {
        g_NtQuerySystemInformation = (PFN_NtQuerySystemInformation)(void*)GetProcAddress(h_ntdll, "NtQuerySystemInformation");
        g_NtQueryInformationProcess = (PFN_NtQueryInformationProcess)(void*)GetProcAddress(h_ntdll, "NtQueryInformationProcess");
    }
    HMODULE h_k32 = GetModuleHandleW(L"kernel32.dll");
    if (h_k32) {
        g_GetSystemCpuSetInformation = (PFN_GetSystemCpuSetInformation)(void*)GetProcAddress(h_k32, "GetSystemCpuSetInformation");
        g_SetProcessDefaultCpuSets = (PFN_SetProcessDefaultCpuSets)(void*)GetProcAddress(h_k32, "SetProcessDefaultCpuSets");
        g_SetProcessInformation = (PFN_SetProcessInformation)(void*)GetProcAddress(h_k32, "SetProcessInformation");
    }

    int flag_ver = 0, flag_snap = 0, flag_out = 0;
    if (parse_cli_flags(&flag_ver, &flag_snap, &flag_out)) {
        if (flag_ver) {
            static const char ver_str[] = "Agent Watchdog 1.3.0\n";
            write_stdout_utf8(ver_str, sizeof(ver_str) - 1);
            ExitProcess(0);
        }
        ExitProcess((UINT)run_snapshot_cli(flag_out));
    }

    HANDLE h_proc = GetCurrentProcess();
    SetPriorityClass(h_proc, HIGH_PRIORITY_CLASS);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    HANDLE h_mutex = CreateMutexW(NULL, FALSE, L"Local\\AgentTrayWatchdog_v1");
    if (h_mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(
            NULL,
            L"Agent Watchdog v1.3 is already running.\nLeft-click the tray icon (or press Ctrl+Alt+End) for Kill Switch; right-click for details.",
            L"Agent Watchdog v1.3",
            MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND
        );
        CloseHandle(h_mutex);
        ExitProcess(0);
    }

    cfg_load_from_registry(&g_cfg);
    init_cpu_topology();
    format_utc_now_iso(g_start_utc_iso);
    InterlockedExchange(&g_keep_usb_awake_flag, g_cfg.keep_usb_awake ? 1 : 0);
    InterlockedExchange(&g_auto_stop_fallback_flag, g_cfg.auto_stop_model_fallback ? 1 : 0);
    g_disk_wake_event = CreateEventW(NULL, FALSE, FALSE, NULL);

    // Start isolated 64 KB-stack disk & USB keep-awake worker thread without blocking UI startup
    HANDLE h_disk_thread = CreateThread(
        NULL,
        65536,
        disk_worker_proc,
        NULL,
        STACK_SIZE_PARAM_IS_A_RESERVATION,
        NULL
    );
    if (h_disk_thread) CloseHandle(h_disk_thread);

    // Start isolated 64 KB-stack Claude model-downgrade guard thread (zero CPU idle)
    HANDLE h_guard_thread = CreateThread(
        NULL,
        65536,
        claude_guard_proc,
        NULL,
        STACK_SIZE_PARAM_IS_A_RESERVATION,
        NULL
    );
    if (h_guard_thread) CloseHandle(h_guard_thread);

    g_hinst = GetModuleHandleW(NULL);
    HICON app_icon_big = (HICON)LoadImageW(
        g_hinst, MAKEINTRESOURCEW(IDI_APP_LOGO), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR
    );
    HICON app_icon_sm = (HICON)LoadImageW(
        g_hinst, MAKEINTRESOURCEW(IDI_APP_LOGO), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR
    );

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = g_hinst;
    wc.hIcon = app_icon_big;
    wc.hIconSm = app_icon_sm;
    wc.lpszClassName = L"AgentWatchdogTrayWnd";
    RegisterClassExW(&wc);

    g_hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"AgentWatchdog",
        0, 0, 0, 0, 0, NULL, NULL, g_hinst, NULL
    );
    if (!g_hwnd) {
        if (app_icon_big) DestroyIcon(app_icon_big);
        if (app_icon_sm) DestroyIcon(app_icon_sm);
        if (h_mutex) CloseHandle(h_mutex);
        ExitProcess(1);
    }

    int sm_x = GetSystemMetrics(SM_CXSMICON);
    int sm_y = GetSystemMetrics(SM_CYSMICON);
    g_icon_size = (sm_x > sm_y) ? sm_x : sm_y;
    if (g_icon_size < 32) g_icon_size = 32;
    if (g_icon_size > 64) g_icon_size = 64;

    int font_height = -((g_icon_size * 42 + 50) / 100);
    g_font = CreateFontW(
        font_height, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI"
    );

    sampler_init();
    sampler_tick();
    g_taskbar_created_msg = RegisterWindowMessageW(L"TaskbarCreated");

    register_tray_icon();
    RegisterHotKey(g_hwnd, HOTKEY_KILL_SWITCH_ID, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_END);
    SetTimer(g_hwnd, TIMER_REFRESH_ID, 2000, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (h_mutex) CloseHandle(h_mutex);
    ExitProcess(0);
}
