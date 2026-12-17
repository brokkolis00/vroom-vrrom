// =============================================================================
//  TaskMgrDark  -  a lightweight, dark-mode take on the Windows 10 Task Manager
//                  (Processes tab).  Pure Win32 + GDI, no frameworks, no CRT
//                  heavy lifting, one NtQuerySystemInformation call per refresh.
//
//  Build (x64 Native Tools Command Prompt):  build.bat
//      cl /O2 /GL /MT /EHsc /std:c++17 main.cpp /Fe:TaskMgrDark.exe /link /SUBSYSTEM:WINDOWS /LTCG
//
//  Data sources
//    CPU     : per-process kernel+user time deltas (SystemProcessInformation)
//              total from GetSystemTimes
//    Memory  : private working set per process, % physical memory in use
//    Disk    : per-process I/O byte deltas (read+write transfer counts),
//              total "active time" from IOCTL_DISK_PERFORMANCE (idle time)
//    Network : per-process via ETW (NT Kernel Logger, TCP/UDP send/recv) -
//              needs administrator rights; total utilisation from GetIfTable2
//
//  Heat-map colours (the "red when busy" tint, now purple) live in kHeat below.
// =============================================================================
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <objbase.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <winioctl.h>
#include <winver.h>
#include <wmistr.h>
#include <evntrace.h>
#include <evntcons.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "version.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(linker, "/MANIFESTUAC:\"level='highestAvailable' uiAccess='false'\"")

// ------------------------------------------------------------------ theme ----
static const COLORREF C_CHROME = RGB(32, 32, 32);     // menu / tabs / bottom bar / header
static const COLORREF C_LIST   = RGB(25, 25, 25);     // list background
static const COLORREF C_TEXT   = RGB(235, 235, 235);
static const COLORREF C_DIM    = RGB(160, 160, 160);
static const COLORREF C_LINE   = RGB(62, 62, 62);
static const COLORREF C_HOT    = RGB(52, 52, 52);
static const COLORREF C_SEL    = RGB(38, 79, 120);
static const COLORREF C_GROUP  = RGB(96, 165, 250);
static const COLORREF C_ACCENT = RGB(76, 140, 230);

// Heat-map ramp: low usage -> faint amber, medium -> orange-brown, high -> PURPLE.
struct HeatStop { float t; int r, g, b; };
static const HeatStop kHeat[] = {
    {0.00f,  48,  42,  24},
    {0.35f,  92,  66,  26},
    {0.65f, 122,  48, 108},
    {1.00f, 150,  62, 214},
};

static COLORREF Heat(float t) {
    t = std::min(1.f, std::max(0.f, t));
    const int n = (int)(sizeof(kHeat) / sizeof(kHeat[0]));
    for (int i = 1; i < n; i++) {
        if (t <= kHeat[i].t) {
            float u = (t - kHeat[i - 1].t) / (kHeat[i].t - kHeat[i - 1].t);
            return RGB((int)(kHeat[i - 1].r + (kHeat[i].r - kHeat[i - 1].r) * u),
                       (int)(kHeat[i - 1].g + (kHeat[i].g - kHeat[i - 1].g) * u),
                       (int)(kHeat[i - 1].b + (kHeat[i].b - kHeat[i - 1].b) * u));
        }
    }
    return RGB(kHeat[n - 1].r, kHeat[n - 1].g, kHeat[n - 1].b);
}
static COLORREF Brighten(COLORREF c, int d) {
    return RGB(std::min(255, GetRValue(c) + d), std::min(255, GetGValue(c) + d), std::min(255, GetBValue(c) + d));
}
// value -> 0..1 heat
static float TCpu(double v)  { return v <= 0.04 ? 0.f : (float)std::min(1.0, std::sqrt(v / 100.0)); }
static float TMem(ULONGLONG b) {
    double mb = (double)b / 1048576.0;
    if (mb <= 20.0) return 0.f;
    return (float)std::min(1.0, std::log(mb / 20.0) / std::log(100.0));
}
static float TDisk(double mbps) { return mbps <= 0.01 ? 0.f : (float)std::min(1.0, std::sqrt(mbps / 30.0)); }
static float TNet(double mbit)  { return mbit <= 0.01 ? 0.f : (float)std::min(1.0, std::sqrt(mbit / 100.0)); }
static float THdr(double pct)   { return pct <= 0.0 ? 0.f : (float)std::min(1.0, std::sqrt(pct / 100.0)); }

// ---------------------------------------------------------------- globals ----
enum {
    ID_TIMER = 1,
    IDM_RUN = 100, IDM_EXIT, IDM_TOP, IDM_REFRESH,
    IDM_SPEED_HIGH, IDM_SPEED_NORMAL, IDM_SPEED_LOW, IDM_SPEED_PAUSED,
    IDM_EXPANDALL, IDM_COLLAPSEALL,
    IDM_ENDTASK, IDM_TOGGLE, IDM_OPENLOC, IDM_SEARCH, IDM_PROPS
};
static const UINT WM_RESOLVED = WM_APP + 1;

static HINSTANCE g_inst;
static HWND g_main, g_list, g_hdr;
static int  g_dpi = 96;
static inline int S(int v) { return MulDiv(v, g_dpi, 96); }

static HFONT g_font, g_fontB, g_fontPct;
static HPEN  g_penChev;
static HIMAGELIST g_sysIL;
static int g_genericIcon = 0, g_iconPx = 16;
static int g_menuH, g_tabH, g_bottomH, g_hdrH, g_rowH;

static const wchar_t* kMenus[] = {L"File", L"Options", L"View"};
static const wchar_t* kTabs[]  = {L"Processes", L"Performance", L"App history", L"Startup", L"Users", L"Details", L"Services"};
static const wchar_t* kCols[]  = {L"Name", L"Status", L"CPU", L"Memory", L"Disk", L"Network"};
static const wchar_t* kGroupName[] = {L"Apps", L"Background processes", L"Windows processes"};
static const int kColW[] = {280, 90, 90, 100, 90, 90};
static int g_colW[6];
static RECT g_menuRc[3], g_tabRc[7];
static int g_tab = 0, g_hotTab = -1, g_hotMenu = -1, g_menuOpen = -1, g_hotBtn = -1, g_downBtn = -1;
static bool g_trackingMouse = false;

static bool g_topmost = false, g_simple = false;
static UINT g_interval = 1000;
static bool g_paused = false, g_firstTick = true;
static int  g_speedCmd = IDM_SPEED_NORMAL;

static int  g_sortCol = 0;
static bool g_sortAsc = true;
static bool g_groupCollapsed[3] = {false, false, false};
static bool g_expandAllPending = false;
static std::unordered_set<std::wstring> g_expanded;

// header numbers
static double g_hdrPct[4];
static float  g_hdrT[4];
static wchar_t g_hdrTxt[4][16];
static int g_hdrHot = -1;

// --------------------------------------------------------------- GDI utils ----
static inline void Fill(HDC dc, const RECT& r, COLORREF c) {
    SetBkColor(dc, c);
    ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &r, nullptr, 0, nullptr);
}
static void Frame(HDC dc, const RECT& r, COLORREF c) {
    RECT a = {r.left, r.top, r.right, r.top + 1};      Fill(dc, a, c);
    RECT b = {r.left, r.bottom - 1, r.right, r.bottom}; Fill(dc, b, c);
    RECT l = {r.left, r.top, r.left + 1, r.bottom};     Fill(dc, l, c);
    RECT rr = {r.right - 1, r.top, r.right, r.bottom};  Fill(dc, rr, c);
}
static void Txt(HDC dc, const wchar_t* s, RECT r, UINT fl, COLORREF c, HFONT f) {
    SelectObject(dc, f);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s, -1, &r, fl | DT_SINGLELINE | DT_NOPREFIX);
}
static void Chevron(HDC dc, int x, int y, int s, int dir /*0 right,1 down,2 up*/) {
    HGDIOBJ o = SelectObject(dc, g_penChev);
    POINT p[3];
    if (dir == 0)      { p[0] = {x, y};         p[1] = {x + s, y + s};     p[2] = {x, y + 2 * s}; }
    else if (dir == 1) { p[0] = {x, y};         p[1] = {x + s, y + s};     p[2] = {x + 2 * s, y}; }
    else               { p[0] = {x, y + s};     p[1] = {x + s, y};         p[2] = {x + 2 * s, y + s}; }
    Polyline(dc, p, 3);
    SelectObject(dc, o);
}
struct MemDC {
    HDC target, dc; HBITMAP bmp, old; RECT r;
    MemDC(HDC t, const RECT& rc) : target(t), r(rc) {
        int w = r.right - r.left, h = r.bottom - r.top;
        dc = CreateCompatibleDC(t);
        bmp = CreateCompatibleBitmap(t, w, h);
        old = (HBITMAP)SelectObject(dc, bmp);
        SetViewportOrgEx(dc, -r.left, -r.top, nullptr);
    }
    ~MemDC() {
        BitBlt(target, r.left, r.top, r.right - r.left, r.bottom - r.top, dc, r.left, r.top, SRCCOPY);
        SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc);
    }
};

// ------------------------------------------------------------ NT structures ----
typedef LONG NTSTATUS;
typedef NTSTATUS(NTAPI* PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);
struct NT_USTR { USHORT Length, MaximumLength; PWSTR Buffer; };
struct SPI {  // SYSTEM_PROCESS_INFORMATION (Win10/11 layout)
    ULONG NextEntryOffset, NumberOfThreads;
    LARGE_INTEGER WorkingSetPrivateSize;
    ULONG HardFaultCount, NumberOfThreadsHighWatermark;
    ULONGLONG CycleTime;
    LARGE_INTEGER CreateTime, UserTime, KernelTime;
    NT_USTR ImageName;
    LONG BasePriority;
    HANDLE UniqueProcessId, InheritedFromUniqueProcessId;
    ULONG HandleCount, SessionId;
    ULONG_PTR UniqueProcessKey;
    SIZE_T PeakVirtualSize, VirtualSize;
    ULONG PageFaultCount;
    SIZE_T PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage, QuotaPagedPoolUsage,
           QuotaPeakNonPagedPoolUsage, QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage, PrivatePageCount;
    LARGE_INTEGER ReadOperationCount, WriteOperationCount, OtherOperationCount,
                  ReadTransferCount, WriteTransferCount, OtherTransferCount;
};

// ---------------------------------------------------------- process model ----
struct Proc {
    DWORD pid = 0, ppid = 0, session = 0;
    LONGLONG create = 0;
    std::wstring image, path, key, name;
    int icon = -1;
    bool seen = false, hasWin = false, hung = false, isWin = false;
    ULONGLONG cpuPrev = 0, ioPrev = 0, mem = 0;
    double cpu = 0, disk = 0, net = 0;
};
struct Row {
    uint8_t kind = 0;      // 0 group header, 1 app, 2 process, 3 child of app
    uint8_t group = 0;
    bool expandable = false, expanded = false, hung = false;
    int count = 1, aux = 0;
    Proc* p = nullptr;
    double cpu = 0, disk = 0, net = 0;
    ULONGLONG mem = 0;
};
struct WinRef { DWORD pid; HWND hwnd; };

static std::unordered_map<DWORD, std::unique_ptr<Proc>> g_procs;
static std::vector<Row> g_rows;
static std::vector<WinRef> g_wins;
static PFN_NtQSI g_NtQSI;
static BYTE* g_buf; static size_t g_bufSize = 1 << 20;
static LONGLONG g_qpcFreq, g_prevQpc;
static int g_nCpu = 1;
static std::wstring g_sysDir;

static std::wstring Lower(std::wstring s) { if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size()); return s; }
static std::wstring QueryPath(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return L"";
    wchar_t b[1024]; DWORD n = 1024; std::wstring r;
    if (QueryFullProcessImageNameW(h, 0, b, &n)) r.assign(b, n);
    CloseHandle(h);
    return r;
}

// ------------------------------------------------- background icon/name worker ----
struct Req { DWORD pid; LONGLONG create; std::wstring path; };
struct Res { DWORD pid; LONGLONG create; std::wstring name; int icon; };
static std::mutex g_qm; static std::condition_variable g_qcv; static std::deque<Req> g_q; static bool g_quit = false;
static std::thread g_worker;

static std::wstring FileDesc(const wchar_t* path) {
    DWORD dummy = 0;
    DWORD sz = GetFileVersionInfoSizeExW(FILE_VER_GET_LOCALISED, path, &dummy);
    if (!sz) return L"";
    std::vector<BYTE> buf(sz);
    if (!GetFileVersionInfoExW(FILE_VER_GET_LOCALISED, path, 0, sz, buf.data())) return L"";
    struct LT { WORD lang, cp; } *tr = nullptr; UINT n = 0;
    std::wstring r;
    if (VerQueryValueW(buf.data(), L"\\VarFileInfo\\Translation", (LPVOID*)&tr, &n) && n >= sizeof(LT)) {
        wchar_t sub[64]; swprintf(sub, 64, L"\\StringFileInfo\\%04x%04x\\FileDescription", tr[0].lang, tr[0].cp);
        wchar_t* v = nullptr; UINT vl = 0;
        if (VerQueryValueW(buf.data(), sub, (LPVOID*)&v, &vl) && vl > 1) r.assign(v);
    }
    return r;
}
static void WorkerMain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    std::unordered_map<std::wstring, std::pair<std::wstring, int>> cache;
    for (;;) {
        Req rq;
        {
            std::unique_lock<std::mutex> lk(g_qm);
            g_qcv.wait(lk, [] { return g_quit || !g_q.empty(); });
            if (g_quit) break;
            rq = std::move(g_q.front()); g_q.pop_front();
        }
        auto it = cache.find(rq.path);
        if (it == cache.end()) {
            std::wstring d = FileDesc(rq.path.c_str());
            int icon = -1;
            SHFILEINFOW sfi{};
            if (SHGetFileInfoW(rq.path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_SYSICONINDEX | SHGFI_SMALLICON)) icon = sfi.iIcon;
            it = cache.emplace(rq.path, std::make_pair(d, icon)).first;
        }
        Res* r = new Res{rq.pid, rq.create, it->second.first, it->second.second};
        if (!g_main || !PostMessageW(g_main, WM_RESOLVED, (WPARAM)r, 0)) delete r;
    }
    CoUninitialize();
}

// ------------------------------------------------------------- ETW network ----
static SRWLOCK g_netLock = SRWLOCK_INIT;
static std::unordered_map<ULONG, ULONGLONG> g_netMap, g_netTmp;
static TRACEHANDLE g_session = 0, g_trace = INVALID_PROCESSTRACE_HANDLE;
static std::thread g_etwThread;
static bool g_etwOk = false;
static const GUID kTcpIp = {0x9a280ac0, 0xc8e0, 0x11d1, {0x84, 0xe2, 0x00, 0xc0, 0x4f, 0xb9, 0x98, 0xa2}};
static const GUID kUdpIp = {0xbf3a50c5, 0xa9c9, 0x4988, {0xa0, 0x05, 0x2d, 0xf0, 0xb7, 0xc8, 0x0f, 0x80}};
static const GUID kSysTrace = {0x9e814aad, 0x3204, 0x11d2, {0x9a, 0x82, 0x00, 0x60, 0x08, 0xa8, 0x69, 0x39}};

struct PropBuf {
    alignas(8) BYTE b[sizeof(EVENT_TRACE_PROPERTIES) + 512];
    EVENT_TRACE_PROPERTIES* p() { return (EVENT_TRACE_PROPERTIES*)b; }
    void init() {
        memset(b, 0, sizeof b);
        EVENT_TRACE_PROPERTIES* t = p();
        t->Wnode.BufferSize = sizeof b;
        t->Wnode.Guid = kSysTrace;
        t->Wnode.ClientContext = 1;
        t->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
        t->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
        t->EnableFlags = EVENT_TRACE_FLAG_NETWORK_TCPIP;
        t->FlushTimer = 1;
        t->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
    }
};
static void WINAPI EtwCb(PEVENT_RECORD r) {
    UCHAR op = r->EventHeader.EventDescriptor.Opcode;
    if (op != 10 && op != 11 && op != 26 && op != 27) return;       // send/recv v4/v6
    if (!IsEqualGUID(r->EventHeader.ProviderId, kTcpIp) && !IsEqualGUID(r->EventHeader.ProviderId, kUdpIp)) return;
    if (r->UserDataLength < 8) return;
    const ULONG* d = (const ULONG*)r->UserData;                      // [0]=pid [1]=size
    AcquireSRWLockExclusive(&g_netLock);
    g_netMap[d[0]] += d[1];
    ReleaseSRWLockExclusive(&g_netLock);
}
static void StartEtw() {
    PropBuf pb; pb.init();
    ULONG st = StartTraceW(&g_session, KERNEL_LOGGER_NAMEW, pb.p());
    if (st != ERROR_SUCCESS) return;       // not elevated, or another kernel logger owns the name
    EVENT_TRACE_LOGFILEW lf{};
    lf.LoggerName = (LPWSTR)KERNEL_LOGGER_NAMEW;
    lf.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    lf.EventRecordCallback = EtwCb;
    g_trace = OpenTraceW(&lf);
    if (g_trace == INVALID_PROCESSTRACE_HANDLE) {
        PropBuf q; q.init(); ControlTraceW(g_session, KERNEL_LOGGER_NAMEW, q.p(), EVENT_TRACE_CONTROL_STOP);
        g_session = 0; return;
    }
    g_etwOk = true;
    g_etwThread = std::thread([] { TRACEHANDLE h = g_trace; ProcessTrace(&h, 1, nullptr, nullptr); });
}
static void StopEtw() {
    if (!g_session) return;
    PropBuf q; q.init();
    ControlTraceW(g_session, KERNEL_LOGGER_NAMEW, q.p(), EVENT_TRACE_CONTROL_STOP);
    if (g_trace != INVALID_PROCESSTRACE_HANDLE) CloseTrace(g_trace);
    if (g_etwThread.joinable()) g_etwThread.join();
    g_session = 0;
}

// ---------------------------------------------------------- system totals ----
static HANDLE g_disk[16]; static int g_nDisk = 0; static LONGLONG g_dq[16], g_di[16];
static void InitDisks() {
    for (int i = 0; i < 16; i++) {
        wchar_t n[64]; swprintf(n, 64, L"\\\\.\\PhysicalDrive%d", i);
        HANDLE h = CreateFileW(n, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) { g_disk[g_nDisk] = h; g_dq[g_nDisk] = 0; g_di[g_nDisk] = 0; g_nDisk++; }
    }
}
static double SampleDisk() {
    double best = 0;
    for (int i = 0; i < g_nDisk; i++) {
        DISK_PERFORMANCE dp; DWORD br = 0;
        if (!DeviceIoControl(g_disk[i], IOCTL_DISK_PERFORMANCE, nullptr, 0, &dp, sizeof dp, &br, nullptr)) continue;
        LONGLONG q = dp.QueryTime.QuadPart, idle = dp.IdleTime.QuadPart;
        if (g_dq[i]) {
            double dq = (double)(q - g_dq[i]), di = (double)(idle - g_di[i]);
            if (dq > 0) best = std::max(best, 100.0 * (1.0 - di / dq));
        }
        g_dq[i] = q; g_di[i] = idle;
    }
    return std::min(100.0, std::max(0.0, best));
}
static std::unordered_map<ULONG64, ULONG64> g_ifPrev;
static double SampleNetUtil(double dt) {
    PMIB_IF_TABLE2 t = nullptr;
    if (GetIfTable2(&t) != NO_ERROR || !t) return 0;
    double best = 0;
    for (ULONG i = 0; i < t->NumEntries; i++) {
        const MIB_IF_ROW2& r = t->Table[i];
        if (r.Type == IF_TYPE_SOFTWARE_LOOPBACK || r.OperStatus != IfOperStatusUp ||
            r.InterfaceAndOperStatusFlags.FilterInterface || !r.InterfaceAndOperStatusFlags.HardwareInterface) continue;
        ULONG64 bytes = r.InOctets + r.OutOctets, key = r.InterfaceLuid.Value;
        auto it = g_ifPrev.find(key);
        if (it != g_ifPrev.end() && bytes >= it->second && r.ReceiveLinkSpeed > 0 && r.ReceiveLinkSpeed != (ULONG64)-1) {
            double bps = (double)(bytes - it->second) * 8.0 / dt;
            best = std::max(best, bps / (double)r.ReceiveLinkSpeed * 100.0);
        }
        g_ifPrev[key] = bytes;
    }
    FreeMibTable(t);
    return std::min(100.0, best);
}
static ULONGLONG FT(const FILETIME& f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }

// ----------------------------------------------------------------- sampling ----
static BOOL CALLBACK EnumWnd(HWND h, LPARAM) {
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if ((ex & WS_EX_TOOLWINDOW) && !(ex & WS_EX_APPWINDOW)) return TRUE;
    if (GetWindowTextLengthW(h) == 0) return TRUE;
    DWORD cloaked = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked);
    if (cloaked) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    auto it = g_procs.find(pid);
    if (it == g_procs.end()) return TRUE;
    Proc* p = it->second.get();
    if (_wcsicmp(p->image.c_str(), L"ApplicationFrameHost.exe") == 0) {     // UWP: real owner is the CoreWindow's process
        HWND core = FindWindowExW(h, nullptr, L"Windows.UI.Core.CoreWindow", nullptr);
        if (!core) return TRUE;
        DWORD pid2 = 0; GetWindowThreadProcessId(core, &pid2);
        auto it2 = g_procs.find(pid2);
        if (it2 == g_procs.end()) return TRUE;
        p = it2->second.get();
    }
    p->hasWin = true;
    if (IsHungAppWindow(h)) p->hung = true;
    g_wins.push_back({p->pid, h});
    return TRUE;
}

static double g_cpuTotal = 0, g_memPct = 0, g_diskPct = 0, g_netPct = 0;
static ULONGLONG g_pI, g_pK, g_pU;

static void Sample() {
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    double dt = g_prevQpc ? (double)(now.QuadPart - g_prevQpc) / (double)g_qpcFreq : 1.0;
    if (dt < 0.05) dt = 0.05;
    g_prevQpc = now.QuadPart;
    const double wall100 = dt * 1e7;

    ULONG ret = 0; NTSTATUS st;
    for (;;) {
        st = g_NtQSI(5 /*SystemProcessInformation*/, g_buf, (ULONG)g_bufSize, &ret);
        if (st == (NTSTATUS)0xC0000004) {
            g_bufSize = (size_t)ret + (256 << 10);
            BYTE* nb = (BYTE*)realloc(g_buf, g_bufSize);
            if (!nb) return;
            g_buf = nb; continue;
        }
        break;
    }
    if (st < 0) return;

    { AcquireSRWLockExclusive(&g_netLock); g_netTmp.swap(g_netMap); ReleaseSRWLockExclusive(&g_netLock); }

    BYTE* ptr = g_buf;
    for (;;) {
        SPI* s = (SPI*)ptr;
        DWORD pid = (DWORD)(ULONG_PTR)s->UniqueProcessId;
        if (pid != 0) {
            ULONGLONG cur = (ULONGLONG)(s->UserTime.QuadPart + s->KernelTime.QuadPart);
            ULONGLONG io = (ULONGLONG)(s->ReadTransferCount.QuadPart + s->WriteTransferCount.QuadPart);
            auto it = g_procs.find(pid);
            if (it != g_procs.end() && it->second->create != s->CreateTime.QuadPart) { g_procs.erase(it); it = g_procs.end(); }
            Proc* pr; bool isNew = (it == g_procs.end());
            if (isNew) {
                auto up = std::make_unique<Proc>();
                pr = up.get();
                pr->pid = pid; pr->ppid = (DWORD)(ULONG_PTR)s->InheritedFromUniqueProcessId;
                pr->session = s->SessionId; pr->create = s->CreateTime.QuadPart;
                if (s->ImageName.Buffer && s->ImageName.Length) pr->image.assign(s->ImageName.Buffer, s->ImageName.Length / 2);
                else pr->image = L"Unknown";
                pr->path = QueryPath(pid);
                std::wstring nm = pr->image;
                if (nm.size() > 4 && _wcsicmp(nm.c_str() + nm.size() - 4, L".exe") == 0) nm.resize(nm.size() - 4);
                pr->name = nm;
                pr->key = Lower(pr->path.empty() ? pr->image : pr->path);
                pr->isWin = pr->path.empty() ? (pr->session == 0) : (pr->key.rfind(g_sysDir, 0) == 0);
                if (pr->path.empty()) {
                    static const wchar_t* kSys[] = {L"csrss.exe", L"dwm.exe", L"fontdrvhost.exe", L"winlogon.exe",
                                                    L"wininit.exe", L"smss.exe", L"lsass.exe", L"services.exe", L"svchost.exe"};
                    for (const wchar_t* sname : kSys) if (_wcsicmp(pr->image.c_str(), sname) == 0) { pr->isWin = true; break; }
                }
                pr->cpuPrev = cur; pr->ioPrev = io;
                if (!pr->path.empty()) {
                    { std::lock_guard<std::mutex> lk(g_qm); g_q.push_back({pid, pr->create, pr->path}); }
                    g_qcv.notify_one();
                }
                g_procs[pid] = std::move(up);
            } else {
                pr = it->second.get();
                ULONGLONG dc = cur >= pr->cpuPrev ? cur - pr->cpuPrev : 0;
                ULONGLONG di = io >= pr->ioPrev ? io - pr->ioPrev : 0;
                pr->cpu = std::min(100.0, (double)dc / (wall100 * g_nCpu) * 100.0);
                pr->disk = (double)di / dt / 1048576.0;
                pr->cpuPrev = cur; pr->ioPrev = io;
            }
            auto nit = g_netTmp.find(pid);
            pr->net = nit == g_netTmp.end() ? 0.0 : (double)nit->second * 8.0 / dt / 1e6;
            pr->mem = (ULONGLONG)s->WorkingSetPrivateSize.QuadPart;
            if (!pr->mem) pr->mem = (ULONGLONG)s->WorkingSetSize;
            pr->seen = true; pr->hasWin = false; pr->hung = false;
        }
        if (!s->NextEntryOffset) break;
        ptr += s->NextEntryOffset;
    }
    g_netTmp.clear();
    for (auto it = g_procs.begin(); it != g_procs.end();) {
        if (!it->second->seen) it = g_procs.erase(it);
        else { it->second->seen = false; ++it; }
    }

    g_wins.clear();
    EnumWindows(EnumWnd, 0);

    // totals ---------------------------------------------------------------
    FILETIME fi, fk, fu;
    if (GetSystemTimes(&fi, &fk, &fu)) {
        ULONGLONG I = FT(fi), K = FT(fk), U = FT(fu);
        if (g_pK || g_pU) {
            double tot = (double)((K - g_pK) + (U - g_pU)), idle = (double)(I - g_pI);
            g_cpuTotal = tot > 0 ? std::min(100.0, std::max(0.0, 100.0 * (1.0 - idle / tot))) : 0;
        }
        g_pI = I; g_pK = K; g_pU = U;
    }
    MEMORYSTATUSEX ms{sizeof ms};
    if (GlobalMemoryStatusEx(&ms)) g_memPct = ms.dwMemoryLoad;
    g_diskPct = SampleDisk();
    g_netPct = SampleNetUtil(dt);

    g_hdrPct[0] = g_cpuTotal; g_hdrPct[1] = g_memPct; g_hdrPct[2] = g_diskPct; g_hdrPct[3] = g_netPct;
    for (int i = 0; i < 4; i++) {
        g_hdrT[i] = THdr(g_hdrPct[i]);
        swprintf(g_hdrTxt[i], 16, L"%d%%", (int)(g_hdrPct[i] + 0.5));
    }
}

// ----------------------------------------------------------- row building ----
static bool RowLess(const Row& a, const Row& b) {
    int c = 0;
    switch (g_sortCol) {
        case 0: c = _wcsicmp(a.p->name.c_str(), b.p->name.c_str()); break;
        case 1: c = (int)a.hung - (int)b.hung; break;
        case 2: c = a.cpu < b.cpu ? -1 : a.cpu > b.cpu ? 1 : 0; break;
        case 3: c = a.mem < b.mem ? -1 : a.mem > b.mem ? 1 : 0; break;
        case 4: c = a.disk < b.disk ? -1 : a.disk > b.disk ? 1 : 0; break;
        case 5: c = a.net < b.net ? -1 : a.net > b.net ? 1 : 0; break;
    }
    if (!g_sortAsc) c = -c;
    if (c) return c < 0;
    int n = _wcsicmp(a.p->name.c_str(), b.p->name.c_str());
    if (n) return n < 0;
    return a.p->pid < b.p->pid;
}
static Row MakeRow(uint8_t kind, Proc* p) {
    Row r; r.kind = kind; r.p = p; r.cpu = p->cpu; r.mem = p->mem; r.disk = p->disk; r.net = p->net; r.hung = p->hung;
    return r;
}

static void BuildRows() {
    g_rows.clear();
    struct App { Proc* rep; std::vector<Proc*> procs; };
    std::vector<App> apps;
    std::unordered_map<std::wstring, int> appIdx;
    for (auto& kv : g_procs) {
        Proc* p = kv.second.get();
        if (!p->hasWin) continue;
        auto r = appIdx.emplace(p->key, (int)apps.size());
        if (r.second) apps.push_back({p, {}});
        else if (p->pid < apps[r.first->second].rep->pid) apps[r.first->second].rep = p;
    }
    std::vector<Row> bg, win;
    for (auto& kv : g_procs) {
        Proc* p = kv.second.get();
        auto it = appIdx.find(p->key);
        if (it != appIdx.end()) apps[it->second].procs.push_back(p);
        else if (p->isWin) win.push_back(MakeRow(2, p));
        else bg.push_back(MakeRow(2, p));
    }
    std::vector<Row> appRows;
    for (int i = 0; i < (int)apps.size(); i++) {
        App& a = apps[i];
        Row r = MakeRow(1, a.rep);
        r.cpu = r.disk = r.net = 0; r.mem = 0; r.hung = false;
        for (Proc* p : a.procs) { r.cpu += p->cpu; r.disk += p->disk; r.net += p->net; r.mem += p->mem; r.hung |= p->hung; }
        r.cpu = std::min(100.0, r.cpu);
        r.count = (int)a.procs.size(); r.aux = i;
        r.expandable = !g_simple && r.count > 1;
        if (r.expandable && g_expandAllPending) g_expanded.insert(a.rep->key);
        r.expanded = r.expandable && g_expanded.count(a.rep->key) > 0;
        appRows.push_back(r);
    }
    g_expandAllPending = false;
    std::sort(appRows.begin(), appRows.end(), RowLess);

    if (g_simple) {
        for (auto& r : appRows) g_rows.push_back(r);
        return;
    }
    std::sort(bg.begin(), bg.end(), RowLess);
    std::sort(win.begin(), win.end(), RowLess);

    auto header = [&](int gid, int count) {
        Row h; h.kind = 0; h.group = (uint8_t)gid; h.count = count; h.expandable = true; h.expanded = !g_groupCollapsed[gid];
        g_rows.push_back(h);
    };
    if (!appRows.empty()) {
        header(0, (int)appRows.size());
        if (!g_groupCollapsed[0]) {
            for (auto& r : appRows) {
                g_rows.push_back(r);
                if (r.expanded) {
                    std::vector<Row> kids;
                    for (Proc* p : apps[r.aux].procs) kids.push_back(MakeRow(3, p));
                    std::sort(kids.begin(), kids.end(), RowLess);
                    for (auto& k : kids) g_rows.push_back(k);
                }
            }
        }
    }
    if (!bg.empty())  { header(1, (int)bg.size());  if (!g_groupCollapsed[1]) for (auto& r : bg)  g_rows.push_back(r); }
    if (!win.empty()) { header(2, (int)win.size()); if (!g_groupCollapsed[2]) for (auto& r : win) g_rows.push_back(r); }
}

// --------------------------------------------------------------- selection ----
static struct { bool has = false; int kind = 0, group = 0; DWORD pid = 0; std::wstring key; } g_sel;
static int g_selIdx = -1;
static bool g_inRefresh = false;
static void SetSelFromRow(const Row& r) {
    g_sel.has = true; g_sel.kind = r.kind; g_sel.group = r.group;
    g_sel.pid = r.p ? r.p->pid : 0;
    g_sel.key = (r.kind == 1 && r.p) ? r.p->key : std::wstring();
}
static bool MatchSel(const Row& r) {
    if (r.kind != g_sel.kind) return false;
    if (r.kind == 0) return r.group == g_sel.group;
    if (r.kind == 1) return r.p->key == g_sel.key;
    return r.p->pid == g_sel.pid;
}
static RECT BotRect() { RECT c; GetClientRect(g_main, &c); RECT r = {0, c.bottom - g_bottomH, c.right, c.bottom}; return r; }
static RECT TopRect() { RECT c; GetClientRect(g_main, &c); RECT r = {0, 0, c.right, g_menuH + g_tabH}; return r; }

static void ApplyRows() {
    g_inRefresh = true;
    ListView_SetItemCountEx(g_list, (int)g_rows.size(), LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    int found = -1;
    if (g_sel.has) {
        for (int i = 0; i < (int)g_rows.size(); i++) if (MatchSel(g_rows[i])) { found = i; break; }
        if (found < 0) g_sel.has = false;
    }
    if (found != g_selIdx) {
        ListView_SetItemState(g_list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        if (found >= 0) ListView_SetItemState(g_list, found, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    g_selIdx = found;
    g_inRefresh = false;
    InvalidateRect(g_list, nullptr, FALSE);
    if (g_hdr) InvalidateRect(g_hdr, nullptr, FALSE);
    RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
}
static void Refresh() { Sample(); BuildRows(); ApplyRows(); }
static void Rebuild() { BuildRows(); ApplyRows(); }

// ------------------------------------------------------------------- text ----
static void CellText(const Row& r, int col, wchar_t* b, int n) {
    b[0] = 0;
    if (r.kind == 0) { if (col == 0) swprintf(b, n, L"%ls (%d)", kGroupName[r.group], r.count); return; }
    switch (col) {
        case 0:
            if (r.kind == 1 && r.count > 1) swprintf(b, n, L"%ls (%d)", r.p->name.c_str(), r.count);
            else lstrcpynW(b, r.p->name.c_str(), n);
            break;
        case 1: if (r.hung) lstrcpynW(b, L"Not responding", n); break;
        case 2: if (r.cpu < 0.05) lstrcpynW(b, L"0%", n); else swprintf(b, n, L"%.1f%%", r.cpu); break;
        case 3: { double mb = (double)r.mem / 1048576.0;
                  if (mb < 1024.0) swprintf(b, n, L"%.1f MB", mb); else swprintf(b, n, L"%.2f GB", mb / 1024.0); break; }
        case 4: if (r.disk < 0.05) lstrcpynW(b, L"0 MB/s", n); else swprintf(b, n, L"%.1f MB/s", r.disk); break;
        case 5: if (r.net < 0.05) lstrcpynW(b, L"0 Mbps", n); else swprintf(b, n, L"%.1f Mbps", r.net); break;
    }
}

// ------------------------------------------------------ list cell painting ----
static bool g_curSel = false;
static void DrawCell(NMLVCUSTOMDRAW* cd) {
    HDC dc = cd->nmcd.hdc;
    int idx = (int)cd->nmcd.dwItemSpec, col = cd->iSubItem;
    if (idx < 0 || idx >= (int)g_rows.size() || col < 0 || col > 5) return;
    RECT hr;
    if (!Header_GetItemRect(g_hdr, col, &hr)) return;
    POINT o = {0, 0}; MapWindowPoints(g_hdr, g_list, &o, 1);
    RECT ir;
    if (!ListView_GetItemRect(g_list, idx, &ir, LVIR_BOUNDS)) return;
    RECT rc = {hr.left + o.x, ir.top, hr.right + o.x, ir.bottom};
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;

    const Row& r = g_rows[idx];
    COLORREF bg = g_curSel ? C_SEL : C_LIST;
    if (!g_curSel && r.kind != 0 && col >= 2) {
        float t = 0;
        switch (col) { case 2: t = TCpu(r.cpu); break; case 3: t = TMem(r.mem); break; case 4: t = TDisk(r.disk); break; case 5: t = TNet(r.net); break; }
        if (t > 0) bg = Heat(t);
    }
    Fill(dc, rc, bg);
    COLORREF fg = g_curSel ? RGB(255, 255, 255) : C_TEXT;
    wchar_t buf[160];

    if (col == 0) {
        int lvl = r.kind == 0 ? 0 : (r.kind == 3 ? 2 : 1);
        int x = rc.left + S(6) + lvl * S(18);
        int cy = (rc.top + rc.bottom) / 2;
        if (r.expandable) {
            int s = std::max(3, S(3));
            if (r.expanded) Chevron(dc, x + S(3), cy - s / 2, s, 1);
            else            Chevron(dc, x + S(5), cy - s, s, 0);
        }
        x += S(18);
        if (r.kind != 0) {
            int ic = r.p->icon >= 0 ? r.p->icon : g_genericIcon;
            if (g_sysIL) ImageList_DrawEx(g_sysIL, ic, dc, x, cy - g_iconPx / 2, g_iconPx, g_iconPx, CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
            x += g_iconPx + S(6);
        }
        CellText(r, 0, buf, 160);
        RECT tr = {x, rc.top, rc.right - S(4), rc.bottom};
        Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, r.kind == 0 ? C_GROUP : fg, r.kind == 0 ? g_fontB : g_font);
    } else if (r.kind != 0) {
        CellText(r, col, buf, 160);
        RECT tr = rc;
        if (col >= 2) { tr.right -= S(8); Txt(dc, buf, tr, DT_VCENTER | DT_RIGHT, fg, g_font); }
        else          { tr.left += S(6);  Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, fg, g_font); }
    }
}
static LRESULT ListCustomDraw(NMLVCUSTOMDRAW* cd) {
    switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT:
            g_curSel = (ListView_GetItemState(g_list, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
            return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: DrawCell(cd); return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}

// ---------------------------------------------------------- header painting ----
static void PaintHeader(HWND h, HDC dc) {
    RECT cr; GetClientRect(h, &cr);
    Fill(dc, cr, C_CHROME);
    int n = Header_GetItemCount(h);
    for (int i = 0; i < n; i++) {
        RECT ir; if (!Header_GetItemRect(h, i, &ir) || ir.right <= ir.left) continue;
        COLORREF bg = C_CHROME;
        if (i >= 2 && i <= 5 && g_hdrT[i - 2] > 0) bg = Heat(g_hdrT[i - 2]);
        if (i == g_hdrHot) bg = Brighten(bg, 14);
        Fill(dc, ir, bg);
        RECT dv = {ir.right - 1, ir.top + S(8), ir.right, ir.bottom - S(4)}; Fill(dc, dv, C_LINE);
        if (i == g_sortCol) {
            int s = std::max(2, S(3));
            Chevron(dc, (ir.left + ir.right) / 2 - s, ir.top + S(5), s, g_sortAsc ? 2 : 1);
        }
        if (i >= 2) {
            RECT pr = {ir.left, ir.top + S(10), ir.right - S(8), ir.top + S(32)};
            Txt(dc, g_hdrTxt[i - 2], pr, DT_RIGHT | DT_VCENTER, C_TEXT, g_fontPct);
            RECT nr = {ir.left, cr.bottom - S(24), ir.right - S(8), cr.bottom - S(4)};
            Txt(dc, kCols[i], nr, DT_RIGHT | DT_VCENTER, i == g_hdrHot ? C_TEXT : C_DIM, g_font);
        } else {
            RECT nr = {ir.left + S(6), cr.bottom - S(24), ir.right - S(4), cr.bottom - S(4)};
            Txt(dc, kCols[i], nr, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, i == g_hdrHot ? C_TEXT : C_DIM, g_font);
        }
    }
    RECT bl = {0, cr.bottom - 1, cr.right, cr.bottom}; Fill(dc, bl, C_LINE);
}
static LRESULT CALLBACK HeaderProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
            RECT cr; GetClientRect(h, &cr);
            { MemDC mem(dc, cr); PaintHeader(h, mem.dc); }
            EndPaint(h, &ps);
            return 0;
        }
        case HDM_LAYOUT: {
            LRESULT r = DefSubclassProc(h, m, w, l);
            HDLAYOUT* hl = (HDLAYOUT*)l;
            if (hl && hl->pwpos && hl->prc) { hl->pwpos->cy = g_hdrH; hl->prc->top = hl->pwpos->y + g_hdrH; }
            return r;
        }
        case WM_MOUSEMOVE: {
            HDHITTESTINFO hti{}; hti.pt = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            int it = (int)SendMessageW(h, HDM_HITTEST, 0, (LPARAM)&hti);
            if (!(hti.flags & HHT_ONHEADER)) it = -1;
            if (it != g_hdrHot) { g_hdrHot = it; InvalidateRect(h, nullptr, FALSE); }
            TRACKMOUSEEVENT te = {sizeof te, TME_LEAVE, h, 0}; TrackMouseEvent(&te);
            break;
        }
        case WM_MOUSELEAVE: if (g_hdrHot != -1) { g_hdrHot = -1; InvalidateRect(h, nullptr, FALSE); } break;
        case WM_NCDESTROY: RemoveWindowSubclass(h, HeaderProc, 1); break;
    }
    return DefSubclassProc(h, m, w, l);
}

// ------------------------------------------------------------ GDI lifetime ----
static HFONT MakeFont(int px, int weight) {
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}
static void RebuildGdi() {
    if (g_font) DeleteObject(g_font);
    if (g_fontB) DeleteObject(g_fontB);
    if (g_fontPct) DeleteObject(g_fontPct);
    if (g_penChev) DeleteObject(g_penChev);
    g_font = MakeFont(MulDiv(9, g_dpi, 72), FW_NORMAL);
    g_fontB = MakeFont(MulDiv(9, g_dpi, 72), FW_SEMIBOLD);
    g_fontPct = MakeFont(MulDiv(13, g_dpi, 72), FW_NORMAL);
    g_penChev = CreatePen(PS_SOLID, std::max(1, S(1)), C_DIM);
    g_menuH = S(24); g_tabH = S(28); g_bottomH = S(48); g_hdrH = S(56); g_rowH = S(24); g_iconPx = S(16);
    if (g_list) {
        SendMessageW(g_list, WM_SETFONT, (WPARAM)g_font, TRUE);
        HIMAGELIST il = ImageList_Create(1, g_rowH, ILC_COLOR32, 1, 1);      // controls row height only
        HIMAGELIST old = ListView_SetImageList(g_list, il, LVSIL_SMALL);
        if (old) ImageList_Destroy(old);
    }
}

// -------------------------------------------------------------- dark mode ----
static void InitDarkMode() {
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!ux) return;
    typedef int(WINAPI * FnMode)(int);
    typedef void(WINAPI * FnFlush)();
    FnMode setMode = (FnMode)GetProcAddress(ux, MAKEINTRESOURCEA(135));   // SetPreferredAppMode / AllowDarkModeForApp
    FnFlush flush = (FnFlush)GetProcAddress(ux, MAKEINTRESOURCEA(136));   // FlushMenuThemes
    if (setMode) setMode(2 /*ForceDark*/);
    if (flush) flush();
}
static void DarkWindow(HWND h) {
    BOOL dark = TRUE;
    if (FAILED(DwmSetWindowAttribute(h, 20, &dark, sizeof dark))) DwmSetWindowAttribute(h, 19, &dark, sizeof dark);
    COLORREF cap = C_CHROME, txt = RGB(235, 235, 235);       // Windows 11 caption colours (ignored on Win10)
    DwmSetWindowAttribute(h, 35, &cap, sizeof cap);
    DwmSetWindowAttribute(h, 36, &txt, sizeof txt);
    typedef BOOL(WINAPI * FnAllow)(HWND, BOOL);
    static FnAllow allow = (FnAllow)GetProcAddress(GetModuleHandleW(L"uxtheme.dll"), MAKEINTRESOURCEA(133));
    if (allow) allow(h, TRUE);
}

// ------------------------------------------------------------- layout / UI ----
static void ComputeChrome() {
    HDC dc = GetDC(g_main);
    HGDIOBJ o = SelectObject(dc, g_font);
    int x = S(4);
    for (int i = 0; i < 3; i++) {
        SIZE sz; GetTextExtentPoint32W(dc, kMenus[i], lstrlenW(kMenus[i]), &sz);
        int w = sz.cx + S(20); g_menuRc[i] = {x, 0, x + w, g_menuH}; x += w;
    }
    x = S(6);
    for (int i = 0; i < 7; i++) {
        SIZE sz; GetTextExtentPoint32W(dc, kTabs[i], lstrlenW(kTabs[i]), &sz);
        int w = sz.cx + S(28); g_tabRc[i] = {x, g_menuH, x + w, g_menuH + g_tabH}; x += w;
    }
    SelectObject(dc, o); ReleaseDC(g_main, dc);
}
static void Layout() {
    if (!g_main || !g_list) return;
    RECT c; GetClientRect(g_main, &c);
    int top = g_menuH + g_tabH, bottom = c.bottom - g_bottomH;
    int h = std::max(0, bottom - top);
    MoveWindow(g_list, 0, top, c.right, h, TRUE);
    SendMessageW(g_list, WM_SIZE, SIZE_RESTORED, MAKELPARAM(c.right, h));
    if (g_simple) ListView_SetColumnWidth(g_list, 0, std::max(100, (int)c.right - GetSystemMetrics(SM_CXVSCROLL)));
}
static void ApplyColumnDefaults() {
    for (int i = 0; i < 6; i++) { g_colW[i] = S(kColW[i]); ListView_SetColumnWidth(g_list, i, g_colW[i]); }
}
static void SetTab(int t) {
    g_tab = t;
    ShowWindow(g_list, t == 0 ? SW_SHOW : SW_HIDE);
    InvalidateRect(g_main, nullptr, FALSE);
    if (t == 0) SetFocus(g_list);
}
static void SetSimple(bool s) {
    if (s == g_simple) return;
    g_simple = s;
    LONG_PTR st = GetWindowLongPtrW(g_list, GWL_STYLE);
    if (s) {
        for (int i = 0; i < 6; i++) g_colW[i] = ListView_GetColumnWidth(g_list, i);
        for (int i = 1; i < 6; i++) ListView_SetColumnWidth(g_list, i, 0);
        st |= LVS_NOCOLUMNHEADER;
    } else {
        st &= ~(LONG_PTR)LVS_NOCOLUMNHEADER;
        for (int i = 0; i < 6; i++) ListView_SetColumnWidth(g_list, i, g_colW[i]);
    }
    SetWindowLongPtrW(g_list, GWL_STYLE, st);
    Layout();
    Rebuild();
    RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
}
static bool EndEnabled() { return g_selIdx >= 0 && g_selIdx < (int)g_rows.size() && g_rows[g_selIdx].kind != 0; }
static RECT BtnRect(int which) {
    RECT c; GetClientRect(g_main, &c);
    int h = S(28), y = c.bottom - g_bottomH + (g_bottomH - h) / 2;
    if (which == 0) return RECT{S(14), y, S(14) + S(120), y + h};
    return RECT{c.right - S(14) - S(96), y, c.right - S(14), y + h};
}
static void DrawButton(HDC dc, RECT r, const wchar_t* text, bool enabled, bool hot, bool down, int chev) {
    COLORREF bg = !enabled ? RGB(42, 42, 42) : down ? RGB(46, 46, 46) : hot ? RGB(76, 76, 76) : RGB(58, 58, 58);
    Fill(dc, r, bg);
    Frame(dc, r, hot && enabled ? C_ACCENT : RGB(92, 92, 92));
    COLORREF fg = enabled ? C_TEXT : RGB(110, 110, 110);
    RECT tr = r;
    if (chev >= 0) {
        tr.left += S(24);
        SelectObject(dc, g_penChev);
        HPEN p = CreatePen(PS_SOLID, std::max(1, S(1)), fg); HGDIOBJ o = SelectObject(dc, p);
        int s = std::max(3, S(4)); POINT pt[3];
        int x = r.left + S(10), cy = (r.top + r.bottom) / 2;
        if (chev == 0) { pt[0] = {x, cy + s / 2}; pt[1] = {x + s, cy - s / 2}; pt[2] = {x + 2 * s, cy + s / 2}; }
        else           { pt[0] = {x, cy - s / 2}; pt[1] = {x + s, cy + s / 2}; pt[2] = {x + 2 * s, cy - s / 2}; }
        Polyline(dc, pt, 3);
        SelectObject(dc, o); DeleteObject(p);
        Txt(dc, text, tr, DT_VCENTER | DT_LEFT, fg, g_font);
    } else Txt(dc, text, tr, DT_VCENTER | DT_CENTER, fg, g_font);
}
static void PaintMain(HDC dc, const RECT& paint) {
    RECT c; GetClientRect(g_main, &c);
    RECT tmp, top = TopRect(), bot = BotRect();
    if (IntersectRect(&tmp, &paint, &top)) {
        MemDC m(dc, top);
        Fill(m.dc, top, C_CHROME);
        for (int i = 0; i < 3; i++) {
            if (i == g_hotMenu || i == g_menuOpen) Fill(m.dc, g_menuRc[i], i == g_menuOpen ? RGB(64, 64, 64) : C_HOT);
            Txt(m.dc, kMenus[i], g_menuRc[i], DT_CENTER | DT_VCENTER, C_TEXT, g_font);
        }
        for (int i = 0; i < 7; i++) {
            RECT r = g_tabRc[i];
            if (i == g_tab) {
                Fill(m.dc, r, RGB(46, 46, 46));
                RECT ul = {r.left, r.bottom - std::max(2, S(2)), r.right, r.bottom}; Fill(m.dc, ul, C_ACCENT);
            } else if (i == g_hotTab) Fill(m.dc, r, C_HOT);
            Txt(m.dc, kTabs[i], r, DT_CENTER | DT_VCENTER, i == g_tab ? RGB(255, 255, 255) : RGB(195, 195, 195), g_font);
        }
    }
    if (IntersectRect(&tmp, &paint, &bot)) {
        MemDC m(dc, bot);
        Fill(m.dc, bot, C_CHROME);
        RECT ln = {bot.left, bot.top, bot.right, bot.top + 1}; Fill(m.dc, ln, C_LINE);
        if (g_tab == 0) {
            DrawButton(m.dc, BtnRect(0), g_simple ? L"More details" : L"Fewer details", true, g_hotBtn == 0, g_downBtn == 0, g_simple ? 1 : 0);
            bool en = EndEnabled();
            DrawButton(m.dc, BtnRect(1), L"End task", en, en && g_hotBtn == 1, en && g_downBtn == 1, -1);
        }
    }
    if (g_tab != 0) {
        RECT ct = {0, g_menuH + g_tabH, c.right, c.bottom - g_bottomH};
        if (IntersectRect(&tmp, &paint, &ct)) {
            Fill(dc, ct, C_LIST);
            wchar_t msg[96]; swprintf(msg, 96, L"The \"%ls\" tab isn't implemented yet.", kTabs[g_tab]);
            Txt(dc, msg, ct, DT_CENTER | DT_VCENTER, C_DIM, g_font);
        }
    }
}

// --------------------------------------------------------------- commands ----
static void ToggleRow(int idx) {
    if (idx < 0 || idx >= (int)g_rows.size()) return;
    const Row& r = g_rows[idx];
    if (r.kind == 0) g_groupCollapsed[r.group] = !g_groupCollapsed[r.group];
    else if (r.kind == 1 && r.expandable) {
        if (r.expanded) g_expanded.erase(r.p->key); else g_expanded.insert(r.p->key);
    } else return;
    Rebuild();
}
static void SetExpanded(int idx, bool want) {
    if (idx < 0 || idx >= (int)g_rows.size()) return;
    const Row& r = g_rows[idx];
    if (!r.expandable || r.expanded == want) return;
    ToggleRow(idx);
}
static void SetSpeed(int cmd) {
    g_speedCmd = cmd;
    g_paused = cmd == IDM_SPEED_PAUSED;
    g_interval = cmd == IDM_SPEED_HIGH ? 500 : cmd == IDM_SPEED_LOW ? 4000 : 1000;
    KillTimer(g_main, ID_TIMER);
    if (!g_paused) SetTimer(g_main, ID_TIMER, g_interval, nullptr);
}
static void EndSelectedTask() {
    if (!EndEnabled()) return;
    Row r = g_rows[g_selIdx];
    std::vector<Proc*> targets;
    if (r.kind == 1) { for (auto& kv : g_procs) if (kv.second->key == r.p->key) targets.push_back(kv.second.get()); }
    else targets.push_back(r.p);
    if (r.kind == 1 && !r.hung) {
        bool posted = false;
        for (auto& w : g_wins) {
            auto it = g_procs.find(w.pid);
            if (it != g_procs.end() && it->second->key == r.p->key) { PostMessageW(w.hwnd, WM_CLOSE, 0, 0); posted = true; }
        }
        if (posted) return;
    }
    if (r.p->isWin && r.kind != 1) {
        if (MessageBoxW(g_main, L"Ending a Windows process can make the system unstable or shut it down immediately, "
                                L"and unsaved data will be lost.\n\nEnd it anyway?",
                        L"Task Manager", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    for (Proc* t : targets) {
        HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, t->pid);
        if (h) { TerminateProcess(h, 1); CloseHandle(h); }
    }
}
static void RunDialog() {
    typedef void(WINAPI * Fn)(HWND, HICON, LPCWSTR, LPCWSTR, LPCWSTR, UINT);
    Fn f = (Fn)GetProcAddress(GetModuleHandleW(L"shell32.dll"), MAKEINTRESOURCEA(61));
    if (f) f(g_main, nullptr, nullptr, L"Create new task",
             L"Type the name of a program, folder, document, or Internet resource, and Windows will open it for you.", 0);
}
static void DoCommand(int id) {
    switch (id) {
        case IDM_RUN: RunDialog(); break;
        case IDM_EXIT: DestroyWindow(g_main); break;
        case IDM_TOP:
            g_topmost = !g_topmost;
            SetWindowPos(g_main, g_topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            break;
        case IDM_REFRESH: Refresh(); break;
        case IDM_SPEED_HIGH: case IDM_SPEED_NORMAL: case IDM_SPEED_LOW: case IDM_SPEED_PAUSED: SetSpeed(id); break;
        case IDM_EXPANDALL: g_expandAllPending = true; for (auto& g : g_groupCollapsed) g = false; Rebuild(); break;
        case IDM_COLLAPSEALL: g_expanded.clear(); Rebuild(); break;
        case IDM_ENDTASK: EndSelectedTask(); break;
        case IDM_TOGGLE: ToggleRow(g_selIdx); break;
        case IDM_OPENLOC:
            if (EndEnabled() && !g_rows[g_selIdx].p->path.empty()) {
                std::wstring a = L"/select,\"" + g_rows[g_selIdx].p->path + L"\"";
                ShellExecuteW(g_main, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOW);
            }
            break;
        case IDM_SEARCH:
            if (EndEnabled()) {
                std::wstring q = L"https://www.bing.com/search?q=";
                for (wchar_t ch : g_rows[g_selIdx].p->image) q += (ch == L' ') ? std::wstring(L"%20") : std::wstring(1, ch);
                ShellExecuteW(g_main, L"open", q.c_str(), nullptr, nullptr, SW_SHOW);
            }
            break;
        case IDM_PROPS:
            if (EndEnabled() && !g_rows[g_selIdx].p->path.empty()) {
                SHELLEXECUTEINFOW sei{sizeof sei};
                sei.fMask = SEE_MASK_INVOKEIDLIST; sei.hwnd = g_main; sei.lpVerb = L"properties";
                sei.lpFile = g_rows[g_selIdx].p->path.c_str(); sei.nShow = SW_SHOW;
                ShellExecuteExW(&sei);
            }
            break;
    }
}
static void ShowMenuBar(int i) {
    HMENU m = CreatePopupMenu();
    if (i == 0) {
        AppendMenuW(m, MF_STRING, IDM_RUN, L"Run new task");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, IDM_EXIT, L"Exit");
    } else if (i == 1) {
        AppendMenuW(m, MF_STRING | (g_topmost ? MF_CHECKED : 0), IDM_TOP, L"Always on top");
    } else {
        AppendMenuW(m, MF_STRING, IDM_REFRESH, L"Refresh now\tF5");
        HMENU sub = CreatePopupMenu();
        AppendMenuW(sub, MF_STRING, IDM_SPEED_HIGH, L"High");
        AppendMenuW(sub, MF_STRING, IDM_SPEED_NORMAL, L"Normal");
        AppendMenuW(sub, MF_STRING, IDM_SPEED_LOW, L"Low");
        AppendMenuW(sub, MF_STRING, IDM_SPEED_PAUSED, L"Paused");
        CheckMenuRadioItem(sub, IDM_SPEED_HIGH, IDM_SPEED_PAUSED, g_speedCmd, MF_BYCOMMAND);
        AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"Update speed");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, IDM_EXPANDALL, L"Expand all");
        AppendMenuW(m, MF_STRING, IDM_COLLAPSEALL, L"Collapse all");
    }
    POINT pt = {g_menuRc[i].left, g_menuRc[i].bottom}; ClientToScreen(g_main, &pt);
    g_menuOpen = i; RECT tr = TopRect(); InvalidateRect(g_main, &tr, FALSE); UpdateWindow(g_main);
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, g_main, nullptr);
    DestroyMenu(m);
    g_menuOpen = -1; InvalidateRect(g_main, &tr, FALSE);
    if (cmd) PostMessageW(g_main, WM_COMMAND, cmd, 0);
}
static void ShowContextMenu(POINT screen) {
    if (g_selIdx < 0 || g_selIdx >= (int)g_rows.size()) return;
    const Row& r = g_rows[g_selIdx];
    HMENU m = CreatePopupMenu();
    if (r.expandable) AppendMenuW(m, MF_STRING, IDM_TOGGLE, r.expanded ? L"Collapse" : L"Expand");
    if (r.kind != 0) {
        AppendMenuW(m, MF_STRING, IDM_ENDTASK, L"End task");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        UINT f = r.p->path.empty() ? MF_GRAYED : 0;
        AppendMenuW(m, MF_STRING | f, IDM_OPENLOC, L"Open file location");
        AppendMenuW(m, MF_STRING, IDM_SEARCH, L"Search online");
        AppendMenuW(m, MF_STRING | f, IDM_PROPS, L"Properties");
    }
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd) DoCommand(cmd);
}

// -------------------------------------------------------------- notifications ----
static LRESULT OnNotify(NMHDR* nm) {
    if (nm->hwndFrom != g_list) return 0;
    switch (nm->code) {
        case NM_CUSTOMDRAW: return ListCustomDraw((NMLVCUSTOMDRAW*)nm);
        case LVN_GETDISPINFOW: {
            NMLVDISPINFOW* di = (NMLVDISPINFOW*)nm;
            if ((di->item.mask & LVIF_TEXT) && di->item.iItem >= 0 && di->item.iItem < (int)g_rows.size())
                CellText(g_rows[di->item.iItem], di->item.iSubItem, di->item.pszText, di->item.cchTextMax);
            return 0;
        }
        case LVN_ODFINDITEMW: return -1;
        case LVN_COLUMNCLICK: {
            int c = ((NMLISTVIEW*)nm)->iSubItem;
            if (c == g_sortCol) g_sortAsc = !g_sortAsc; else { g_sortCol = c; g_sortAsc = c <= 1; }
            Rebuild();
            return 0;
        }
        case LVN_ITEMCHANGED: {
            if (g_inRefresh) return 0;
            NMLISTVIEW* n = (NMLISTVIEW*)nm;
            if (!(n->uChanged & LVIF_STATE)) return 0;
            if (n->uNewState & LVIS_SELECTED) {
                if (n->iItem >= 0 && n->iItem < (int)g_rows.size()) { SetSelFromRow(g_rows[n->iItem]); g_selIdx = n->iItem; }
            } else if (n->iItem == -1 || n->iItem == g_selIdx) { g_sel.has = false; g_selIdx = -1; }
            RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
            return 0;
        }
        case NM_CLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_SubItemHitTest(g_list, &hti) >= 0 && hti.iItem >= 0 && hti.iSubItem == 0 && hti.iItem < (int)g_rows.size()) {
                const Row& r = g_rows[hti.iItem];
                if (r.expandable) {
                    RECT ir; ListView_GetItemRect(g_list, hti.iItem, &ir, LVIR_BOUNDS);
                    int lvl = r.kind == 0 ? 0 : (r.kind == 3 ? 2 : 1);
                    int ax = ir.left + S(6) + lvl * S(18);
                    if (ia->ptAction.x >= ax - S(2) && ia->ptAction.x <= ax + S(18)) ToggleRow(hti.iItem);
                }
            }
            return 0;
        }
        case NM_DBLCLK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_list, &hti) >= 0) ToggleRow(hti.iItem);
            return 0;
        }
        case NM_RCLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_list, &hti) >= 0 && hti.iItem >= 0) {
                ListView_SetItemState(g_list, hti.iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                POINT p; GetCursorPos(&p); ShowContextMenu(p);
            }
            return 0;
        }
        case LVN_KEYDOWN: {
            WORD vk = ((NMLVKEYDOWN*)nm)->wVKey;
            if (vk == VK_RIGHT) SetExpanded(g_selIdx, true);
            else if (vk == VK_LEFT) SetExpanded(g_selIdx, false);
            else if (vk == VK_DELETE) EndSelectedTask();
            else if (vk == VK_F5) Refresh();
            return 0;
        }
    }
    return 0;
}

// ------------------------------------------------------------- main window ----
static int HitMenu(POINT p) { for (int i = 0; i < 3; i++) if (PtInRect(&g_menuRc[i], p)) return i; return -1; }
static int HitTab(POINT p)  { for (int i = 0; i < 7; i++) if (PtInRect(&g_tabRc[i], p)) return i; return -1; }
static int HitBtn(POINT p) {
    if (g_tab != 0) return -1;
    RECT a = BtnRect(0), b = BtnRect(1);
    if (PtInRect(&a, p)) return 0;
    if (PtInRect(&b, p) && EndEnabled()) return 1;
    return -1;
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE: {
            g_main = h;
            g_dpi = (int)GetDpiForWindow(h);
            DarkWindow(h);
            RebuildGdi();
            g_list = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS |
                                     LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                     0, 0, 0, 0, h, nullptr, g_inst, nullptr);
            DarkWindow(g_list);
            SetWindowTheme(g_list, L"DarkMode_Explorer", nullptr);
            ListView_SetExtendedListViewStyle(g_list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
            ListView_SetBkColor(g_list, C_LIST);
            ListView_SetTextBkColor(g_list, C_LIST);
            ListView_SetTextColor(g_list, C_TEXT);
            for (int i = 0; i < 6; i++) {
                LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
                c.pszText = (LPWSTR)kCols[i]; c.cx = S(kColW[i]); c.iSubItem = i;
                c.fmt = i >= 2 ? LVCFMT_RIGHT : LVCFMT_LEFT;
                ListView_InsertColumn(g_list, i, &c);
                g_colW[i] = c.cx;
            }
            g_hdr = ListView_GetHeader(g_list);
            SetWindowSubclass(g_hdr, HeaderProc, 1, 0);
            RebuildGdi();                                   // now also fonts + row height for the list
            ComputeChrome();

            SHFILEINFOW sfi{};
            g_sysIL = (HIMAGELIST)SHGetFileInfoW(L"C:\\", 0, &sfi, sizeof sfi, SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
            SHFILEINFOW gi{};
            if (SHGetFileInfoW(L"x.exe", FILE_ATTRIBUTE_NORMAL, &gi, sizeof gi,
                               SHGFI_USEFILEATTRIBUTES | SHGFI_SYSICONINDEX | SHGFI_SMALLICON)) g_genericIcon = gi.iIcon;

            InitDisks();
            StartEtw();
            g_worker = std::thread(WorkerMain);
            Layout();
            Refresh();
            SetTimer(h, ID_TIMER, 400, nullptr);            // quick second sample so numbers appear fast
            return 0;
        }
        case WM_SIZE: Layout(); return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = S(520); mm->ptMinTrackSize.y = S(380); return 0;
        }
        case WM_DPICHANGED: {
            g_dpi = HIWORD(w);
            RebuildGdi(); ComputeChrome();
            const RECT* nr = (const RECT*)l;
            SetWindowPos(h, nullptr, nr->left, nr->top, nr->right - nr->left, nr->bottom - nr->top, SWP_NOZORDER | SWP_NOACTIVATE);
            if (!g_simple) ApplyColumnDefaults();
            Layout();
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
            PaintMain(dc, ps.rcPaint);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_SETFOCUS: if (g_tab == 0 && g_list) SetFocus(g_list); return 0;
        case WM_TIMER:
            if (w == ID_TIMER) {
                if (g_firstTick) { g_firstTick = false; if (!g_paused) SetTimer(h, ID_TIMER, g_interval, nullptr); }
                if (!IsIconic(h)) Refresh();
            }
            return 0;
        case WM_NOTIFY: return OnNotify((NMHDR*)l);
        case WM_COMMAND: DoCommand((int)LOWORD(w)); return 0;
        case WM_RESOLVED: {
            std::unique_ptr<Res> r((Res*)w);
            auto it = g_procs.find(r->pid);
            if (it != g_procs.end() && it->second->create == r->create) {
                if (!r->name.empty()) it->second->name = r->name;
                it->second->icon = r->icon;
                InvalidateRect(g_list, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            int hm = HitMenu(p), ht = HitTab(p), hb = HitBtn(p);
            if (hm != g_hotMenu || ht != g_hotTab || hb != g_hotBtn) {
                g_hotMenu = hm; g_hotTab = ht; g_hotBtn = hb;
                RECT t = TopRect(), b = BotRect();
                InvalidateRect(h, &t, FALSE); InvalidateRect(h, &b, FALSE);
            }
            if (!g_trackingMouse) { TRACKMOUSEEVENT te = {sizeof te, TME_LEAVE, h, 0}; TrackMouseEvent(&te); g_trackingMouse = true; }
            return 0;
        }
        case WM_MOUSELEAVE:
            g_trackingMouse = false;
            if (g_hotMenu != -1 || g_hotTab != -1 || g_hotBtn != -1) {
                g_hotMenu = g_hotTab = g_hotBtn = -1;
                RECT t = TopRect(), b = BotRect(); InvalidateRect(h, &t, FALSE); InvalidateRect(h, &b, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            int mi = HitMenu(p);
            if (mi >= 0) { ShowMenuBar(mi); return 0; }
            int ti = HitTab(p);
            if (ti >= 0) { if (ti != g_tab) SetTab(ti); return 0; }
            int bi = HitBtn(p);
            if (bi >= 0) { g_downBtn = bi; SetCapture(h); RECT b = BotRect(); InvalidateRect(h, &b, FALSE); }
            return 0;
        }
        case WM_LBUTTONUP:
            if (g_downBtn >= 0) {
                POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
                int b = g_downBtn; g_downBtn = -1; ReleaseCapture();
                RECT br = BotRect(); InvalidateRect(h, &br, FALSE);
                if (HitBtn(p) == b) { if (b == 0) SetSimple(!g_simple); else EndSelectedTask(); }
            }
            return 0;
        case WM_DESTROY:
            KillTimer(h, ID_TIMER);
            StopEtw();
            { std::lock_guard<std::mutex> lk(g_qm); g_quit = true; }
            g_qcv.notify_all();
            if (g_worker.joinable()) g_worker.join();
            g_main = nullptr;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int nShow) {
    g_inst = hi;
    typedef BOOL(WINAPI * FnDpi)(HANDLE);
    FnDpi setDpi = (FnDpi)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (setDpi) setDpi((HANDLE)-4);                                    // per-monitor v2
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX icc = {sizeof icc, ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icc);
    InitDarkMode();

    g_NtQSI = (PFN_NtQSI)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
    if (!g_NtQSI) return 1;
    g_buf = (BYTE*)malloc(g_bufSize);
    LARGE_INTEGER f; QueryPerformanceFrequency(&f); g_qpcFreq = f.QuadPart;
    g_nCpu = (int)std::max<DWORD>(1, GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    wchar_t sd[MAX_PATH]; UINT n = GetSystemWindowsDirectoryW(sd, MAX_PATH);
    g_sysDir = Lower(std::wstring(sd, n)) + L"\\";

    HDC sdc = GetDC(nullptr); g_dpi = GetDeviceCaps(sdc, LOGPIXELSX); ReleaseDC(nullptr, sdc);

    wchar_t tm[MAX_PATH]; n = GetSystemDirectoryW(tm, MAX_PATH);
    std::wstring tmPath = std::wstring(tm, n) + L"\\Taskmgr.exe";
    HICON icon = ExtractIconW(hi, tmPath.c_str(), 0);
    if (icon == nullptr || icon == (HICON)1) icon = LoadIconW(nullptr, IDI_APPLICATION);

    WNDCLASSEXW wc{sizeof wc};
    wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.hIcon = icon; wc.hIconSm = icon;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = nullptr;
    wc.lpszClassName = L"TaskMgrDarkWnd";
    RegisterClassExW(&wc);

    HWND hw = CreateWindowExW(0, wc.lpszClassName, L"Task Manager", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                              CW_USEDEFAULT, CW_USEDEFAULT, S(880), S(640), nullptr, nullptr, hi, nullptr);
    if (!hw) return 1;
    ShowWindow(hw, nShow);
    UpdateWindow(hw);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
