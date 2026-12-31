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
#include <powrprof.h>
#include <psapi.h>
#include <dxgi.h>
#include <dbghelp.h>
#include <shlobj.h>
#include <sddl.h>
#include <wtsapi32.h>
#include <netlistmgr.h>
#include <shlwapi.h>
#include <tlhelp32.h>
#include <wct.h>
#ifndef WCT_MAX_NODE_COUNT
#define WCT_MAX_NODE_COUNT 16
#endif
#ifndef WCT_OUT_OF_PROC_FLAG
#define WCT_OUT_OF_PROC_FLAG 0x1
#define WCT_OUT_OF_PROC_COM_FLAG 0x2
#define WCT_OUT_OF_PROC_CS_FLAG 0x4
#endif
#include <pdh.h>
#include <pdhmsg.h>
#include <wmistr.h>
#include <evntrace.h>
#include <evntcons.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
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
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "wtsapi32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "delayimp.lib")
#pragma comment(linker, "/DELAYLOAD:dxgi.dll")
#pragma comment(linker, "/DELAYLOAD:pdh.dll")
#pragma comment(linker, "/DELAYLOAD:wtsapi32.dll")
#pragma comment(linker, "/DELAYLOAD:powrprof.dll")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(linker, "/MANIFESTUAC:\"level='highestAvailable' uiAccess='false'\"")

static const COLORREF C_CHROME = RGB(32, 32, 32);
static const COLORREF C_LIST   = RGB(25, 25, 25);
static const COLORREF C_TEXT   = RGB(235, 235, 235);
static const COLORREF C_DIM    = RGB(160, 160, 160);
static const COLORREF C_LINE   = RGB(62, 62, 62);
static const COLORREF C_HOT    = RGB(52, 52, 52);
static const COLORREF C_SEL    = RGB(38, 79, 120);
static const COLORREF C_GROUP  = RGB(96, 165, 250);
static const COLORREF C_ACCENT = RGB(76, 140, 230);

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
static float TCpu(double v)  { return v <= 0.04 ? 0.f : (float)std::min(1.0, std::sqrt(v / 100.0)); }
static float TMem(ULONGLONG b) {
    double mb = (double)b / 1048576.0;
    if (mb <= 20.0) return 0.f;
    return (float)std::min(1.0, std::log(mb / 20.0) / std::log(100.0));
}
static float TDisk(double mbps) { return mbps <= 0.01 ? 0.f : (float)std::min(1.0, std::sqrt(mbps / 30.0)); }
static float TNet(double mbit)  { return mbit <= 0.01 ? 0.f : (float)std::min(1.0, std::sqrt(mbit / 100.0)); }
static float THdr(double pct)   { return pct <= 0.0 ? 0.f : (float)std::min(1.0, std::sqrt(pct / 100.0)); }

enum {
    ID_TIMER = 1, ID_TIMER_ETW = 2,
    IDM_RUN = 100, IDM_EXIT, IDM_TOP, IDM_REFRESH,
    IDM_SPEED_HIGH, IDM_SPEED_NORMAL, IDM_SPEED_LOW, IDM_SPEED_PAUSED,
    IDM_EXPANDALL, IDM_COLLAPSEALL,
    IDM_ENDTASK, IDM_TOGGLE, IDM_OPENLOC, IDM_SEARCH, IDM_PROPS,
    IDM_CPU_OVERALL, IDM_CPU_LOGICAL, IDM_KERNEL, IDM_SUMMARY,
    IDM_D_END, IDM_D_TREE, IDM_D_PRI0, IDM_D_PRI1, IDM_D_PRI2, IDM_D_PRI3, IDM_D_PRI4, IDM_D_PRI5,
    IDM_D_DUMP, IDM_D_OPENLOC, IDM_D_SEARCH, IDM_D_PROPS,
    IDM_S_START, IDM_S_STOP, IDM_S_RESTART, IDM_S_OPEN, IDM_S_SEARCH, IDM_S_GOTO, IDM_S_FROMDETAILS,
    IDM_B_TOGGLE, IDM_B_OPENLOC, IDM_B_SEARCH, IDM_B_PROPS,
    IDM_U_DISCONNECT, IDM_U_SIGNOFF, IDM_U_MANAGE,
    IDM_A_OPENLOC, IDM_A_SEARCH, IDM_A_PROPS, IDM_A_DELETE,
    IDM_SWITCH, IDM_GROUPTYPE,
    IDM_F_END, IDM_F_OPENLOC, IDM_F_SEARCH, IDM_F_PROPS,
    IDM_X_AFFINITY, IDM_X_UAC, IDM_X_WAIT, IDM_X_SENDMSG, IDM_X_DETAILS, IDM_X_DUMP, IDM_X_MINUSE, IDM_X_HIDEMIN
};
static const UINT WM_RESOLVED = WM_APP + 1;

static HINSTANCE g_inst;
static HWND g_main, g_list, g_hdr, g_dlist, g_dhdr, g_slist, g_shdr, g_blist, g_bhdr, g_alist, g_ahdr, g_flist;
static int  g_dpi = 96;
static inline int S(int v) { return MulDiv(v, g_dpi, 96); }

static HFONT g_font, g_fontB, g_fontPct, g_fontTitle, g_fontNum;
static HPEN  g_penChev;
static HIMAGELIST g_sysIL;
static int g_genericIcon = 0, g_iconPx = 16;
static int g_menuH, g_tabH, g_bottomH, g_hdrH, g_dhdrH, g_rowH;
static void DetailsTick();
static void DetailsEnter();
static void ServicesTick();
static void ServicesEnter();
static void StartupEnter();
static void HistoryApply();
static void HistoryEnter();
static void SetSimple(bool s);
static void SimpleTick();
static void ColumnMenu(HWND hdr);
static void SetSpeed(int cmd);
static bool g_minOnUse = false, g_hideMin = false;
static int g_userIcon = -1;
static HICON g_svcIcon = nullptr;
static void SetTab(int t);

static const wchar_t* kMenus[] = {L"File", L"Options", L"View"};
static const wchar_t* kTabs[]  = {L"Processes", L"Performance", L"App history", L"Startup", L"Users", L"Details", L"Services"};
static const wchar_t* kCols[]  = {L"Name", L"Status", L"CPU", L"Memory", L"Disk", L"Network"};
static const wchar_t* kGroupName[] = {L"Apps", L"Background processes", L"Windows processes"};
static const int kColW[] = {280, 90, 90, 100, 90, 90};
static RECT g_menuRc[3], g_tabRc[7];
static int g_tab = 0, g_hotTab = -1, g_hotMenu = -1, g_menuOpen = -1, g_hotBtn = -1, g_downBtn = -1;
static bool g_trackingMouse = false;

static bool g_topmost = false, g_simple = false;
static UINT g_interval = 1000;
static bool g_paused = false, g_firstTick = true, g_timerSuspended = false;
static bool g_groupByType = true;
static bool g_groupPref = true;
static bool g_summary = false;
static RECT g_savedRc = {0, 0, 0, 0};
static int  g_speedCmd = IDM_SPEED_NORMAL;

static int  g_sortCol = 0;
static bool g_sortAsc = true;
static bool g_groupCollapsed[3] = {false, false, false};
static bool g_expandAllPending = false;
static std::unordered_set<std::wstring> g_expanded;

static double g_hdrPct[4];
static float  g_hdrT[4];
static wchar_t g_hdrTxt[4][16];
static int g_hdrHot = -1;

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
static void Chevron(HDC dc, int x, int y, int s, int dir ) {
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

typedef LONG NTSTATUS;
typedef NTSTATUS(NTAPI* PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);
struct NT_USTR { USHORT Length, MaximumLength; PWSTR Buffer; };
struct SPI {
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

struct NT_THREAD { LARGE_INTEGER KernelTime, UserTime, CreateTime; ULONG WaitTime; PVOID StartAddress; HANDLE Pid, Tid;
                   LONG Priority, BasePriority; ULONG ContextSwitches, State, WaitReason; };
static_assert(sizeof(SPI) == (sizeof(void*) == 8 ? 0x100 : 0xB8), "SPI layout");
static_assert(sizeof(NT_THREAD) == (sizeof(void*) == 8 ? 0x50 : 0x40), "thread layout");

struct Proc {
    DWORD pid = 0, ppid = 0, session = 0;
    LONGLONG create = 0;
    std::wstring image, path, key, name;
    int icon = -1;
    bool seen = false, hasWin = false, hung = false, isWin = false;
    ULONGLONG cpuPrev = 0, ioPrev = 0, mem = 0;
    double cpu = 0, disk = 0, net = 0;
    std::wstring user, desc; bool userTried = false; int arch = 0;
    LONG basePrio = 8; ULONG threads = 0; bool suspended = false; int uac = 0;
};
struct Row {
    uint8_t kind = 0;
    uint8_t group = 0;
    bool expandable = false, expanded = false, hung = false;
    int count = 1, aux = 0, user = -1;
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

static void SearchOnline(const std::wstring& what) {
    char u[1024];
    int n = WideCharToMultiByte(CP_UTF8, 0, what.c_str(), -1, u, sizeof u, nullptr, nullptr);
    std::wstring q = L"https://www.bing.com/search?q=";
    for (int i = 0; i + 1 < n; i++) {
        unsigned char ch = (unsigned char)u[i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '.' || ch == '_') q += (wchar_t)ch;
        else { wchar_t h[4]; swprintf(h, 4, L"%%%02X", ch); q += h; }
    }
    ShellExecuteW(nullptr, L"open", q.c_str(), nullptr, nullptr, SW_SHOW);
}
static std::wstring Lower(std::wstring s) { if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size()); return s; }
static bool SameProc(DWORD pid, LONGLONG create) {
    auto it = g_procs.find(pid);
    return it != g_procs.end() && it->second->create == create;
}
static std::wstring QueryPath(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return L"";
    wchar_t b[1024]; DWORD n = 1024; std::wstring r;
    if (QueryFullProcessImageNameW(h, 0, b, &n)) r.assign(b, n);
    CloseHandle(h);
    return r;
}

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
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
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

static SRWLOCK g_netLock = SRWLOCK_INIT;
static std::unordered_map<ULONG, ULONGLONG> g_netMap, g_netTmp;
static TRACEHANDLE g_session = 0, g_trace = INVALID_PROCESSTRACE_HANDLE;
static std::thread g_etwThread;
static const GUID kTcpIp = {0x9a280ac0, 0xc8e0, 0x11d1, {0x84, 0xe2, 0x00, 0xc0, 0x4f, 0xb9, 0x98, 0xa2}};
static const GUID kUdpIp = {0xbf3a50c5, 0xa9c9, 0x4988, {0xa0, 0x05, 0x2d, 0xf0, 0xb7, 0xc8, 0x0f, 0x80}};
static const GUID kSession = {0x6d1f3c2a, 0x8b4e, 0x4d57, {0x9c, 0x1a, 0x5e, 0x2f, 0x7a, 0x90, 0xb3, 0x41}};
static const wchar_t kSessionName[] = L"TaskMgrDarkNet";

struct PropBuf {
    alignas(8) BYTE b[sizeof(EVENT_TRACE_PROPERTIES) + 512];
    EVENT_TRACE_PROPERTIES* p() { return (EVENT_TRACE_PROPERTIES*)b; }
    void init() {
        memset(b, 0, sizeof b);
        EVENT_TRACE_PROPERTIES* t = p();
        t->Wnode.BufferSize = sizeof b;
        t->Wnode.Guid = kSession;
        t->Wnode.ClientContext = 1;
        t->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
        t->LogFileMode = EVENT_TRACE_REAL_TIME_MODE | 0x02000000;
        t->EnableFlags = EVENT_TRACE_FLAG_NETWORK_TCPIP;
        t->FlushTimer = 1;
        t->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
    }
};
static void WINAPI EtwCb(PEVENT_RECORD r) {
    UCHAR op = r->EventHeader.EventDescriptor.Opcode;
    if (op != 10 && op != 11 && op != 26 && op != 27) return;
    if (!IsEqualGUID(r->EventHeader.ProviderId, kTcpIp) && !IsEqualGUID(r->EventHeader.ProviderId, kUdpIp)) return;
    if (r->UserDataLength < 8) return;
    const ULONG* d = (const ULONG*)r->UserData;
    AcquireSRWLockExclusive(&g_netLock);
    g_netMap[d[0]] += d[1];
    ReleaseSRWLockExclusive(&g_netLock);
}
static void StartEtw() {
    PropBuf pb; pb.init();
    ULONG st = StartTraceW(&g_session, kSessionName, pb.p());
    if (st == ERROR_ALREADY_EXISTS) {
        PropBuf q; q.init(); ControlTraceW(0, kSessionName, q.p(), EVENT_TRACE_CONTROL_STOP);
        pb.init(); st = StartTraceW(&g_session, kSessionName, pb.p());
    }
    if (st != ERROR_SUCCESS) return;
    EVENT_TRACE_LOGFILEW lf{};
    lf.LoggerName = (LPWSTR)kSessionName;
    lf.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    lf.EventRecordCallback = EtwCb;
    g_trace = OpenTraceW(&lf);
    if (g_trace == INVALID_PROCESSTRACE_HANDLE) {
        PropBuf q; q.init(); ControlTraceW(g_session, kSessionName, q.p(), EVENT_TRACE_CONTROL_STOP);
        g_session = 0; return;
    }
    g_etwThread = std::thread([] { TRACEHANDLE h = g_trace; ProcessTrace(&h, 1, nullptr, nullptr); });
}
static void StopEtw() {
    if (!g_session) return;
    PropBuf q; q.init();
    ControlTraceW(g_session, kSessionName, q.p(), EVENT_TRACE_CONTROL_STOP);
    if (g_trace != INVALID_PROCESSTRACE_HANDLE) CloseTrace(g_trace);
    if (g_etwThread.joinable()) g_etwThread.join();
    g_session = 0;
}

struct Hist {
    enum { N = 240 };
    float v[N]; int head = 0, cnt = 0;
    void push(float x) { v[head] = x; head = (head + 1) % N; if (cnt < N) cnt++; }
    float at(int back) const { return v[(head - 1 - back + 2 * N) % N]; }
};
struct DiskInfo {
    int num = 0; bool hasPrev = false; DISK_PERFORMANCE prev{};
    double activePct = 0, respMs = 0, rdBps = 0, wrBps = 0;
    Hist active, rd, wr;
    std::wstring name, model, letters, type;
    ULONGLONG capacity = 0, formatted = 0; bool sys = false, pagefile = false;
};
struct NetIf {
    ULONG64 luid = 0, speed = 0, prevIn = 0, prevOut = 0;
    bool hasPrev = false, seen = false; ULONG type = 0;
    std::wstring alias, desc, ipv4, ipv6;
    double sendBps = 0, recvBps = 0; Hist send, recv;
};
static std::vector<DiskInfo> g_disks;
static std::vector<NetIf> g_nifs;
static Hist g_hCpu, g_hKernel, g_hMem;
static double g_kernelPct = 0;

struct SPPI { LARGE_INTEGER Idle, Kernel, User, Dpc, Interrupt; ULONG IntCount; };
static std::vector<SPPI> g_coreCur, g_corePrev;
static std::vector<Hist> g_coreHist;
static bool g_corePrevValid = false;
static void SampleCores() {
    if (g_coreCur.empty()) { g_coreCur.resize(g_nCpu); g_corePrev.resize(g_nCpu); g_coreHist.resize(g_nCpu); }
    ULONG ret = 0;
    if (g_NtQSI(8 , g_coreCur.data(), (ULONG)(g_coreCur.size() * sizeof(SPPI)), &ret) < 0) return;
    if (g_corePrevValid) {
        for (size_t i = 0; i < g_coreCur.size(); i++) {
            double dk = (double)(g_coreCur[i].Kernel.QuadPart - g_corePrev[i].Kernel.QuadPart) +
                        (double)(g_coreCur[i].User.QuadPart - g_corePrev[i].User.QuadPart);
            double di = (double)(g_coreCur[i].Idle.QuadPart - g_corePrev[i].Idle.QuadPart);
            float u = dk > 0 ? (float)(100.0 * (1.0 - di / dk)) : 0.f;
            g_coreHist[i].push(std::min(100.f, std::max(0.f, u)));
        }
    }
    g_corePrev = g_coreCur; g_corePrevValid = true;
}

static HANDLE g_disk[16]; static int g_nDisk = 0;
static void InitDisks() {
    for (int i = 0; i < 16; i++) {
        wchar_t n[64]; swprintf(n, 64, L"\\\\.\\PhysicalDrive%d", i);
        HANDLE h = CreateFileW(n, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            g_disk[g_nDisk] = h; g_nDisk++;
            g_disks.emplace_back(); g_disks.back().num = i;
        }
    }
}
static double SampleDisk() {
    double best = 0;
    for (int i = 0; i < g_nDisk; i++) {
        DISK_PERFORMANCE dp; DWORD br = 0;
        if (!DeviceIoControl(g_disk[i], IOCTL_DISK_PERFORMANCE, nullptr, 0, &dp, sizeof dp, &br, nullptr)) continue;
        DiskInfo& d = g_disks[i];
        if (d.hasPrev) {
            double dq = (double)(dp.QueryTime.QuadPart - d.prev.QueryTime.QuadPart);
            if (dq > 0) {
                double di = (double)(dp.IdleTime.QuadPart - d.prev.IdleTime.QuadPart);
                double secs = dq / 1e7;
                d.activePct = std::min(100.0, std::max(0.0, 100.0 * (1.0 - di / dq)));
                d.rdBps = (double)(dp.BytesRead.QuadPart - d.prev.BytesRead.QuadPart) / secs;
                d.wrBps = (double)(dp.BytesWritten.QuadPart - d.prev.BytesWritten.QuadPart) / secs;
                double ops = (double)(dp.ReadCount - d.prev.ReadCount) + (double)(dp.WriteCount - d.prev.WriteCount);
                double busy = (double)(dp.ReadTime.QuadPart - d.prev.ReadTime.QuadPart) +
                              (double)(dp.WriteTime.QuadPart - d.prev.WriteTime.QuadPart);
                d.respMs = ops > 0 ? busy / ops / 1e4 : 0;
                d.active.push((float)d.activePct); d.rd.push((float)d.rdBps); d.wr.push((float)d.wrBps);
            }
        }
        d.prev = dp; d.hasPrev = true;
        best = std::max(best, d.activePct);
    }
    return std::min(100.0, std::max(0.0, best));
}
static double SampleNetUtil(double dt) {
    static std::vector<ULONG64> adapters;
    static int age = 0;
    if (age-- <= 0) {
        age = 9;
        PMIB_IF_TABLE2 t = nullptr;
        if (GetIfTable2(&t) == NO_ERROR && t) {
            adapters.clear();
            for (ULONG i = 0; i < t->NumEntries; i++) {
                const MIB_IF_ROW2& r = t->Table[i];
                if (r.Type == IF_TYPE_SOFTWARE_LOOPBACK || r.OperStatus != IfOperStatusUp ||
                    r.InterfaceAndOperStatusFlags.FilterInterface || !r.InterfaceAndOperStatusFlags.HardwareInterface) continue;
                adapters.push_back(r.InterfaceLuid.Value);
            }
            FreeMibTable(t);
        }
    }
    double best = 0;
    for (auto& n : g_nifs) n.seen = false;
    for (ULONG64 luid : adapters) {
        MIB_IF_ROW2 r{};
        r.InterfaceLuid.Value = luid;
        if (GetIfEntry2(&r) != NO_ERROR || r.OperStatus != IfOperStatusUp) continue;
        NetIf* n = nullptr;
        for (auto& x : g_nifs) if (x.luid == luid) { n = &x; break; }
        if (!n) {
            g_nifs.emplace_back();
            n = &g_nifs.back();
            n->luid = luid; n->type = r.Type;
            n->alias = r.Alias; n->desc = r.Description;
        }
        n->seen = true;
        n->speed = (r.ReceiveLinkSpeed == (ULONG64)-1) ? 0 : r.ReceiveLinkSpeed;
        if (n->hasPrev && r.InOctets >= n->prevIn && r.OutOctets >= n->prevOut) {
            n->recvBps = (double)(r.InOctets - n->prevIn) * 8.0 / dt;
            n->sendBps = (double)(r.OutOctets - n->prevOut) * 8.0 / dt;
            if (n->speed > 0) best = std::max(best, (n->recvBps + n->sendBps) / (double)n->speed * 100.0);
            n->recv.push((float)n->recvBps); n->send.push((float)n->sendBps);
        }
        n->prevIn = r.InOctets; n->prevOut = r.OutOctets; n->hasPrev = true;
    }
    for (size_t i = g_nifs.size(); i-- > 0;) if (!g_nifs[i].seen) g_nifs.erase(g_nifs.begin() + i);
    return std::min(100.0, best);
}
static ULONGLONG FT(const FILETIME& f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }

static BOOL CALLBACK EnumWnd(HWND h, LPARAM) {
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER) || h == GetShellWindow()) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if ((ex & WS_EX_TOOLWINDOW) && !(ex & WS_EX_APPWINDOW)) return TRUE;
    if (GetWindowTextLengthW(h) == 0) return TRUE;
    DWORD cloaked = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked);
    if (cloaked) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    auto it = g_procs.find(pid);
    if (it == g_procs.end()) return TRUE;
    Proc* p = it->second.get();
    if (_wcsicmp(p->image.c_str(), L"ApplicationFrameHost.exe") == 0) {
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

static void RefreshWindows() { g_wins.clear(); EnumWindows(EnumWnd, 0); }

static double g_cpuTotal = 0, g_memPct = 0, g_diskPct = 0, g_netPct = 0;
static ULONGLONG g_pI, g_pK, g_pU;

struct AppUse { std::wstring name, path; ULONGLONG cpu = 0, net = 0, metered = 0; int icon = -2; };
static std::unordered_map<std::wstring, AppUse> g_appUse;
static FILETIME g_histSince;
static bool g_histDirty = false, g_metered = false;
static DWORD g_mySession = 0;

static std::wstring HistoryFile() {
    wchar_t d[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, d))) return L"";
    std::wstring dir = std::wstring(d) + L"\\TaskMgrDark";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\apphistory.tsv";
}
static void HistoryLoad() {
    GetSystemTimeAsFileTime(&g_histSince);
    ProcessIdToSessionId(GetCurrentProcessId(), &g_mySession);
    HANDLE f = CreateFileW(HistoryFile().c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD size = GetFileSize(f, nullptr), got = 0;
    std::wstring x;
    if (size != INVALID_FILE_SIZE && size >= 2 && size < (4u << 20)) {
        x.resize(size / 2);
        if (!ReadFile(f, &x[0], (size / 2) * 2, &got, nullptr)) got = 0;
        x.resize(got / 2);
    }
    CloseHandle(f);
    bool first = true;
    for (size_t pos = 0; pos < x.size();) {
        size_t end = x.find(L'\n', pos);
        if (end == std::wstring::npos) break;
        std::wstring line = x.substr(pos, end - pos);
        pos = end + 1;
        std::vector<std::wstring> c;
        for (size_t a = 0;;) {
            size_t t = line.find(L'\t', a);
            c.push_back(line.substr(a, t == std::wstring::npos ? std::wstring::npos : t - a));
            if (t == std::wstring::npos) break;
            a = t + 1;
        }
        if (first) {
            ULONGLONG v = wcstoull(c[0].c_str(), nullptr, 10);
            if (v) { g_histSince.dwLowDateTime = (DWORD)v; g_histSince.dwHighDateTime = (DWORD)(v >> 32); }
            first = false;
        } else if (c.size() == 6) {
            AppUse& u = g_appUse[c[0]];
            u.name = c[1]; u.path = c[2];
            u.cpu = wcstoull(c[3].c_str(), nullptr, 10); u.net = wcstoull(c[4].c_str(), nullptr, 10); u.metered = wcstoull(c[5].c_str(), nullptr, 10);
        }
    }
}
static void HistorySave() {
    if (!g_histDirty) return;
    std::wstring path = HistoryFile(), tmp = path + L".tmp";
    if (path.empty()) return;
    std::wstring x = std::to_wstring(((ULONGLONG)g_histSince.dwHighDateTime << 32) | g_histSince.dwLowDateTime) + L"\n";
    for (auto& kv : g_appUse)
        x += kv.first + L"\t" + kv.second.name + L"\t" + kv.second.path + L"\t" + std::to_wstring(kv.second.cpu) + L"\t" +
             std::to_wstring(kv.second.net) + L"\t" + std::to_wstring(kv.second.metered) + L"\n";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD w = 0, bytes = (DWORD)(x.size() * sizeof(wchar_t));
    bool ok = WriteFile(f, x.data(), bytes, &w, nullptr) && w == bytes;
    CloseHandle(f);
    if (ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) g_histDirty = false;
}
static void HistoryAdd(const Proc* p, ULONGLONG cpu, ULONGLONG net) {
    if (p->session != g_mySession || (!cpu && !net)) return;
    AppUse& u = g_appUse[p->key];
    u.name = p->name;
    if (u.path.empty()) u.path = p->path;
    u.cpu += cpu; u.net += net;
    if (g_metered) u.metered += net;
    g_histDirty = true;
}
static void UpdateMetered() {
    static const GUID clsid = {0xDCB00C01, 0x570F, 0x4A9B, {0x8D, 0x69, 0x19, 0x9F, 0xDB, 0xA5, 0x72, 0x3B}};
    static const GUID iid = {0xDCB00008, 0x570F, 0x4A9B, {0x8D, 0x69, 0x19, 0x9F, 0xDB, 0xA5, 0x72, 0x3B}};
    static INetworkCostManager* m = nullptr;
    if (!m && FAILED(CoCreateInstance(clsid, nullptr, CLSCTX_ALL, iid, (void**)&m))) { m = nullptr; return; }
    DWORD cost = 0;
    if (SUCCEEDED(m->GetCost(&cost, nullptr))) g_metered = (cost & (NLM_CONNECTION_COST_FIXED | NLM_CONNECTION_COST_VARIABLE)) != 0;
}

static void Sample() {
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    double dt = g_prevQpc ? (double)(now.QuadPart - g_prevQpc) / (double)g_qpcFreq : 1.0;
    if (dt < 0.05) dt = 0.05;
    g_prevQpc = now.QuadPart;
    const double wall100 = dt * 1e7;

    ULONG ret = 0; NTSTATUS st;
    for (;;) {
        st = g_NtQSI(5 , g_buf, (ULONG)g_bufSize, &ret);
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
            static bool sampledOnce = false;
            ULONGLONG histCpu = it != g_procs.end() ? (cur >= it->second->cpuPrev ? cur - it->second->cpuPrev : 0)
                                                    : (sampledOnce ? cur : 0);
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
            HistoryAdd(pr, histCpu, nit == g_netTmp.end() ? 0 : nit->second);
            if (!s->NextEntryOffset) sampledOnce = true;
            pr->mem = (ULONGLONG)s->WorkingSetPrivateSize.QuadPart;
            if (!pr->mem) pr->mem = (ULONGLONG)s->WorkingSetSize;
            pr->seen = true; pr->hasWin = false; pr->hung = false;
            const NT_THREAD* th = (const NT_THREAD*)(ptr + sizeof(SPI));
            pr->suspended = s->NumberOfThreads > 0;
            for (ULONG k = 0; k < s->NumberOfThreads && pr->suspended; k++) pr->suspended = th[k].State == 5 && th[k].WaitReason == 5;
            pr->threads = s->NumberOfThreads; pr->basePrio = s->BasePriority;
        }
        if (!s->NextEntryOffset) break;
        ptr += s->NextEntryOffset;
    }
    g_netTmp.clear();
    for (auto it = g_procs.begin(); it != g_procs.end();) {
        if (!it->second->seen) it = g_procs.erase(it);
        else { it->second->seen = false; ++it; }
    }

    if (g_simple || g_tab == 0 || g_tab == 4 || g_tab == 5) RefreshWindows();

    FILETIME fi, fk, fu;
    if (GetSystemTimes(&fi, &fk, &fu)) {
        ULONGLONG I = FT(fi), K = FT(fk), U = FT(fu);
        if (g_pK || g_pU) {
            double tot = (double)((K - g_pK) + (U - g_pU)), idle = (double)(I - g_pI);
            g_cpuTotal = tot > 0 ? std::min(100.0, std::max(0.0, 100.0 * (1.0 - idle / tot))) : 0;
            g_kernelPct = tot > 0 ? std::min(100.0, std::max(0.0, 100.0 * ((double)(K - g_pK) - idle) / tot)) : 0;
        }
        g_pI = I; g_pK = K; g_pU = U;
    }
    MEMORYSTATUSEX ms{sizeof ms};
    if (GlobalMemoryStatusEx(&ms)) g_memPct = ms.dwMemoryLoad;
    g_diskPct = SampleDisk();
    g_netPct = SampleNetUtil(dt);

    g_hCpu.push((float)g_cpuTotal); g_hKernel.push((float)g_kernelPct); g_hMem.push((float)g_memPct);
    SampleCores();

    g_hdrPct[0] = g_cpuTotal; g_hdrPct[1] = g_memPct; g_hdrPct[2] = g_diskPct; g_hdrPct[3] = g_netPct;
    for (int i = 0; i < 4; i++) {
        g_hdrT[i] = THdr(g_hdrPct[i]);
        swprintf(g_hdrTxt[i], 16, L"%d%%", (int)(g_hdrPct[i] + 0.5));
    }
}

static const COLORREF P_CPU  = RGB(36, 146, 208);
static const COLORREF P_MEM  = RGB(170, 70, 215);
static const COLORREF P_DISK = RGB(90, 190, 40);
static const COLORREF P_NET  = RGB(214, 125, 45);
static const COLORREF P_GPU  = RGB(65, 125, 255);

struct SideItem { int kind, idx; };
static std::vector<SideItem> g_side;
static int g_perfKind = 0, g_perfIdx = 0;
static bool g_perfInit = false, g_cpuLogical = false, g_showKernel = false;
static unsigned g_perfTicks = 0;

struct CpuInfo {
    std::wstring name; int sockets = 0, cores = 0, logical = 0;
    ULONGLONG l1 = 0, l2 = 0, l3 = 0; bool virt = false; DWORD baseMhz = 0, curMhz = 0;
};
static CpuInfo g_cpu;
struct MemLive { ULONGLONG total = 0, avail = 0, commit = 0, commitLimit = 0, cached = 0, paged = 0, nonpaged = 0, reserved = 0; };
static MemLive g_ml;
static std::wstring g_memSpeed, g_memSlots, g_memForm;
static ULONGLONG g_installedMem = 0;
static ULONG g_procCount = 0, g_thrCount = 0, g_hndCount = 0;
static wchar_t g_uptime[48];

static std::wstring Trim(std::wstring s) {
    size_t a = s.find_first_not_of(L" \t\r\n"), b = s.find_last_not_of(L" \t\r\n");
    return a == std::wstring::npos ? std::wstring() : s.substr(a, b - a + 1);
}

static void LoadCpuInfo() {
    HKEY k;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        wchar_t b[128] = {0}; DWORD sz = sizeof(b) - 2, ty = 0;
        if (RegQueryValueExW(k, L"ProcessorNameString", nullptr, &ty, (BYTE*)b, &sz) == ERROR_SUCCESS) g_cpu.name = Trim(b);
        RegCloseKey(k);
    }
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationAll, nullptr, &len);
    if (len) {
        std::vector<BYTE> buf(len);
        if (GetLogicalProcessorInformationEx(RelationAll, (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)buf.data(), &len)) {
            for (BYTE* p = buf.data(); p < buf.data() + len;) {
                auto* e = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)p;
                if (e->Relationship == RelationProcessorPackage) g_cpu.sockets++;
                else if (e->Relationship == RelationProcessorCore) {
                    g_cpu.cores++;
                    for (WORD g = 0; g < e->Processor.GroupCount; g++)
                        for (KAFFINITY m = e->Processor.GroupMask[g].Mask; m; m &= m - 1) g_cpu.logical++;
                } else if (e->Relationship == RelationCache) {
                    if (e->Cache.Level == 1) g_cpu.l1 += e->Cache.CacheSize;
                    else if (e->Cache.Level == 2) g_cpu.l2 += e->Cache.CacheSize;
                    else if (e->Cache.Level == 3) g_cpu.l3 += e->Cache.CacheSize;
                }
                p += e->Size;
            }
        }
    }
    if (g_cpu.sockets == 0) g_cpu.sockets = 1;
    if (g_cpu.logical == 0) g_cpu.logical = g_nCpu;
    if (g_cpu.cores == 0) g_cpu.cores = g_cpu.logical;
#ifndef PF_VIRT_FIRMWARE_ENABLED
#define PF_VIRT_FIRMWARE_ENABLED 21
#endif
    g_cpu.virt = IsProcessorFeaturePresent(PF_VIRT_FIRMWARE_ENABLED) != 0;
}

static void LoadSmbios() {
    UINT sz = GetSystemFirmwareTable(0x52534D42, 0, nullptr, 0);
    if (sz < 8) return;
    std::vector<BYTE> b(sz);
    if (GetSystemFirmwareTable(0x52534D42, 0, b.data(), sz) != sz) return;
    DWORD len = *(const DWORD*)(b.data() + 4);
    const BYTE* p = b.data() + 8;
    const BYTE* end = p + std::min<size_t>(len, sz - 8);
    int slots = 0, used = 0; unsigned speed = 0, form = 0;
    while (p + 4 <= end) {
        BYTE type = p[0], l = p[1];
        if (type == 127 || l < 4) break;
        if (type == 17 && l >= 0x15 && p + l <= end) {
            slots++;
            WORD size = *(const WORD*)(p + 0x0C);
            if (size != 0) {
                used++; form = p[0x0E];
                unsigned sp = l >= 0x17 ? *(const WORD*)(p + 0x15) : 0;
                unsigned cs = l >= 0x22 ? *(const WORD*)(p + 0x20) : 0;
                unsigned s = (cs && cs != 0xFFFF) ? cs : (sp != 0xFFFF ? sp : 0);
                if (s > speed) speed = s;
            }
        }
        const BYTE* q = p + l;
        while (q + 1 < end && !(q[0] == 0 && q[1] == 0)) q++;
        p = q + 2;
    }
    wchar_t t[64];
    if (speed) { swprintf(t, 64, L"%u MHz", speed); g_memSpeed = t; }
    if (slots) { swprintf(t, 64, L"%d of %d", used, slots); g_memSlots = t; }
    static const wchar_t* kForm[] = {L"", L"Other", L"Unknown", L"SIMM", L"SIP", L"Chip", L"DIP", L"ZIP", L"Proprietary card",
                                     L"DIMM", L"TSOP", L"Row of chips", L"RIMM", L"SODIMM", L"SRIMM", L"FB-DIMM"};
    if (form > 0 && form < sizeof(kForm) / sizeof(kForm[0])) g_memForm = kForm[form];
}

static BOOL CALLBACK PageFileCb(LPVOID ctx, PENUM_PAGE_FILE_INFORMATION, LPCWSTR name) {
    const wchar_t* c = wcschr(name, L':');
    if (c && c > name) ((std::wstring*)ctx)->push_back((wchar_t)towupper(c[-1]));
    return TRUE;
}
static std::wstring AnsiToW(const char* s) {
    if (!s || !*s) return L"";
    int n = MultiByteToWideChar(CP_ACP, 0, s, -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_ACP, 0, s, -1, &w[0], n);
    return w;
}
static void LoadDisks() {
    std::wstring pf; EnumPageFilesW(PageFileCb, &pf);
    DWORD drives = GetLogicalDrives();
    wchar_t sysL = (wchar_t)towupper(g_sysDir.empty() ? L'C' : g_sysDir[0]);
    for (size_t di = 0; di < g_disks.size(); di++) {
        DiskInfo& d = g_disks[di];
        for (int li = 0; li < 26; li++) {
            if (!(drives & (1u << li))) continue;
            wchar_t L = (wchar_t)(L'A' + li);
            wchar_t vol[8] = {L'\\', L'\\', L'.', L'\\', L, L':', 0};
            HANDLE h = CreateFileW(vol, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;
            STORAGE_DEVICE_NUMBER sdn{}; DWORD br = 0;
            bool match = DeviceIoControl(h, IOCTL_STORAGE_GET_DEVICE_NUMBER, nullptr, 0, &sdn, sizeof sdn, &br, nullptr) &&
                         sdn.DeviceType == FILE_DEVICE_DISK && (int)sdn.DeviceNumber == d.num;
            CloseHandle(h);
            if (!match) continue;
            if (!d.letters.empty()) d.letters += L" ";
            d.letters += std::wstring(1, L) + L":";
            wchar_t root[4] = {L, L':', L'\\', 0}; ULARGE_INTEGER tot{};
            if (GetDiskFreeSpaceExW(root, nullptr, &tot, nullptr)) d.formatted += tot.QuadPart;
            if (L == sysL) d.sys = true;
            if (pf.find(L) != std::wstring::npos) d.pagefile = true;
        }
        wchar_t nm[96];
        if (d.letters.empty()) swprintf(nm, 96, L"Disk %d", d.num);
        else swprintf(nm, 96, L"Disk %d (%ls)", d.num, d.letters.c_str());
        d.name = nm;

        HANDLE h = g_disk[di]; DWORD br = 0;
        alignas(8) BYTE gb[512];
        if (DeviceIoControl(h, IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, nullptr, 0, gb, sizeof gb, &br, nullptr))
            d.capacity = (ULONGLONG)((DISK_GEOMETRY_EX*)gb)->DiskSize.QuadPart;
        STORAGE_PROPERTY_QUERY q{}; q.PropertyId = StorageDeviceProperty; q.QueryType = PropertyStandardQuery;
        alignas(8) BYTE out[1024]; bool removable = false;
        if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, out, sizeof out, &br, nullptr)) {
            auto* sd = (STORAGE_DEVICE_DESCRIPTOR*)out;
            removable = sd->RemovableMedia != 0;
            std::wstring v = sd->VendorIdOffset ? AnsiToW((const char*)out + sd->VendorIdOffset) : L"";
            std::wstring p = sd->ProductIdOffset ? AnsiToW((const char*)out + sd->ProductIdOffset) : L"";
            d.model = Trim(Trim(v) + L" " + Trim(p));
        }
        d.type = removable ? L"Removable" : L"Unknown";
        STORAGE_PROPERTY_QUERY q2{}; q2.PropertyId = StorageDeviceSeekPenaltyProperty; q2.QueryType = PropertyStandardQuery;
        DEVICE_SEEK_PENALTY_DESCRIPTOR sp{};
        if (!removable && DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q2, sizeof q2, &sp, sizeof sp, &br, nullptr))
            d.type = sp.IncursSeekPenalty ? L"HDD" : L"SSD";
        if (d.model.empty()) d.model = d.name;
    }
}

static void UpdateIps() {
    ULONG sz = 0;
    GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, nullptr, &sz);
    if (!sz) return;
    std::vector<BYTE> buf(sz);
    auto* aa = (IP_ADAPTER_ADDRESSES*)buf.data();
    if (GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, aa, &sz) != NO_ERROR) return;
    for (auto& n : g_nifs) {
        n.ipv4.clear(); n.ipv6.clear();
        for (auto* a = aa; a; a = a->Next) {
            if (a->Luid.Value != n.luid) continue;
            for (auto* u = a->FirstUnicastAddress; u; u = u->Next) {
                wchar_t s[64] = {0};
                if (u->Address.lpSockaddr->sa_family == AF_INET) {
                    InetNtopW(AF_INET, &((sockaddr_in*)u->Address.lpSockaddr)->sin_addr, s, 64);
                    if (n.ipv4.empty()) n.ipv4 = s;
                } else if (u->Address.lpSockaddr->sa_family == AF_INET6) {
                    InetNtopW(AF_INET6, &((sockaddr_in6*)u->Address.lpSockaddr)->sin6_addr, s, 64);
                    if (n.ipv6.empty()) n.ipv6 = s;
                }
            }
        }
    }
}

struct GpuAdapter { std::wstring name, driver, luidKey; ULONGLONG ded = 0, shared = 0; };
static std::vector<GpuAdapter> g_gpus;
enum { GE_3D, GE_COPY, GE_DEC, GE_ENC, GE_PROC, GE_N };
static Hist g_gEng[GE_N], g_gDed, g_gShr;
static double g_gNow[GE_N], g_gUtil = 0;
static ULONGLONG g_gDedUse = 0, g_gShrUse = 0;
static bool g_gpuTried = false, g_gpuOk = false, g_gSawProc = false;
static PDH_HQUERY g_gQ = nullptr;
static PDH_HCOUNTER g_gcEng = nullptr, g_gcDed = nullptr, g_gcShr = nullptr;
static std::vector<BYTE> g_pdhBuf;

static void LoadGpus() {
    IDXGIFactory1* f = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&f)) || !f) return;
    for (UINT i = 0;; i++) {
        IDXGIAdapter1* a = nullptr;
        if (f->EnumAdapters1(i, &a) == DXGI_ERROR_NOT_FOUND || !a) break;
        DXGI_ADAPTER_DESC1 d;
        if (SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            GpuAdapter g;
            g.name = Trim(d.Description); g.ded = d.DedicatedVideoMemory; g.shared = d.SharedSystemMemory;
            wchar_t k[48]; swprintf(k, 48, L"luid_0x%08X_0x%08X", (unsigned)d.AdapterLuid.HighPart, (unsigned)d.AdapterLuid.LowPart);
            g.luidKey = Lower(k);
            LARGE_INTEGER ver{};
            if (SUCCEEDED(a->CheckInterfaceSupport(__uuidof(IDXGIDevice), &ver))) {
                wchar_t v[48];
                swprintf(v, 48, L"%u.%u.%u.%u", (unsigned)HIWORD(ver.HighPart), (unsigned)LOWORD(ver.HighPart),
                         (unsigned)HIWORD(ver.LowPart), (unsigned)LOWORD(ver.LowPart));
                g.driver = v;
            }
            g_gpus.push_back(g);
        }
        a->Release();
    }
    f->Release();
}
static void GpuInit() {
    if (g_gpuTried) return;
    g_gpuTried = true;
    if (PdhOpenQueryW(nullptr, 0, &g_gQ) != ERROR_SUCCESS) { g_gQ = nullptr; return; }
    if (PdhAddEnglishCounterW(g_gQ, L"\\GPU Engine(*)\\Utilization Percentage", 0, &g_gcEng) != ERROR_SUCCESS) {
        PdhCloseQuery(g_gQ); g_gQ = nullptr; return;
    }
    if (PdhAddEnglishCounterW(g_gQ, L"\\GPU Adapter Memory(*)\\Dedicated Usage", 0, &g_gcDed) != ERROR_SUCCESS) g_gcDed = nullptr;
    if (PdhAddEnglishCounterW(g_gQ, L"\\GPU Adapter Memory(*)\\Shared Usage", 0, &g_gcShr) != ERROR_SUCCESS) g_gcShr = nullptr;
    PdhCollectQueryData(g_gQ);
    g_gpuOk = true;
}
static bool PdhArray(PDH_HCOUNTER c, PDH_FMT_COUNTERVALUE_ITEM_W*& items, DWORD& n) {
    DWORD sz = 0; n = 0; items = nullptr;
    PDH_STATUS st = PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &sz, &n, nullptr);
    if (st != (PDH_STATUS)PDH_MORE_DATA) return false;
    g_pdhBuf.resize(sz);
    items = (PDH_FMT_COUNTERVALUE_ITEM_W*)g_pdhBuf.data();
    st = PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &sz, &n, items);
    return st == ERROR_SUCCESS;
}
static bool PdhValid(const PDH_FMT_COUNTERVALUE_ITEM_W& it) {
    return it.FmtValue.CStatus == PDH_CSTATUS_VALID_DATA || it.FmtValue.CStatus == PDH_CSTATUS_NEW_DATA;
}
static bool NameHas(const wchar_t* nm, const std::wstring& needle) {
    if (needle.empty()) return true;
    wchar_t buf[256]; size_t n = wcslen(nm); if (n > 255) n = 255;
    memcpy(buf, nm, n * sizeof(wchar_t)); buf[n] = 0;
    CharLowerBuffW(buf, (DWORD)n);
    return wcsstr(buf, needle.c_str()) != nullptr;
}
static int g_gInst = 0;
static void GpuSample() {
    if (!g_gpuOk || PdhCollectQueryData(g_gQ) != ERROR_SUCCESS) return;
    const std::wstring want = g_gpus.empty() ? std::wstring() : g_gpus[0].luidKey;
    PDH_FMT_COUNTERVALUE_ITEM_W* it = nullptr; DWORD n = 0;
    if (PdhArray(g_gcEng, it, n)) {
        g_gInst = (int)n;
        bool filter = false;
        if (!want.empty()) for (DWORD i = 0; i < n && !filter; i++) if (it[i].szName && NameHas(it[i].szName, want)) filter = true;
        struct E { int type; double sum; };
        static std::unordered_map<std::wstring, E> eng;
        eng.clear();
        for (DWORD i = 0; i < n; i++) {
            const wchar_t* nm = it[i].szName;
            if (!nm || !PdhValid(it[i])) continue;
            if (filter && !NameHas(nm, want)) continue;
            const wchar_t* e = wcsstr(nm, L"_eng_");
            const wchar_t* t = wcsstr(nm, L"_engtype_");
            if (!e || !t || t < e + 5) continue;
            int type = -1; const wchar_t* ty = t + 9;
            if (!_wcsicmp(ty, L"3D")) type = GE_3D;
            else if (!_wcsicmp(ty, L"Copy")) type = GE_COPY;
            else if (!_wcsicmp(ty, L"VideoDecode")) type = GE_DEC;
            else if (!_wcsicmp(ty, L"VideoEncode")) type = GE_ENC;
            else if (!_wcsicmp(ty, L"VideoProcessing")) type = GE_PROC;
            if (type < 0) continue;
            if (type == GE_PROC) g_gSawProc = true;
            E& x = eng[std::wstring(e + 5, t)];
            x.type = type; x.sum += it[i].FmtValue.doubleValue;
        }
        double mx[GE_N] = {0, 0, 0, 0, 0};
        for (auto& kv : eng) mx[kv.second.type] = std::max(mx[kv.second.type], kv.second.sum);
        g_gUtil = 0;
        for (int i = 0; i < GE_N; i++) {
            g_gNow[i] = std::min(100.0, mx[i]);
            g_gEng[i].push((float)g_gNow[i]);
            g_gUtil = std::max(g_gUtil, g_gNow[i]);
        }
    } else g_gInst = 0;
    auto memSum = [&](PDH_HCOUNTER c) -> ULONGLONG {
        PDH_FMT_COUNTERVALUE_ITEM_W* m = nullptr; DWORD cnt = 0; double sum = 0;
        if (!c || !PdhArray(c, m, cnt)) return 0;
        bool filter = false;
        if (!want.empty()) for (DWORD i = 0; i < cnt && !filter; i++) if (m[i].szName && NameHas(m[i].szName, want)) filter = true;
        for (DWORD i = 0; i < cnt; i++)
            if (m[i].szName && PdhValid(m[i]) && (!filter || NameHas(m[i].szName, want))) sum += m[i].FmtValue.doubleValue;
        return (ULONGLONG)sum;
    };
    g_gDedUse = memSum(g_gcDed); g_gShrUse = memSum(g_gcShr);
    g_gDed.push((float)g_gDedUse); g_gShr.push((float)g_gShrUse);
}

static void BuildSide() {
    g_side.clear();
    g_side.push_back({0, 0});
    g_side.push_back({1, 0});
    for (int i = 0; i < (int)g_disks.size(); i++) g_side.push_back({2, i});
    for (int i = 0; i < (int)g_nifs.size(); i++) g_side.push_back({3, i});
    if (!g_gpus.empty()) g_side.push_back({4, 0});
    bool found = false;
    for (auto& s : g_side) if (s.kind == g_perfKind && s.idx == g_perfIdx) found = true;
    if (!found) { g_perfKind = 0; g_perfIdx = 0; }
}
static void PerfLive() {
    struct PPI { ULONG Number, MaxMhz, CurrentMhz, MhzLimit, MaxIdleState, CurrentIdleState; };
    std::vector<PPI> ppi(g_nCpu);
    if (CallNtPowerInformation(ProcessorInformation, nullptr, 0, ppi.data(), (ULONG)(ppi.size() * sizeof(PPI))) == 0) {
        ULONGLONG s = 0; for (auto& p : ppi) s += p.CurrentMhz;
        g_cpu.curMhz = (DWORD)(s / ppi.size()); g_cpu.baseMhz = ppi[0].MaxMhz;
    }
    PERFORMANCE_INFORMATION pi{}; pi.cb = sizeof pi;
    if (GetPerformanceInfo(&pi, sizeof pi)) {
        ULONGLONG ps = pi.PageSize;
        g_ml.total = pi.PhysicalTotal * ps; g_ml.avail = pi.PhysicalAvailable * ps;
        g_ml.commit = pi.CommitTotal * ps; g_ml.commitLimit = pi.CommitLimit * ps;
        g_ml.cached = pi.SystemCache * ps; g_ml.paged = pi.KernelPaged * ps; g_ml.nonpaged = pi.KernelNonpaged * ps;
        g_procCount = pi.ProcessCount; g_thrCount = pi.ThreadCount; g_hndCount = pi.HandleCount;
        g_ml.reserved = g_installedMem > g_ml.total ? g_installedMem - g_ml.total : 0;
    }
    ULONGLONG sec = GetTickCount64() / 1000;
    swprintf(g_uptime, 48, L"%llu:%02llu:%02llu:%02llu", sec / 86400, (sec / 3600) % 24, (sec / 60) % 60, sec % 60);
    if (g_perfTicks % 10 == 0) UpdateIps();
    GpuSample();
    BuildSide();
}
static void PerfEnter() {
    if (!g_perfInit) {
        g_perfInit = true;
        LoadCpuInfo(); LoadSmbios(); LoadDisks(); LoadGpus();
        ULONGLONG kb = 0;
        if (GetPhysicallyInstalledSystemMemory(&kb)) g_installedMem = kb * 1024;
    }
    if (!g_gpus.empty()) GpuInit();
    PerfLive();
}
static void PerfInvalidate() {
    if (!g_main) return;
    RECT c; GetClientRect(g_main, &c);
    RECT r = {0, g_menuH + g_tabH, c.right, c.bottom - g_bottomH};
    InvalidateRect(g_main, &r, FALSE);
}
static void PerfTick() {
    g_perfTicks++;
    PerfLive();
    PerfInvalidate();
}
static void PerfShutdown() { if (g_gQ) { PdhCloseQuery(g_gQ); g_gQ = nullptr; } }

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

struct UserSess { DWORD id; std::wstring name; bool disconnected; };
static std::vector<UserSess> g_users;
static std::unordered_set<DWORD> g_userExpanded;

static void BuildUserRows() {
    g_users.clear();
    WTS_SESSION_INFOW* si = nullptr; DWORD n = 0;
    if (WTSEnumerateSessionsW(WTS_CURRENT_SERVER_HANDLE, 0, 1, &si, &n)) {
        for (DWORD i = 0; i < n; i++) {
            if (si[i].SessionId == 0) continue;
            LPWSTR name = nullptr; DWORD bytes = 0;
            if (WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, si[i].SessionId, WTSUserName, &name, &bytes)) {
                if (name && name[0]) g_users.push_back({si[i].SessionId, name, si[i].State == WTSDisconnected});
                WTSFreeMemory(name);
            }
        }
        WTSFreeMemory(si);
    }
    std::vector<Row> urows;
    for (int i = 0; i < (int)g_users.size(); i++) {
        Row r; r.kind = 4; r.user = i; r.aux = (int)g_users[i].id; r.count = 0; r.expandable = true;
        for (auto& kv : g_procs) {
            Proc* p = kv.second.get();
            if (p->session != g_users[i].id) continue;
            r.count++; r.cpu += p->cpu; r.mem += p->mem; r.disk += p->disk; r.net += p->net;
        }
        r.cpu = std::min(100.0, r.cpu);
        if (g_expandAllPending) g_userExpanded.insert(g_users[i].id);
        r.expanded = g_userExpanded.count(g_users[i].id) > 0;
        urows.push_back(r);
    }
    g_expandAllPending = false;
    std::sort(urows.begin(), urows.end(), [](const Row& a, const Row& b) {
        auto cmp = [](double x, double y) { return x < y ? -1 : x > y ? 1 : 0; };
        int c = 0;
        switch (g_sortCol) {
            case 0: c = _wcsicmp(g_users[a.user].name.c_str(), g_users[b.user].name.c_str()); break;
            case 1: c = (int)g_users[a.user].disconnected - (int)g_users[b.user].disconnected; break;
            case 2: c = cmp(a.cpu, b.cpu); break;
            case 3: c = cmp((double)a.mem, (double)b.mem); break;
            case 4: c = cmp(a.disk, b.disk); break;
            case 5: c = cmp(a.net, b.net); break;
        }
        if (!g_sortAsc) c = -c;
        return c ? c < 0 : a.aux < b.aux;
    });
    for (auto& u : urows) {
        g_rows.push_back(u);
        if (!u.expanded) continue;
        std::vector<Row> kids;
        for (auto& kv : g_procs) if (kv.second->session == (DWORD)u.aux) kids.push_back(MakeRow(3, kv.second.get()));
        std::sort(kids.begin(), kids.end(), RowLess);
        for (auto& k : kids) g_rows.push_back(k);
    }
}

static void BuildRows() {
    g_rows.clear();
    if (g_tab == 4) { BuildUserRows(); return; }
    struct App { Proc* rep; std::vector<Proc*> procs; };
    static std::vector<App> apps; apps.clear();
    static std::unordered_map<std::wstring, int> appIdx; appIdx.clear();
    for (auto& kv : g_procs) {
        Proc* p = kv.second.get();
        if (!p->hasWin) continue;
        auto r = appIdx.emplace(p->key, (int)apps.size());
        if (r.second) apps.push_back({p, {}});
        else if (p->pid < apps[r.first->second].rep->pid) apps[r.first->second].rep = p;
    }
    static std::vector<Row> bg, win; bg.clear(); win.clear();
    for (auto& kv : g_procs) {
        Proc* p = kv.second.get();
        auto it = appIdx.find(p->key);
        if (it != appIdx.end()) apps[it->second].procs.push_back(p);
        else if (p->isWin) win.push_back(MakeRow(2, p));
        else bg.push_back(MakeRow(2, p));
    }
    static std::vector<Row> appRows; appRows.clear();
    for (int i = 0; i < (int)apps.size(); i++) {
        App& a = apps[i];
        Row r = MakeRow(1, a.rep);
        r.cpu = r.disk = r.net = 0; r.mem = 0; r.hung = false;
        for (Proc* p : a.procs) { r.cpu += p->cpu; r.disk += p->disk; r.net += p->net; r.mem += p->mem; r.hung |= p->hung; }
        r.cpu = std::min(100.0, r.cpu);
        r.count = (int)a.procs.size(); r.aux = i;
        r.expandable = r.count > 1;
        if (r.expandable && g_expandAllPending) g_expanded.insert(a.rep->key);
        r.expanded = r.expandable && g_expanded.count(a.rep->key) > 0;
        appRows.push_back(r);
    }
    g_expandAllPending = false;
    std::sort(appRows.begin(), appRows.end(), RowLess);

    if (!g_groupByType) {
        static std::vector<Row> all;
        all = appRows;
        all.insert(all.end(), bg.begin(), bg.end());
        all.insert(all.end(), win.begin(), win.end());
        std::sort(all.begin(), all.end(), RowLess);
        for (auto& r : all) {
            g_rows.push_back(r);
            if (r.kind != 1 || !r.expanded) continue;
            std::vector<Row> kids;
            for (Proc* p : apps[r.aux].procs) kids.push_back(MakeRow(3, p));
            std::sort(kids.begin(), kids.end(), RowLess);
            for (auto& k : kids) g_rows.push_back(k);
        }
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

static struct { bool has = false; int kind = 0, group = 0; DWORD pid = 0; std::wstring key; } g_sel;
static int g_selIdx = -1;
static bool g_inRefresh = false;
static void SetSelFromRow(const Row& r) {
    g_sel.has = true; g_sel.kind = r.kind; g_sel.group = r.group;
    g_sel.pid = r.kind == 4 ? (DWORD)r.aux : r.p ? r.p->pid : 0;
    g_sel.key = (r.kind == 1 && r.p) ? r.p->key : std::wstring();
}
static bool MatchSel(const Row& r) {
    if (r.kind != g_sel.kind) return false;
    if (r.kind == 0) return r.group == g_sel.group;
    if (r.kind == 1) return r.p->key == g_sel.key;
    if (r.kind == 4) return (DWORD)r.aux == g_sel.pid;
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
    uint64_t hh = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { hh = (hh ^ v) * 1099511628211ull; };
    mix(g_rows.size());
    for (const Row& r : g_rows) {
        mix((uint64_t)r.kind | ((uint64_t)r.group << 8) | ((uint64_t)r.count << 16) |
            ((uint64_t)(r.hung ? 1 : 0) << 40) | ((uint64_t)(r.expanded ? 1 : 0) << 41));
        mix(r.p ? r.p->pid : 0); mix((uint64_t)r.aux);
        if (r.kind == 4) mix(g_users[r.user].disconnected ? 1 : 0);
        mix(r.p && r.p->suspended ? 1 : 0);
        mix((uint64_t)(r.cpu * 10.0 + 0.5)); mix((r.mem * 10) >> 20);
        mix((uint64_t)(r.disk * 10.0 + 0.5)); mix((uint64_t)(r.net * 10.0 + 0.5));
    }
    uint64_t hd = (uint64_t)g_sortCol * 2 + (g_sortAsc ? 1 : 0);
    for (int i = 0; i < 4; i++) hd = hd * 1000003ull + (uint64_t)(g_hdrPct[i] * 4.0 + 0.5);
    static uint64_t lastList = 0, lastHdr = 0; static bool lastEnd = false;
    if (hh != lastList) { lastList = hh; InvalidateRect(g_list, nullptr, FALSE); }
    if (g_hdr && hd != lastHdr) { lastHdr = hd; InvalidateRect(g_hdr, nullptr, FALSE); }
    bool en = g_selIdx >= 0 && g_selIdx < (int)g_rows.size() && g_rows[g_selIdx].kind != 0;
    if (en != lastEnd) { lastEnd = en; RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE); }
}
static void Refresh() {
    Sample();
    if (g_simple) SimpleTick();
    else if (g_tab == 0 || g_tab == 4) { BuildRows(); ApplyRows(); }
    else if (g_tab == 1) PerfTick();
    else if (g_tab == 5) DetailsTick();
    else if (g_tab == 6) ServicesTick();
    else if (g_tab == 2) HistoryApply();
}
static void Rebuild() { BuildRows(); ApplyRows(); }

static void CellText(const Row& r, int col, wchar_t* b, int n) {
    b[0] = 0;
    if (r.kind == 0) { if (col == 0) swprintf(b, n, L"%ls (%d)", kGroupName[r.group], r.count); return; }
    switch (col) {
        case 0:
            if (r.kind == 4) swprintf(b, n, L"%ls (%d)", g_users[r.user].name.c_str(), r.count);
            else if (r.kind == 1 && r.count > 1) swprintf(b, n, L"%ls (%d)", r.p->name.c_str(), r.count);
            else lstrcpynW(b, r.p->name.c_str(), n);
            break;
        case 1:
            if (r.kind == 4) { if (g_users[r.user].disconnected) lstrcpynW(b, L"Disconnected", n); }
            else if (r.hung) lstrcpynW(b, L"Not responding", n);
            else if (r.p && r.p->suspended) lstrcpynW(b, L"Suspended", n);
            break;
        case 2: if (r.cpu < 0.05) lstrcpynW(b, L"0%", n); else swprintf(b, n, L"%.1f%%", r.cpu); break;
        case 3: { double mb = (double)r.mem / 1048576.0;
                  if (mb < 1024.0) swprintf(b, n, L"%.1f MB", mb); else swprintf(b, n, L"%.2f GB", mb / 1024.0); break; }
        case 4: if (r.disk < 0.05) lstrcpynW(b, L"0 MB/s", n); else swprintf(b, n, L"%.1f MB/s", r.disk); break;
        case 5: if (r.net < 0.05) lstrcpynW(b, L"0 Mbps", n); else swprintf(b, n, L"%.1f Mbps", r.net); break;
    }
}

static bool g_curSel = false;
static int RowLevel(const Row& r) {
    if (r.kind == 0 || r.kind == 4) return 0;
    int base = (g_tab == 4 || !g_groupByType) ? 0 : 1;
    return r.kind == 3 ? base + 1 : base;
}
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
        int lvl = RowLevel(r);
        int x = rc.left + S(6) + lvl * S(18);
        int cy = (rc.top + rc.bottom) / 2;
        if (r.expandable) {
            int s = std::max(3, S(3));
            if (r.expanded) Chevron(dc, x + S(3), cy - s / 2, s, 1);
            else            Chevron(dc, x + S(5), cy - s, s, 0);
        }
        x += S(18);
        if (r.kind != 0) {
            int ic = r.kind == 4 ? (g_userIcon >= 0 ? g_userIcon : g_genericIcon) : r.p->icon >= 0 ? r.p->icon : g_genericIcon;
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
            Txt(dc, (i == 0 && g_tab == 4) ? L"User" : kCols[i], nr, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, i == g_hdrHot ? C_TEXT : C_DIM, g_font);
        }
    }
    RECT bl = {0, cr.bottom - 1, cr.right, cr.bottom}; Fill(dc, bl, C_LINE);
}
static LRESULT CALLBACK HeaderProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    switch (m) {
        case WM_RBUTTONUP: ColumnMenu(h); return 0;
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

static HFONT MakeFont(int px, int weight) {
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}
static void ApplyChromeMetrics() {
    bool bare = g_summary || g_simple;
    g_menuH = bare ? 0 : S(24); g_tabH = bare ? 0 : S(28); g_bottomH = g_summary ? 0 : S(48);
}
static void SetListMetrics(HWND lv) {
    if (!lv) return;
    SendMessageW(lv, WM_SETFONT, (WPARAM)g_font, TRUE);
    HIMAGELIST il = ImageList_Create(1, g_rowH, ILC_COLOR32, 1, 1);
    HIMAGELIST old = ListView_SetImageList(lv, il, LVSIL_SMALL);
    if (old) ImageList_Destroy(old);
}
static void RebuildGdi() {
    if (g_font) DeleteObject(g_font);
    if (g_fontB) DeleteObject(g_fontB);
    if (g_fontPct) DeleteObject(g_fontPct);
    if (g_fontTitle) DeleteObject(g_fontTitle);
    if (g_fontNum) DeleteObject(g_fontNum);
    if (g_penChev) DeleteObject(g_penChev);
    g_fontTitle = MakeFont(MulDiv(17, g_dpi, 72), FW_NORMAL);
    g_fontNum = MakeFont(MulDiv(15, g_dpi, 72), FW_NORMAL);
    g_font = MakeFont(MulDiv(9, g_dpi, 72), FW_NORMAL);
    g_fontB = MakeFont(MulDiv(9, g_dpi, 72), FW_SEMIBOLD);
    g_fontPct = MakeFont(MulDiv(13, g_dpi, 72), FW_NORMAL);
    g_penChev = CreatePen(PS_SOLID, std::max(1, S(1)), C_DIM);
    ApplyChromeMetrics(); g_hdrH = S(56); g_dhdrH = S(30); g_rowH = S(24); g_iconPx = S(16);
    for (HWND lv : {g_list, g_dlist, g_slist, g_blist, g_alist, g_flist}) SetListMetrics(lv);
}

static void InitDarkMode() {
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!ux) return;
    typedef int(WINAPI * FnMode)(int);
    typedef void(WINAPI * FnFlush)();
    FnMode setMode = (FnMode)GetProcAddress(ux, MAKEINTRESOURCEA(135));
    FnFlush flush = (FnFlush)GetProcAddress(ux, MAKEINTRESOURCEA(136));
    if (setMode) setMode(2 );
    if (flush) flush();
}
static void DarkWindow(HWND h) {
    BOOL dark = TRUE;
    if (FAILED(DwmSetWindowAttribute(h, 20, &dark, sizeof dark))) DwmSetWindowAttribute(h, 19, &dark, sizeof dark);
    COLORREF cap = C_CHROME, txt = RGB(235, 235, 235);
    DwmSetWindowAttribute(h, 35, &cap, sizeof cap);
    DwmSetWindowAttribute(h, 36, &txt, sizeof txt);
    typedef BOOL(WINAPI * FnAllow)(HWND, BOOL);
    static FnAllow allow = (FnAllow)GetProcAddress(GetModuleHandleW(L"uxtheme.dll"), MAKEINTRESOURCEA(133));
    if (allow) allow(h, TRUE);
}

static void StyleList(HWND lv) {
    DarkWindow(lv);
    SetWindowTheme(lv, L"DarkMode_Explorer", nullptr);
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(lv, C_LIST);
    ListView_SetTextBkColor(lv, C_LIST);
    ListView_SetTextColor(lv, C_TEXT);
}
static void DoCommand(int id);
struct FRow { std::wstring key, name, path; int icon = -1; bool hung = false; };
static std::vector<FRow> g_frows;
static std::wstring g_fSelKey;
static int g_fSelIdx = -1;
static bool g_fInRefresh = false;

static FRow* FSel() { return (g_fSelIdx >= 0 && g_fSelIdx < (int)g_frows.size()) ? &g_frows[g_fSelIdx] : nullptr; }

static void SimpleTick() {
    g_frows.clear();
    for (auto& kv : g_procs) {
        const Proc* p = kv.second.get();
        if (!p->hasWin || p->pid == GetCurrentProcessId()) continue;
        bool have = false;
        for (auto& r : g_frows) if (r.key == p->key) { r.hung |= p->hung; have = true; break; }
        if (!have) g_frows.push_back({p->key, p->name, p->path, p->icon, p->hung});
    }
    std::sort(g_frows.begin(), g_frows.end(), [](const FRow& a, const FRow& b) {
        int c = _wcsicmp(a.name.c_str(), b.name.c_str()); return c ? c < 0 : a.key < b.key; });
    g_fInRefresh = true;
    ListView_SetItemCountEx(g_flist, (int)g_frows.size(), LVSICF_NOSCROLL);
    ListView_SetItemState(g_flist, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
    g_fSelIdx = -1;
    for (int i = 0; i < (int)g_frows.size(); i++) if (g_frows[i].key == g_fSelKey) { g_fSelIdx = i; break; }
    if (g_fSelIdx >= 0) ListView_SetItemState(g_flist, g_fSelIdx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    g_fInRefresh = false;
    InvalidateRect(g_flist, nullptr, FALSE);
    RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
}
static void SwitchToApp() {
    FRow* r = FSel();
    if (!r) return;
    for (auto& w : g_wins) {
        auto it = g_procs.find(w.pid);
        if (it == g_procs.end() || it->second->key != r->key || !IsWindow(w.hwnd)) continue;
        if (IsIconic(w.hwnd)) ShowWindowAsync(w.hwnd, SW_RESTORE);
        SetForegroundWindow(w.hwnd);
        if (g_minOnUse) ShowWindow(g_main, SW_MINIMIZE);
        return;
    }
}
static void SimpleEndTask() {
    FRow* r = FSel();
    if (!r) return;
    bool posted = false;
    if (!r->hung)
        for (auto& w : g_wins) {
            auto it = g_procs.find(w.pid);
            if (it != g_procs.end() && it->second->key == r->key) { PostMessageW(w.hwnd, WM_CLOSE, 0, 0); posted = true; }
        }
    if (posted) return;
    for (auto& kv : g_procs) {
        if (kv.second->key != r->key) continue;
        HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, kv.first);
        if (h) { TerminateProcess(h, 1); CloseHandle(h); }
    }
}
static void SimpleCommand(int id) {
    if (id == IDM_SWITCH) { SwitchToApp(); return; }
    if (id == IDM_F_END) { SimpleEndTask(); return; }
    FRow* r = FSel();
    if (!r) return;
    const std::wstring path = r->path, name = r->name;
    if (id == IDM_F_SEARCH) SearchOnline(name);
    else if (id == IDM_F_OPENLOC && !path.empty()) {
        std::wstring a = L"/select,\"" + path + L"\"";
        ShellExecuteW(g_main, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOW);
    } else if (id == IDM_F_PROPS && !path.empty()) {
        SHELLEXECUTEINFOW sei{sizeof sei};
        sei.fMask = SEE_MASK_INVOKEIDLIST; sei.hwnd = g_main; sei.lpVerb = L"properties";
        sei.lpFile = path.c_str(); sei.nShow = SW_SHOW;
        ShellExecuteExW(&sei);
    }
}
static void SimpleContext(POINT screen) {
    FRow* r = FSel();
    if (!r) return;
    UINT gray = r->path.empty() ? MF_GRAYED : 0;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, IDM_SWITCH, L"Switch to");
    AppendMenuW(m, MF_STRING, IDM_F_END, L"End task");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, IDM_RUN, L"Run new task");
    AppendMenuW(m, MF_STRING | (g_topmost ? MF_CHECKED : 0), IDM_TOP, L"Always on top");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | gray, IDM_F_OPENLOC, L"Open file location");
    AppendMenuW(m, MF_STRING, IDM_F_SEARCH, L"Search online");
    AppendMenuW(m, MF_STRING | gray, IDM_F_PROPS, L"Properties");
    int c = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (c) DoCommand(c);
}
static void DrawSimpleRow(NMLVCUSTOMDRAW* cd) {
    HDC dc = cd->nmcd.hdc;
    int idx = (int)cd->nmcd.dwItemSpec;
    RECT rc, cr;
    if (idx < 0 || idx >= (int)g_frows.size() || !ListView_GetItemRect(g_flist, idx, &rc, LVIR_BOUNDS)) return;
    GetClientRect(g_flist, &cr); rc.left = 0; rc.right = cr.right;
    const FRow& r = g_frows[idx];
    bool sel = (ListView_GetItemState(g_flist, idx, LVIS_SELECTED) & LVIS_SELECTED) != 0;
    Fill(dc, rc, sel ? C_SEL : C_LIST);
    int x = S(14), cy = (rc.top + rc.bottom) / 2;
    if (g_sysIL) ImageList_DrawEx(g_sysIL, r.icon >= 0 ? r.icon : g_genericIcon, dc, x, cy - g_iconPx / 2, g_iconPx, g_iconPx,
                                  CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
    RECT tr = {x + g_iconPx + S(8), rc.top, rc.right - S(8), rc.bottom};
    if (r.hung) {
        Txt(dc, L"Not responding", tr, DT_VCENTER | DT_RIGHT, RGB(230, 120, 120), g_font);
        tr.right -= S(120);
    }
    Txt(dc, r.name.c_str(), tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, sel ? RGB(255, 255, 255) : C_TEXT, g_font);
}
static LRESULT OnNotifySimple(NMHDR* nm) {
    switch (nm->code) {
        case NM_CUSTOMDRAW: {
            NMLVCUSTOMDRAW* cd = (NMLVCUSTOMDRAW*)nm;
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) { DrawSimpleRow(cd); return CDRF_SKIPDEFAULT; }
            return CDRF_DODEFAULT;
        }
        case LVN_GETDISPINFOW: {
            NMLVDISPINFOW* di = (NMLVDISPINFOW*)nm;
            if ((di->item.mask & LVIF_TEXT) && di->item.iItem >= 0 && di->item.iItem < (int)g_frows.size())
                lstrcpynW(di->item.pszText, g_frows[di->item.iItem].name.c_str(), di->item.cchTextMax);
            return 0;
        }
        case LVN_ODFINDITEMW: return -1;
        case LVN_ITEMCHANGED: {
            NMLISTVIEW* n = (NMLISTVIEW*)nm;
            if (g_fInRefresh || !(n->uChanged & LVIF_STATE)) return 0;
            if (n->uNewState & LVIS_SELECTED) {
                if (n->iItem >= 0 && n->iItem < (int)g_frows.size()) { g_fSelIdx = n->iItem; g_fSelKey = g_frows[n->iItem].key; }
            } else if (n->iItem == -1 || n->iItem == g_fSelIdx) { g_fSelIdx = -1; g_fSelKey.clear(); }
            RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
            return 0;
        }
        case NM_DBLCLK: SwitchToApp(); return 0;
        case NM_RCLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_flist, &hti) >= 0 && hti.iItem >= 0) {
                ListView_SetItemState(g_flist, hti.iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                POINT p; GetCursorPos(&p); SimpleContext(p);
            }
            return 0;
        }
        case LVN_KEYDOWN: {
            WORD vk = ((NMLVKEYDOWN*)nm)->wVKey;
            if (vk == VK_RETURN) SwitchToApp();
            else if (vk == VK_DELETE) SimpleEndTask();
            return 0;
        }
    }
    return 0;
}
static void CreateSimpleList(HWND parent) {
    g_flist = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS | LVS_REPORT | LVS_OWNERDATA |
                              LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOCOLUMNHEADER,
                              0, 0, 0, 0, parent, nullptr, g_inst, nullptr);
    StyleList(g_flist);
    LVCOLUMNW c{}; c.mask = LVCF_WIDTH; c.cx = S(300);
    ListView_InsertColumn(g_flist, 0, &c);
}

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
    if (g_dlist) {
        MoveWindow(g_dlist, 0, top, c.right, h, TRUE);
        SendMessageW(g_dlist, WM_SIZE, SIZE_RESTORED, MAKELPARAM(c.right, h));
    }
    if (g_slist) {
        MoveWindow(g_slist, 0, top, c.right, h, TRUE);
        SendMessageW(g_slist, WM_SIZE, SIZE_RESTORED, MAKELPARAM(c.right, h));
    }
    if (g_blist) {
        int bh = std::max(0, h - S(26));
        MoveWindow(g_blist, 0, top + S(26), c.right, bh, TRUE);
        SendMessageW(g_blist, WM_SIZE, SIZE_RESTORED, MAKELPARAM(c.right, bh));
    }
    if (g_alist) {
        int ah = std::max(0, h - S(46));
        MoveWindow(g_alist, 0, top + S(46), c.right, ah, TRUE);
        SendMessageW(g_alist, WM_SIZE, SIZE_RESTORED, MAKELPARAM(c.right, ah));
    }
    if (g_flist) {
        MoveWindow(g_flist, 0, top, c.right, h, TRUE);
        ListView_SetColumnWidth(g_flist, 0, std::max(100, (int)c.right - GetSystemMetrics(SM_CXVSCROLL)));
    }
}
static void ApplyColumnDefaults() {
    for (int i = 0; i < 6; i++) if (ListView_GetColumnWidth(g_list, i) > 0) ListView_SetColumnWidth(g_list, i, S(kColW[i]));
}
static void SetTab(int t) {
    g_tab = t;
    ShowWindow(g_list, (t == 0 || t == 4) ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dlist, t == 5 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_slist, t == 6 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_blist, t == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_alist, t == 2 ? SW_SHOW : SW_HIDE);
    if (t == 0) g_groupByType = g_groupPref && g_sortCol == 0;
    if (t == 0 || t == 4) {
        g_inRefresh = true; ListView_SetItemState(g_list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED); g_inRefresh = false;
        g_sel.has = false; g_selIdx = -1;
        RefreshWindows();
        Rebuild();
        InvalidateRect(g_list, nullptr, FALSE); InvalidateRect(g_hdr, nullptr, FALSE);
        SetFocus(g_list);
    }
    else if (t == 1) PerfEnter();
    else if (t == 5) { RefreshWindows(); DetailsEnter(); SetFocus(g_dlist); }
    else if (t == 6) { ServicesEnter(); SetFocus(g_slist); }
    else if (t == 3) { StartupEnter(); SetFocus(g_blist); }
    else if (t == 2) { HistoryEnter(); SetFocus(g_alist); }
    InvalidateRect(g_main, nullptr, FALSE);
}
static RECT g_fullRc = {0, 0, 0, 0}, g_smallRc = {0, 0, 0, 0};
static void MoveFit(int x, int y, int w, int h) {
    MONITORINFO mi{sizeof mi};
    if (GetMonitorInfoW(MonitorFromWindow(g_main, MONITOR_DEFAULTTONEAREST), &mi)) {
        const RECT& wa = mi.rcWork;
        w = std::min(w, (int)(wa.right - wa.left)); h = std::min(h, (int)(wa.bottom - wa.top));
        x = std::max((int)wa.left, std::min(x, (int)wa.right - w)); y = std::max((int)wa.top, std::min(y, (int)wa.bottom - h));
    }
    SetWindowPos(g_main, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}
static void SetSimple(bool s) {
    if (s == g_simple) return;
    if (IsZoomed(g_main)) ShowWindow(g_main, SW_RESTORE);
    RECT cur; GetWindowRect(g_main, &cur);
    g_simple = s;
    ApplyChromeMetrics(); ComputeChrome();
    if (s) {
        g_fullRc = cur;
        for (HWND lv : {g_list, g_dlist, g_slist, g_blist, g_alist}) ShowWindow(lv, SW_HIDE);
        RefreshWindows();
        SimpleTick();
        ShowWindow(g_flist, SW_SHOW);
        int w, h;
        if (g_smallRc.right > g_smallRc.left) { w = g_smallRc.right - g_smallRc.left; h = g_smallRc.bottom - g_smallRc.top; }
        else {
            RECT r = {0, 0, S(390), S(340)};
            AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongPtrW(g_main, GWL_STYLE), FALSE, 0, (UINT)g_dpi);
            w = r.right - r.left; h = r.bottom - r.top;
        }
        MoveFit(cur.left, cur.top, w, h);
        Layout();
        SetFocus(g_flist);
    } else {
        g_smallRc = cur;
        ShowWindow(g_flist, SW_HIDE);
        MoveFit(cur.left, cur.top, g_fullRc.right - g_fullRc.left, g_fullRc.bottom - g_fullRc.top);
        Layout();
        SetTab(g_tab);
    }
    RedrawWindow(g_main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}
static void DoCommand(int id);

enum { DC_NAME, DC_PID, DC_STATUS, DC_USER, DC_CPU, DC_CPUTIME, DC_MEM, DC_THREADS, DC_PRIO, DC_ARCH, DC_UAC, DC_DESC, DC_N };
static const wchar_t* kDCols[DC_N] = {L"Name", L"PID", L"Status", L"User name", L"CPU", L"CPU time",
                                      L"Memory (private working set)", L"Threads", L"Base priority", L"Architecture", L"UAC virtualization", L"Description"};
static const int kDColW[DC_N] = {190, 64, 100, 130, 60, 90, 200, 70, 100, 100, 130, 320};
static bool DRight(int c) { return c == DC_PID || c == DC_CPU || c == DC_CPUTIME || c == DC_MEM || c == DC_THREADS; }

static std::vector<Proc*> g_drows;
static Proc g_idleProc;
static int g_dSortCol = DC_NAME; static bool g_dSortAsc = true;
static int g_dSelIdx = -1; static bool g_dHasSel = false, g_dInRefresh = false, g_dCurSel = false;
static DWORD g_dSelPid = 0; static LONGLONG g_dSelCreate = 0;

static Proc* DSel() { return (g_dSelIdx >= 0 && g_dSelIdx < (int)g_drows.size()) ? g_drows[g_dSelIdx] : nullptr; }

static int NativeArch() {
    static int a = -1;
    if (a < 0) {
        SYSTEM_INFO si; GetNativeSystemInfo(&si);
        a = si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? 2 : si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64 ? 3 : 1;
    }
    return a;
}
static void ResolveUser(Proc* p) {
    static std::unordered_map<std::string, std::wstring> sidCache;
    p->userTried = true;
    if (p->pid == 4) p->user = L"SYSTEM";
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, p->pid);
    if (!h) return;
    BOOL wow = FALSE;
    if (IsWow64Process(h, &wow)) p->arch = wow ? 1 : NativeArch();
    HANDLE tok = nullptr;
    if (OpenProcessToken(h, TOKEN_QUERY, &tok)) {
        DWORD len = 0, allowed = 0, enabled = 0, got = 0;
        if (GetTokenInformation(tok, (TOKEN_INFORMATION_CLASS)23, &allowed, sizeof allowed, &got) && allowed)
            p->uac = GetTokenInformation(tok, (TOKEN_INFORMATION_CLASS)24, &enabled, sizeof enabled, &got) && enabled ? 1 : 2;
        GetTokenInformation(tok, TokenUser, nullptr, 0, &len);
        if (len) {
            std::vector<BYTE> b(len);
            if (GetTokenInformation(tok, TokenUser, b.data(), len, &len)) {
                PSID sid = ((TOKEN_USER*)b.data())->User.Sid;
                std::string key((const char*)sid, GetLengthSid(sid));
                auto it = sidCache.find(key);
                if (it == sidCache.end()) {
                    wchar_t name[128], dom[128]; DWORD nl = 128, dl = 128; SID_NAME_USE use;
                    std::wstring r;
                    if (LookupAccountSidW(nullptr, sid, name, &nl, dom, &dl, &use)) r = name;
                    it = sidCache.emplace(key, r).first;
                }
                p->user = it->second;
            }
        }
        CloseHandle(tok);
    }
    CloseHandle(h);
}

static bool DLess(const Proc* a, const Proc* b) {
    auto cmp = [](double x, double y) { return x < y ? -1 : x > y ? 1 : 0; };
    int c = 0;
    switch (g_dSortCol) {
        case DC_NAME: c = _wcsicmp(a->image.c_str(), b->image.c_str()); break;
        case DC_PID: c = cmp(a->pid, b->pid); break;
        case DC_STATUS: c = (int)a->hung - (int)b->hung; break;
        case DC_USER: c = _wcsicmp(a->user.c_str(), b->user.c_str()); break;
        case DC_CPU: c = cmp(a->cpu, b->cpu); break;
        case DC_CPUTIME: c = cmp((double)a->cpuPrev, (double)b->cpuPrev); break;
        case DC_MEM: c = cmp((double)a->mem, (double)b->mem); break;
        case DC_THREADS: c = cmp(a->threads, b->threads); break;
        case DC_PRIO: c = cmp(a->basePrio, b->basePrio); break;
        case DC_ARCH: c = cmp(a->arch, b->arch); break;
        case DC_UAC: c = cmp(a->uac, b->uac); break;
        case DC_DESC: c = _wcsicmp(a->desc.c_str(), b->desc.c_str()); break;
    }
    if (!g_dSortAsc) c = -c;
    if (c) return c < 0;
    return a->pid < b->pid;
}
static void DetailsBuild() {
    if (g_idleProc.image.empty()) {
        g_idleProc.image = L"System Idle Process"; g_idleProc.name = g_idleProc.image;
        g_idleProc.desc = L"Percentage of time the processor is idle"; g_idleProc.user = L"SYSTEM";
        g_idleProc.userTried = true; g_idleProc.basePrio = 0; g_idleProc.arch = NativeArch();
    }
    g_idleProc.cpu = std::max(0.0, 100.0 - g_cpuTotal);
    g_idleProc.cpuPrev = g_pI;
    g_idleProc.threads = (ULONG)g_nCpu;
    g_drows.clear();
    g_drows.push_back(&g_idleProc);
    for (auto& kv : g_procs) {
        Proc* p = kv.second.get();
        if (!p->userTried) ResolveUser(p);
        g_drows.push_back(p);
    }
    std::sort(g_drows.begin(), g_drows.end(), DLess);
}
static void DetailsApply() {
    g_dInRefresh = true;
    ListView_SetItemCountEx(g_dlist, (int)g_drows.size(), LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    int found = -1;
    if (g_dHasSel) {
        for (int i = 0; i < (int)g_drows.size(); i++)
            if (g_drows[i]->pid == g_dSelPid && g_drows[i]->create == g_dSelCreate) { found = i; break; }
        if (found < 0) g_dHasSel = false;
    }
    if (found != g_dSelIdx) {
        ListView_SetItemState(g_dlist, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        if (found >= 0) ListView_SetItemState(g_dlist, found, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    g_dSelIdx = found;
    g_dInRefresh = false;
    uint64_t hh = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { hh = (hh ^ v) * 1099511628211ull; };
    mix(g_drows.size());
    for (const Proc* p : g_drows) {
        mix(p->pid); mix((uint64_t)(p->cpu + 0.5)); mix(p->cpuPrev / 10000000ull); mix(p->mem >> 10);
        mix(p->threads); mix((uint64_t)p->basePrio); mix(p->hung ? 1 : 0); mix((p->suspended ? 1 : 0) + 2 * p->uac);
        mix(p->user.size() + 31 * p->desc.size() + 977 * (uint64_t)p->arch);
    }
    hh = hh * 31 + (uint64_t)g_dSortCol * 2 + (g_dSortAsc ? 1 : 0);
    static uint64_t last = 0;
    if (hh != last) { last = hh; InvalidateRect(g_dlist, nullptr, FALSE); if (g_dhdr) InvalidateRect(g_dhdr, nullptr, FALSE); }
}
static void DetailsTick() { DetailsBuild(); DetailsApply(); }
static void DetailsEnter() { DetailsTick(); InvalidateRect(g_dlist, nullptr, FALSE); }

static void FmtThousands(ULONGLONG v, wchar_t* o, int n, const wchar_t* suffix) {
    wchar_t t[32]; swprintf(t, 32, L"%llu", v);
    wchar_t r[48]; int len = (int)wcslen(t), k = 0;
    for (int i = 0; i < len; i++) {
        if (i && (len - i) % 3 == 0) r[k++] = L',';
        r[k++] = t[i];
    }
    r[k] = 0;
    swprintf(o, n, L"%ls%ls", r, suffix);
}
static void DCellText(const Proc* p, int col, wchar_t* b, int n) {
    b[0] = 0;
    switch (col) {
        case DC_NAME: lstrcpynW(b, p->image.c_str(), n); break;
        case DC_PID: swprintf(b, n, L"%lu", (unsigned long)p->pid); break;
        case DC_STATUS: lstrcpynW(b, p->hung ? L"Not responding" : p->suspended ? L"Suspended" : L"Running", n); break;
        case DC_USER: lstrcpynW(b, p->user.c_str(), n); break;
        case DC_CPU: swprintf(b, n, L"%02d", (int)(p->cpu + 0.5)); break;
        case DC_CPUTIME: {
            ULONGLONG s = p->cpuPrev / 10000000ull;
            swprintf(b, n, L"%llu:%02llu:%02llu", s / 3600, (s / 60) % 60, s % 60);
            break;
        }
        case DC_MEM: FmtThousands(p->mem / 1024, b, n, L" K"); break;
        case DC_THREADS: swprintf(b, n, L"%lu", (unsigned long)p->threads); break;
        case DC_PRIO:
            switch (p->basePrio) {
                case 24: lstrcpynW(b, L"Realtime", n); break;
                case 13: lstrcpynW(b, L"High", n); break;
                case 10: lstrcpynW(b, L"Above normal", n); break;
                case 8: lstrcpynW(b, L"Normal", n); break;
                case 6: lstrcpynW(b, L"Below normal", n); break;
                case 4: lstrcpynW(b, L"Low", n); break;
                default: lstrcpynW(b, L"N/A", n);
            }
            break;
        case DC_ARCH: lstrcpynW(b, p->arch == 1 ? L"x86" : p->arch == 2 ? L"x64" : p->arch == 3 ? L"ARM64" : L"", n); break;
        case DC_UAC: lstrcpynW(b, p->uac == 1 ? L"Enabled" : p->uac == 2 ? L"Disabled" : L"Not allowed", n); break;
        case DC_DESC: lstrcpynW(b, p->desc.c_str(), n); break;
    }
}

static void DrawDCell(NMLVCUSTOMDRAW* cd) {
    HDC dc = cd->nmcd.hdc;
    int idx = (int)cd->nmcd.dwItemSpec, col = cd->iSubItem;
    if (idx < 0 || idx >= (int)g_drows.size() || col < 0 || col >= DC_N) return;
    RECT hr;
    if (!Header_GetItemRect(g_dhdr, col, &hr)) return;
    POINT o = {0, 0}; MapWindowPoints(g_dhdr, g_dlist, &o, 1);
    RECT ir;
    if (!ListView_GetItemRect(g_dlist, idx, &ir, LVIR_BOUNDS)) return;
    RECT rc = {hr.left + o.x, ir.top, hr.right + o.x, ir.bottom};
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    const Proc* p = g_drows[idx];
    Fill(dc, rc, g_dCurSel ? C_SEL : C_LIST);
    COLORREF fg = g_dCurSel ? RGB(255, 255, 255) : C_TEXT;
    wchar_t buf[200];
    if (col == DC_NAME) {
        int cy = (rc.top + rc.bottom) / 2, x = rc.left + S(8);
        int ic = p->icon >= 0 ? p->icon : g_genericIcon;
        if (g_sysIL) ImageList_DrawEx(g_sysIL, ic, dc, x, cy - g_iconPx / 2, g_iconPx, g_iconPx, CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
        x += g_iconPx + S(6);
        DCellText(p, col, buf, 200);
        RECT tr = {x, rc.top, rc.right - S(4), rc.bottom};
        Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, fg, g_font);
    } else {
        DCellText(p, col, buf, 200);
        RECT tr = rc;
        if (DRight(col)) { tr.right -= S(10); Txt(dc, buf, tr, DT_VCENTER | DT_RIGHT, fg, g_font); }
        else { tr.left += S(8); Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, fg, g_font); }
    }
}
static LRESULT DetailsCustomDraw(NMLVCUSTOMDRAW* cd) {
    switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT:
            g_dCurSel = (ListView_GetItemState(g_dlist, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
            return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: DrawDCell(cd); return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}
struct PlainHdr { const wchar_t* const* names; int n; bool (*right)(int); int* sortCol; bool* sortAsc; int hot; };
static void PaintHeaderPlain(HWND h, HDC dc, const PlainHdr* c) {
    RECT cr; GetClientRect(h, &cr);
    Fill(dc, cr, C_CHROME);
    int n = Header_GetItemCount(h);
    for (int i = 0; i < n && i < c->n; i++) {
        RECT ir; if (!Header_GetItemRect(h, i, &ir) || ir.right <= ir.left) continue;
        if (i == c->hot) Fill(dc, ir, C_HOT);
        RECT dv = {ir.right - 1, ir.top + S(6), ir.right, ir.bottom - S(4)}; Fill(dc, dv, C_LINE);
        if (i == *c->sortCol) {
            int sz = std::max(2, S(3));
            Chevron(dc, (ir.left + ir.right) / 2 - sz, ir.top + S(4), sz, *c->sortAsc ? 2 : 1);
        }
        RECT tr = {ir.left + S(8), cr.bottom - S(22), ir.right - S(10), cr.bottom - S(3)};
        Txt(dc, c->names[i], tr, (c->right(i) ? DT_RIGHT : DT_LEFT) | DT_VCENTER | DT_END_ELLIPSIS, i == c->hot ? C_TEXT : C_DIM, g_font);
    }
    RECT bl = {0, cr.bottom - 1, cr.right, cr.bottom}; Fill(dc, bl, C_LINE);
}
static LRESULT CALLBACK PlainHeaderProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    PlainHdr* c = (PlainHdr*)ref;
    switch (m) {
        case WM_RBUTTONUP: ColumnMenu(h); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
            RECT cr; GetClientRect(h, &cr);
            { MemDC mem(dc, cr); PaintHeaderPlain(h, mem.dc, c); }
            EndPaint(h, &ps);
            return 0;
        }
        case HDM_LAYOUT: {
            LRESULT r = DefSubclassProc(h, m, w, l);
            HDLAYOUT* hl = (HDLAYOUT*)l;
            if (hl && hl->pwpos && hl->prc) { hl->pwpos->cy = g_dhdrH; hl->prc->top = hl->pwpos->y + g_dhdrH; }
            return r;
        }
        case WM_MOUSEMOVE: {
            HDHITTESTINFO hti{}; hti.pt = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            int it = (int)SendMessageW(h, HDM_HITTEST, 0, (LPARAM)&hti);
            if (!(hti.flags & HHT_ONHEADER)) it = -1;
            if (it != c->hot) { c->hot = it; InvalidateRect(h, nullptr, FALSE); }
            TRACKMOUSEEVENT te = {sizeof te, TME_LEAVE, h, 0}; TrackMouseEvent(&te);
            break;
        }
        case WM_MOUSELEAVE: if (c->hot != -1) { c->hot = -1; InvalidateRect(h, nullptr, FALSE); } break;
        case WM_NCDESTROY: RemoveWindowSubclass(h, PlainHeaderProc, id); break;
    }
    return DefSubclassProc(h, m, w, l);
}
static PlainHdr g_dHdrCfg;
static void ApplyDetailsColumns() {
    if (!g_dlist) return;
    for (int i = 0; i < DC_N; i++) if (ListView_GetColumnWidth(g_dlist, i) > 0) ListView_SetColumnWidth(g_dlist, i, S(kDColW[i]));
}
static void CreateDetailsList(HWND parent) {
    g_dlist = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS |
                              LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                              0, 0, 0, 0, parent, nullptr, g_inst, nullptr);
    StyleList(g_dlist);
    for (int i = 0; i < DC_N; i++) {
        LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
        c.pszText = (LPWSTR)kDCols[i]; c.cx = S(kDColW[i]); c.iSubItem = i;
        c.fmt = DRight(i) ? LVCFMT_RIGHT : LVCFMT_LEFT;
        ListView_InsertColumn(g_dlist, i, &c);
    }
    g_dhdr = ListView_GetHeader(g_dlist);
    g_dHdrCfg = {kDCols, DC_N, DRight, &g_dSortCol, &g_dSortAsc, -1};
    SetWindowSubclass(g_dhdr, PlainHeaderProc, 2, (DWORD_PTR)&g_dHdrCfg);
}

static void DOpenLocation() {
    Proc* p = DSel();
    if (!p || p->path.empty()) return;
    std::wstring a = L"/select,\"" + p->path + L"\"";
    ShellExecuteW(g_main, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOW);
}
static void DSearchOnline() {
    Proc* p = DSel();
    if (!p) return;
    SearchOnline(p->image);
}
static void DProperties() {
    Proc* p = DSel();
    if (!p || p->path.empty()) return;
    SHELLEXECUTEINFOW sei{sizeof sei};
    sei.fMask = SEE_MASK_INVOKEIDLIST; sei.hwnd = g_main; sei.lpVerb = L"properties";
    sei.lpFile = p->path.c_str(); sei.nShow = SW_SHOW;
    ShellExecuteExW(&sei);
}
static bool DKill(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (!h) return false;
    bool ok = TerminateProcess(h, 1) != 0;
    CloseHandle(h);
    return ok;
}
static void DEndTask() {
    Proc* p = DSel();
    if (!p || p->pid == 0) return;
    const DWORD pid = p->pid; const LONGLONG created = p->create;
    if (MessageBoxW(g_main, L"WARNING: Terminating a process can cause undesired results including loss of data and system "
                            L"instability. The process will be given no chance to save its state or data before it is terminated. "
                            L"Are you sure you want to terminate the process?",
                    L"Task Manager", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    if (SameProc(pid, created) && !DKill(pid)) MessageBoxW(g_main, L"Unable to terminate process.\n\nAccess is denied.", L"Task Manager", MB_OK | MB_ICONERROR);
}
static void DEndTree() {
    Proc* p = DSel();
    if (!p || p->pid == 0) return;
    const DWORD pid = p->pid; const LONGLONG created = p->create;
    if (MessageBoxW(g_main, L"WARNING: Terminating a process tree can cause undesired results including loss of data and system "
                            L"instability. The processes will be given no chance to save their state or data before they are "
                            L"terminated. Are you sure you want to terminate the process tree?",
                    L"Task Manager", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    if (!SameProc(pid, created)) return;
    std::vector<Proc*> order; order.push_back(g_procs[pid].get());
    for (size_t i = 0; i < order.size(); i++) {
        Proc* cur = order[i];
        for (auto& kv : g_procs) {
            Proc* q = kv.second.get();
            if (q->ppid == cur->pid && q->create > cur->create && std::find(order.begin(), order.end(), q) == order.end()) order.push_back(q);
        }
    }
    bool failed = false;
    for (size_t i = order.size(); i-- > 0;) if (!DKill(order[i]->pid)) failed = true;
    if (failed) MessageBoxW(g_main, L"Some processes could not be terminated.\n\nAccess is denied.", L"Task Manager", MB_OK | MB_ICONERROR);
}
static const DWORD kPrioClass[6] = {REALTIME_PRIORITY_CLASS, HIGH_PRIORITY_CLASS, ABOVE_NORMAL_PRIORITY_CLASS,
                                    NORMAL_PRIORITY_CLASS, BELOW_NORMAL_PRIORITY_CLASS, IDLE_PRIORITY_CLASS};
static const int kPrioBase[6] = {24, 13, 10, 8, 6, 4};
static const wchar_t* kPrioName[6] = {L"Realtime", L"High", L"Above normal", L"Normal", L"Below normal", L"Low"};
static void DSetPriority(int i) {
    Proc* p = DSel();
    if (!p || p->pid == 0) return;
    const DWORD pid = p->pid; const LONGLONG created = p->create;
    if (MessageBoxW(g_main, L"Changing the priority class of this process may cause undesired results including system "
                            L"instability. Are you sure you want to change the priority class?",
                    L"Change priority class", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    if (!SameProc(pid, created)) return;
    HANDLE h = OpenProcess(PROCESS_SET_INFORMATION, FALSE, pid);
    if (!h || !SetPriorityClass(h, kPrioClass[i]))
        MessageBoxW(g_main, L"Unable to change the priority.\n\nAccess is denied.", L"Task Manager", MB_OK | MB_ICONERROR);
    if (h) CloseHandle(h);
}
static void DDump(Proc* p) {
    if (!p || p->pid == 0) return;
    typedef BOOL(WINAPI * DumpFn)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION,
                                  PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);
    HMODULE dbg = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    DumpFn dump = dbg ? (DumpFn)GetProcAddress(dbg, "MiniDumpWriteDump") : nullptr;
    HANDLE hp = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, p->pid);
    bool ok = false;
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    std::wstring path = std::wstring(tmp) + p->image.substr(0, p->image.rfind(L'.')) + L".DMP";
    if (dump && hp) {
        HANDLE hf = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hf != INVALID_HANDLE_VALUE) {
            ok = dump(hp, p->pid, hf, (MINIDUMP_TYPE)(MiniDumpWithFullMemory | MiniDumpWithHandleData | MiniDumpWithUnloadedModules),
                      nullptr, nullptr, nullptr) != 0;
            CloseHandle(hf);
        }
    }
    if (hp) CloseHandle(hp);
    if (dbg) FreeLibrary(dbg);
    if (ok) MessageBoxW(g_main, (L"The dump file was created at:\n\n" + path).c_str(), L"Task Manager", MB_OK | MB_ICONINFORMATION);
    else MessageBoxW(g_main, L"Unable to create the dump file.\n\nAccess is denied, or the process can't be dumped.", L"Task Manager", MB_OK | MB_ICONERROR);
}
static void DetailsCommand(int id) {
    switch (id) {
        case IDM_D_END: DEndTask(); break;
        case IDM_D_TREE: DEndTree(); break;
        case IDM_D_DUMP: DDump(DSel()); break;
        case IDM_D_OPENLOC: DOpenLocation(); break;
        case IDM_D_SEARCH: DSearchOnline(); break;
        case IDM_D_PROPS: DProperties(); break;
        default:
            if (id >= IDM_D_PRI0 && id <= IDM_D_PRI5) DSetPriority(id - IDM_D_PRI0);
    }
}
static void DShowContext(POINT screen) {
    Proc* p = DSel();
    if (!p) return;
    HMENU m = CreatePopupMenu(), pri = CreatePopupMenu();
    bool real = p->pid != 0;
    AppendMenuW(m, MF_STRING | (real ? 0 : MF_GRAYED), IDM_D_END, L"End task");
    AppendMenuW(m, MF_STRING | (real ? 0 : MF_GRAYED), IDM_D_TREE, L"End process tree");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    for (int i = 0; i < 6; i++) AppendMenuW(pri, MF_STRING, IDM_D_PRI0 + i, kPrioName[i]);
    for (int i = 0; i < 6; i++) if (p->basePrio == kPrioBase[i]) CheckMenuRadioItem(pri, IDM_D_PRI0, IDM_D_PRI5, IDM_D_PRI0 + i, MF_BYCOMMAND);
    AppendMenuW(m, MF_POPUP | (real ? 0 : MF_GRAYED), (UINT_PTR)pri, L"Set priority");
    AppendMenuW(m, MF_STRING | (real ? 0 : MF_GRAYED), IDM_X_AFFINITY, L"Set affinity");
    AppendMenuW(m, MF_STRING | (real ? 0 : MF_GRAYED), IDM_X_WAIT, L"Analyze wait chain");
    AppendMenuW(m, MF_STRING | (p->uac == 1 ? MF_CHECKED : 0) | (p->uac ? 0 : MF_GRAYED), IDM_X_UAC, L"UAC virtualization");
    AppendMenuW(m, MF_STRING | (real ? 0 : MF_GRAYED), IDM_D_DUMP, L"Create dump file");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    UINT f = p->path.empty() ? MF_GRAYED : 0;
    AppendMenuW(m, MF_STRING | f, IDM_D_OPENLOC, L"Open file location");
    AppendMenuW(m, MF_STRING, IDM_D_SEARCH, L"Search online");
    AppendMenuW(m, MF_STRING | f, IDM_D_PROPS, L"Properties");
    AppendMenuW(m, MF_STRING | (real ? 0 : MF_GRAYED), IDM_S_FROMDETAILS, L"Go to service(s)");
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd) DoCommand(cmd);
}

static LRESULT OnNotifyDetails(NMHDR* nm) {
    switch (nm->code) {
        case NM_CUSTOMDRAW: return DetailsCustomDraw((NMLVCUSTOMDRAW*)nm);
        case LVN_GETDISPINFOW: {
            NMLVDISPINFOW* di = (NMLVDISPINFOW*)nm;
            if ((di->item.mask & LVIF_TEXT) && di->item.iItem >= 0 && di->item.iItem < (int)g_drows.size())
                DCellText(g_drows[di->item.iItem], di->item.iSubItem, di->item.pszText, di->item.cchTextMax);
            return 0;
        }
        case LVN_ODFINDITEMW: return -1;
        case LVN_COLUMNCLICK: {
            int c = ((NMLISTVIEW*)nm)->iSubItem;
            if (c == g_dSortCol) g_dSortAsc = !g_dSortAsc;
            else { g_dSortCol = c; g_dSortAsc = !(c == DC_CPU || c == DC_CPUTIME || c == DC_MEM || c == DC_THREADS); }
            DetailsTick();
            return 0;
        }
        case LVN_ITEMCHANGED: {
            if (g_dInRefresh) return 0;
            NMLISTVIEW* n = (NMLISTVIEW*)nm;
            if (!(n->uChanged & LVIF_STATE)) return 0;
            if (n->uNewState & LVIS_SELECTED) {
                if (n->iItem >= 0 && n->iItem < (int)g_drows.size()) {
                    g_dSelIdx = n->iItem; g_dHasSel = true;
                    g_dSelPid = g_drows[n->iItem]->pid; g_dSelCreate = g_drows[n->iItem]->create;
                }
            } else if (n->iItem == -1 || n->iItem == g_dSelIdx) { g_dHasSel = false; g_dSelIdx = -1; }
            RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
            return 0;
        }
        case NM_RCLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_dlist, &hti) >= 0 && hti.iItem >= 0) {
                ListView_SetItemState(g_dlist, hti.iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                POINT p; GetCursorPos(&p); DShowContext(p);
            }
            return 0;
        }
        case LVN_KEYDOWN: {
            WORD vk = ((NMLVKEYDOWN*)nm)->wVKey;
            if (vk == VK_DELETE) DEndTask();
            else if (vk == VK_F5) Refresh();
            return 0;
        }
    }
    return 0;
}

static bool EndEnabled() {
    if (g_simple) return FSel() != nullptr;
    if (g_tab == 5) { Proc* p = DSel(); return p && p->pid != 0; }
    return g_selIdx >= 0 && g_selIdx < (int)g_rows.size() && g_rows[g_selIdx].kind != 0;
}
enum { SV_NAME, SV_PID, SV_DESC, SV_STATUS, SV_GROUP, SV_N };
static const wchar_t* kSCols[SV_N] = {L"Name", L"PID", L"Description", L"Status", L"Group"};
static const int kSColW[SV_N] = {240, 70, 380, 110, 200};
static bool SRight(int c) { return c == SV_PID; }

struct Svc { std::wstring name, display, group; DWORD pid = 0, state = 0, controls = 0; };
static std::vector<Svc> g_svcs;
static int g_sSortCol = SV_NAME; static bool g_sSortAsc = true;
static int g_sSelIdx = -1; static bool g_sHasSel = false, g_sInRefresh = false, g_sCurSel = false;
static std::wstring g_sSelName;
static SC_HANDLE g_scm = nullptr;
static std::unordered_map<std::wstring, std::wstring> g_svcGroupCache;
static DWORD g_svcTypeMask = SERVICE_WIN32 | 0x40 | 0x80;
static const UINT WM_SVCERR = WM_APP + 3;

static Svc* SSel() { return (g_sSelIdx >= 0 && g_sSelIdx < (int)g_svcs.size()) ? &g_svcs[g_sSelIdx] : nullptr; }

static std::wstring ServiceGroup(const std::wstring& name) {
    auto it = g_svcGroupCache.find(name);
    if (it != g_svcGroupCache.end()) return it->second;
    std::wstring group, base = name;
    for (int attempt = 0; attempt < 2; attempt++) {
        HKEY k;
        std::wstring path = L"SYSTEM\\CurrentControlSet\\Services\\" + base;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, path.c_str(), 0, KEY_QUERY_VALUE, &k) == ERROR_SUCCESS) {
            wchar_t b[1024]; DWORD sz = sizeof(b) - 2, ty = 0;
            if (RegQueryValueExW(k, L"ImagePath", nullptr, &ty, (BYTE*)b, &sz) == ERROR_SUCCESS && (ty == REG_SZ || ty == REG_EXPAND_SZ)) {
                b[sz / sizeof(wchar_t)] = 0;
                std::wstring orig = b, low = Lower(orig);
                size_t pos = low.find(L" -k ");
                if (pos != std::wstring::npos) {
                    size_t st = pos + 4, en = low.find_first_of(L" \"", st);
                    group = orig.substr(st, en == std::wstring::npos ? std::wstring::npos : en - st);
                }
            }
            RegCloseKey(k);
            break;
        }
        size_t us = base.rfind(L'_');
        if (us == std::wstring::npos) break;
        base = base.substr(0, us);
    }
    g_svcGroupCache[name] = group;
    return group;
}
static const wchar_t* SvcStateText(DWORD s) {
    switch (s) {
        case SERVICE_RUNNING: return L"Running";
        case SERVICE_STOPPED: return L"Stopped";
        case SERVICE_START_PENDING: return L"Starting";
        case SERVICE_STOP_PENDING: return L"Stopping";
        case SERVICE_PAUSED: return L"Paused";
        case SERVICE_PAUSE_PENDING: return L"Pausing";
        case SERVICE_CONTINUE_PENDING: return L"Resuming";
    }
    return L"";
}
static bool SLess(const Svc& a, const Svc& b) {
    int c = 0;
    switch (g_sSortCol) {
        case SV_NAME: c = _wcsicmp(a.name.c_str(), b.name.c_str()); break;
        case SV_PID: c = a.pid < b.pid ? -1 : a.pid > b.pid ? 1 : 0; break;
        case SV_DESC: c = _wcsicmp(a.display.c_str(), b.display.c_str()); break;
        case SV_STATUS: c = _wcsicmp(SvcStateText(a.state), SvcStateText(b.state)); break;
        case SV_GROUP: c = _wcsicmp(a.group.c_str(), b.group.c_str()); break;
    }
    if (!g_sSortAsc) c = -c;
    if (c) return c < 0;
    return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
}
static void ServicesSample() {
    if (!g_scm) g_scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
    if (!g_scm) return;
    static std::vector<BYTE> buf(1 << 16);
    DWORD need = 0, count = 0, resume = 0;
    bool ok = false;
    for (int attempt = 0; attempt < 4 && !ok; attempt++) {
        resume = 0; count = 0; need = 0;
        if (EnumServicesStatusExW(g_scm, SC_ENUM_PROCESS_INFO, g_svcTypeMask, SERVICE_STATE_ALL, buf.data(), (DWORD)buf.size(),
                                  &need, &count, &resume, nullptr)) ok = true;
        else {
            DWORD err = GetLastError();
            if (err == ERROR_MORE_DATA) buf.resize((size_t)need + 8192);
            else if (err == ERROR_INVALID_PARAMETER && g_svcTypeMask != SERVICE_WIN32) g_svcTypeMask = SERVICE_WIN32;
            else return;
        }
    }
    if (!ok) return;
    auto* e = (ENUM_SERVICE_STATUS_PROCESSW*)buf.data();
    g_svcs.clear(); g_svcs.reserve(count);
    for (DWORD i = 0; i < count; i++) {
        DWORD type = e[i].ServiceStatusProcess.dwServiceType;
        if ((type & 0x40) && !(type & 0x80)) continue;
        Svc s;
        s.name = e[i].lpServiceName; s.display = e[i].lpDisplayName ? e[i].lpDisplayName : L"";
        s.state = e[i].ServiceStatusProcess.dwCurrentState; s.pid = e[i].ServiceStatusProcess.dwProcessId;
        s.controls = e[i].ServiceStatusProcess.dwControlsAccepted;
        s.group = ServiceGroup(s.name);
        g_svcs.push_back(std::move(s));
    }
    std::sort(g_svcs.begin(), g_svcs.end(), SLess);
}
static void ServicesApply() {
    g_sInRefresh = true;
    ListView_SetItemCountEx(g_slist, (int)g_svcs.size(), LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    int found = -1;
    if (g_sHasSel) {
        for (int i = 0; i < (int)g_svcs.size(); i++) if (g_svcs[i].name == g_sSelName) { found = i; break; }
        if (found < 0) g_sHasSel = false;
    }
    if (found != g_sSelIdx) {
        ListView_SetItemState(g_slist, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        if (found >= 0) ListView_SetItemState(g_slist, found, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    g_sSelIdx = found;
    g_sInRefresh = false;
    uint64_t hh = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { hh = (hh ^ v) * 1099511628211ull; };
    mix(g_svcs.size());
    for (const Svc& s : g_svcs) { mix(s.pid); mix(s.state); mix(s.name.size() * 131 + s.display.size()); mix(s.name.empty() ? 0 : s.name[0]); }
    hh = hh * 31 + (uint64_t)g_sSortCol * 2 + (g_sSortAsc ? 1 : 0);
    static uint64_t last = 0;
    if (hh != last) { last = hh; InvalidateRect(g_slist, nullptr, FALSE); if (g_shdr) InvalidateRect(g_shdr, nullptr, FALSE); }
}
static void ServicesTick() { ServicesSample(); ServicesApply(); }
static void ServicesEnter() {
    if (!g_svcIcon) {
        wchar_t sd[MAX_PATH]; UINT len = GetSystemDirectoryW(sd, MAX_PATH);
        ExtractIconExW((std::wstring(sd, len) + L"\\filemgmt.dll").c_str(), 0, &g_svcIcon, nullptr, 1);
    }
    ServicesTick();
    InvalidateRect(g_slist, nullptr, FALSE);
}

static void SCellText(const Svc& s, int col, wchar_t* b, int n) {
    b[0] = 0;
    switch (col) {
        case SV_NAME: lstrcpynW(b, s.name.c_str(), n); break;
        case SV_PID: if (s.pid) swprintf(b, n, L"%lu", (unsigned long)s.pid); break;
        case SV_DESC: lstrcpynW(b, s.display.c_str(), n); break;
        case SV_STATUS: lstrcpynW(b, SvcStateText(s.state), n); break;
        case SV_GROUP: lstrcpynW(b, s.group.c_str(), n); break;
    }
}
static void DrawSCell(NMLVCUSTOMDRAW* cd) {
    HDC dc = cd->nmcd.hdc;
    int idx = (int)cd->nmcd.dwItemSpec, col = cd->iSubItem;
    if (idx < 0 || idx >= (int)g_svcs.size() || col < 0 || col >= SV_N) return;
    RECT hr;
    if (!Header_GetItemRect(g_shdr, col, &hr)) return;
    POINT o = {0, 0}; MapWindowPoints(g_shdr, g_slist, &o, 1);
    RECT ir;
    if (!ListView_GetItemRect(g_slist, idx, &ir, LVIR_BOUNDS)) return;
    RECT rc = {hr.left + o.x, ir.top, hr.right + o.x, ir.bottom};
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    const Svc& s = g_svcs[idx];
    Fill(dc, rc, g_sCurSel ? C_SEL : C_LIST);
    COLORREF fg = g_sCurSel ? RGB(255, 255, 255) : (s.state == SERVICE_STOPPED ? C_DIM : C_TEXT);
    wchar_t buf[400];
    SCellText(s, col, buf, 400);
    RECT tr = rc;
    if (col == SV_NAME) {
        int iy = (rc.top + rc.bottom - g_iconPx) / 2;
        if (g_svcIcon) DrawIconEx(dc, rc.left + S(8), iy, g_svcIcon, g_iconPx, g_iconPx, 0, nullptr, DI_NORMAL);
        else if (g_sysIL) ImageList_DrawEx(g_sysIL, g_genericIcon, dc, rc.left + S(8), iy, g_iconPx, g_iconPx, CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
        tr.left += g_iconPx + S(6);
    }
    if (SRight(col)) { tr.right -= S(10); Txt(dc, buf, tr, DT_VCENTER | DT_RIGHT, fg, g_font); }
    else { tr.left += S(8); Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, fg, g_font); }
}
static LRESULT ServicesCustomDraw(NMLVCUSTOMDRAW* cd) {
    switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT:
            g_sCurSel = (ListView_GetItemState(g_slist, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
            return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: DrawSCell(cd); return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}
static PlainHdr g_sHdrCfg;
static void ApplyServicesColumns() {
    if (!g_slist) return;
    for (int i = 0; i < SV_N; i++) if (ListView_GetColumnWidth(g_slist, i) > 0) ListView_SetColumnWidth(g_slist, i, S(kSColW[i]));
}
static void CreateServicesList(HWND parent) {
    g_slist = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS |
                              LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                              0, 0, 0, 0, parent, nullptr, g_inst, nullptr);
    StyleList(g_slist);
    for (int i = 0; i < SV_N; i++) {
        LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
        c.pszText = (LPWSTR)kSCols[i]; c.cx = S(kSColW[i]); c.iSubItem = i;
        c.fmt = SRight(i) ? LVCFMT_RIGHT : LVCFMT_LEFT;
        ListView_InsertColumn(g_slist, i, &c);
    }
    g_shdr = ListView_GetHeader(g_slist);
    g_sHdrCfg = {kSCols, SV_N, SRight, &g_sSortCol, &g_sSortAsc, -1};
    SetWindowSubclass(g_shdr, PlainHeaderProc, 3, (DWORD_PTR)&g_sHdrCfg);
}

struct SvcOp { std::wstring name; int op; };
static void SvcOpThread(SvcOp o) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    SC_HANDLE sv = scm ? OpenServiceW(scm, o.name.c_str(), SERVICE_START | SERVICE_STOP | SERVICE_QUERY_STATUS) : nullptr;
    DWORD code = 0;
    if (!sv) code = GetLastError();
    else {
        if (o.op == 1 || o.op == 2) {
            SERVICE_STATUS st;
            if (!ControlService(sv, SERVICE_CONTROL_STOP, &st)) code = GetLastError();
            if (!code && o.op == 2) {
                for (int i = 0; i < 300; i++) {
                    SERVICE_STATUS_PROCESS ssp; DWORD n = 0;
                    if (!QueryServiceStatusEx(sv, SC_STATUS_PROCESS_INFO, (BYTE*)&ssp, sizeof ssp, &n)) break;
                    if (ssp.dwCurrentState == SERVICE_STOPPED) break;
                    Sleep(100);
                }
            }
        }
        if (!code && (o.op == 0 || o.op == 2)) { if (!StartServiceW(sv, 0, nullptr)) code = GetLastError(); }
    }
    if (sv) CloseServiceHandle(sv);
    if (scm) CloseServiceHandle(scm);
    if (code) {
        wchar_t sys[300] = L"";
        FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code, 0, sys, 300, nullptr);
        std::wstring* msg = new std::wstring(std::wstring(o.op == 1 ? L"Unable to stop the service \"" : o.op == 0 ? L"Unable to start the service \"" : L"Unable to restart the service \"") +
                                             o.name + L"\".\n\n" + sys);
        if (!g_main || !PostMessageW(g_main, WM_SVCERR, (WPARAM)msg, 0)) delete msg;
    }
}
static void OpenServicesMsc() { ShellExecuteW(g_main, L"open", L"services.msc", nullptr, nullptr, SW_SHOW); }
static void SvcGoToDetails() {
    Svc* s = SSel();
    if (!s || !s->pid) return;
    auto it = g_procs.find(s->pid);
    if (it == g_procs.end()) return;
    g_dHasSel = true; g_dSelPid = s->pid; g_dSelCreate = it->second->create;
    SetTab(5);
    if (g_dSelIdx >= 0) ListView_EnsureVisible(g_dlist, g_dSelIdx, FALSE);
}
static void SvcFromDetails() {
    Proc* p = DSel();
    if (!p || !p->pid) return;
    DWORD pid = p->pid;
    ServicesSample();
    g_sHasSel = false;
    for (const Svc& sv : g_svcs) if (sv.pid == pid) { g_sHasSel = true; g_sSelName = sv.name; break; }
    g_sSelIdx = -1;
    ListView_SetItemState(g_slist, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
    SetTab(6);
    if (g_sSelIdx >= 0) ListView_EnsureVisible(g_slist, g_sSelIdx, FALSE);
}
static void ServicesCommand(int id) {
    Svc* s = SSel();
    switch (id) {
        case IDM_S_START: if (s) std::thread(SvcOpThread, SvcOp{s->name, 0}).detach(); break;
        case IDM_S_STOP: if (s) std::thread(SvcOpThread, SvcOp{s->name, 1}).detach(); break;
        case IDM_S_RESTART: if (s) std::thread(SvcOpThread, SvcOp{s->name, 2}).detach(); break;
        case IDM_S_OPEN: OpenServicesMsc(); break;
        case IDM_S_SEARCH:
            if (s) {
                SearchOnline(s->display.empty() ? s->name : s->display);
            }
            break;
        case IDM_S_GOTO: SvcGoToDetails(); break;
        case IDM_S_FROMDETAILS: SvcFromDetails(); break;
    }
}
static void SShowContext(POINT screen) {
    Svc* s = SSel();
    if (!s) return;
    bool running = s->state == SERVICE_RUNNING || s->state == SERVICE_PAUSED;
    bool canStop = running && (s->controls & SERVICE_ACCEPT_STOP);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | (s->state == SERVICE_STOPPED ? 0 : MF_GRAYED), IDM_S_START, L"Start");
    AppendMenuW(m, MF_STRING | (canStop ? 0 : MF_GRAYED), IDM_S_STOP, L"Stop");
    AppendMenuW(m, MF_STRING | (canStop ? 0 : MF_GRAYED), IDM_S_RESTART, L"Restart");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, IDM_S_OPEN, L"Open Services");
    AppendMenuW(m, MF_STRING, IDM_S_SEARCH, L"Search online");
    AppendMenuW(m, MF_STRING | (s->pid ? 0 : MF_GRAYED), IDM_S_GOTO, L"Go to details");
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd) DoCommand(cmd);
}
static LRESULT OnNotifyServices(NMHDR* nm) {
    switch (nm->code) {
        case NM_CUSTOMDRAW: return ServicesCustomDraw((NMLVCUSTOMDRAW*)nm);
        case LVN_GETDISPINFOW: {
            NMLVDISPINFOW* di = (NMLVDISPINFOW*)nm;
            if ((di->item.mask & LVIF_TEXT) && di->item.iItem >= 0 && di->item.iItem < (int)g_svcs.size())
                SCellText(g_svcs[di->item.iItem], di->item.iSubItem, di->item.pszText, di->item.cchTextMax);
            return 0;
        }
        case LVN_ODFINDITEMW: return -1;
        case LVN_COLUMNCLICK: {
            int c = ((NMLISTVIEW*)nm)->iSubItem;
            if (c == g_sSortCol) g_sSortAsc = !g_sSortAsc; else { g_sSortCol = c; g_sSortAsc = true; }
            std::sort(g_svcs.begin(), g_svcs.end(), SLess);
            ServicesApply();
            return 0;
        }
        case LVN_ITEMCHANGED: {
            if (g_sInRefresh) return 0;
            NMLISTVIEW* n = (NMLISTVIEW*)nm;
            if (!(n->uChanged & LVIF_STATE)) return 0;
            if (n->uNewState & LVIS_SELECTED) {
                if (n->iItem >= 0 && n->iItem < (int)g_svcs.size()) { g_sSelIdx = n->iItem; g_sHasSel = true; g_sSelName = g_svcs[n->iItem].name; }
            } else if (n->iItem == -1 || n->iItem == g_sSelIdx) { g_sHasSel = false; g_sSelIdx = -1; }
            return 0;
        }
        case NM_RCLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_slist, &hti) >= 0 && hti.iItem >= 0) {
                ListView_SetItemState(g_slist, hti.iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                POINT p; GetCursorPos(&p); SShowContext(p);
            }
            return 0;
        }
        case LVN_KEYDOWN:
            if (((NMLVKEYDOWN*)nm)->wVKey == VK_F5) Refresh();
            return 0;
    }
    return 0;
}

enum { ST_NAME, ST_PUB, ST_STATUS, ST_IMPACT, ST_N };
static const wchar_t* kBCols[ST_N] = {L"Name", L"Publisher", L"Status", L"Startup impact"};
static const int kBColW[ST_N] = {300, 260, 100, 140};
static bool BRight(int) { return false; }

struct Startup { std::wstring name, publisher, path, value; int src = 0, icon = -1, impact = 0; bool enabled = true; };
static std::vector<Startup> g_start;
static int g_bSortCol = ST_NAME; static bool g_bSortAsc = true;
static int g_bSelIdx = -1; static bool g_bInRefresh = false, g_bCurSel = false;
static DWORD g_biosMs = 0;

static Startup* BSel() { return (g_bSelIdx >= 0 && g_bSelIdx < (int)g_start.size()) ? &g_start[g_bSelIdx] : nullptr; }

static std::wstring ExpandEnv(const std::wstring& s) {
    wchar_t b[2048];
    DWORD n = ExpandEnvironmentStringsW(s.c_str(), b, 2048);
    return (n && n <= 2048) ? std::wstring(b) : s;
}
static std::wstring TargetFromCommand(const std::wstring& raw) {
    std::wstring c = Trim(ExpandEnv(raw)), t;
    if (c.empty()) return c;
    if (c[0] == L'"') {
        size_t e = c.find(L'"', 1);
        t = c.substr(1, e == std::wstring::npos ? std::wstring::npos : e - 1);
    } else {
        size_t p = Lower(c).find(L".exe");
        t = p != std::wstring::npos ? c.substr(0, p + 4) : c.substr(0, c.find(L' '));
    }
    if (t.find(L'\\') == std::wstring::npos) {
        wchar_t f[MAX_PATH];
        if (SearchPathW(nullptr, t.c_str(), L".exe", MAX_PATH, f, nullptr)) t = f;
    }
    return t;
}
static std::wstring VerString(const std::wstring& path, const wchar_t* key) {
    DWORD dummy = 0, sz = GetFileVersionInfoSizeExW(FILE_VER_GET_LOCALISED, path.c_str(), &dummy);
    if (!sz) return L"";
    std::vector<BYTE> buf(sz);
    if (!GetFileVersionInfoExW(FILE_VER_GET_LOCALISED, path.c_str(), 0, sz, buf.data())) return L"";
    struct LT { WORD lang, cp; } *tr = nullptr; UINT n = 0;
    if (!VerQueryValueW(buf.data(), L"\\VarFileInfo\\Translation", (LPVOID*)&tr, &n) || n < sizeof(LT)) return L"";
    wchar_t sub[96]; swprintf(sub, 96, L"\\StringFileInfo\\%04x%04x\\%ls", tr[0].lang, tr[0].cp, key);
    wchar_t* v = nullptr; UINT vl = 0;
    if (VerQueryValueW(buf.data(), sub, (LPVOID*)&v, &vl) && vl > 1) return Trim(v);
    return L"";
}

static HKEY ApprovedRoot(int src) { return (src == 0 || src == 3) ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE; }
static std::wstring ApprovedKey(int src) {
    return std::wstring(L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\") +
           (src == 2 ? L"Run32" : src >= 3 ? L"StartupFolder" : L"Run");
}
static bool StartupIsEnabled(int src, const std::wstring& value) {
    HKEY k; bool en = true;
    if (RegOpenKeyExW(ApprovedRoot(src), ApprovedKey(src).c_str(), 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &k) == ERROR_SUCCESS) {
        BYTE b[32]; DWORD sz = sizeof b, ty = 0;
        if (RegQueryValueExW(k, value.c_str(), nullptr, &ty, b, &sz) == ERROR_SUCCESS && ty == REG_BINARY && sz >= 1) en = (b[0] & 1) == 0;
        RegCloseKey(k);
    }
    return en;
}
static bool StartupSetEnabled(int src, const std::wstring& value, bool enable) {
    if (src == 5) { DWORD st = enable ? 2 : 1; return RegSetKeyValueW(HKEY_CURRENT_USER, value.c_str(), L"State", REG_DWORD, &st, sizeof st) == ERROR_SUCCESS; }
    HKEY k;
    if (RegCreateKeyExW(ApprovedRoot(src), ApprovedKey(src).c_str(), 0, nullptr, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &k, nullptr) != ERROR_SUCCESS)
        return false;
    BYTE v[12] = {0};
    v[0] = enable ? 2 : 3;
    if (!enable) { FILETIME ft; GetSystemTimeAsFileTime(&ft); memcpy(v + 4, &ft, 8); }
    bool ok = RegSetValueExW(k, value.c_str(), 0, REG_BINARY, v, sizeof v) == ERROR_SUCCESS;
    RegCloseKey(k);
    return ok;
}

static void LoadImpact(std::unordered_map<std::wstring, int>& m) {
    std::wstring sid;
    HANDLE tok = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
        BYTE b[256]; DWORD len = 0;
        if (GetTokenInformation(tok, TokenUser, b, sizeof b, &len)) {
            LPWSTR s = nullptr;
            if (ConvertSidToStringSidW(((TOKEN_USER*)b)->User.Sid, &s)) { sid = s; LocalFree(s); }
        }
        CloseHandle(tok);
    }
    if (sid.empty()) return;
    std::wstring dir, newest; FILETIME best = {0, 0};
    for (const wchar_t* sys : {L"sysnative", L"system32"}) {
        std::wstring d = g_sysDir + sys + L"\\wdi\\LogFiles\\StartupInfo\\";
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((d + sid + L"_StartupInfo*.xml").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (CompareFileTime(&fd.ftLastWriteTime, &best) > 0) { best = fd.ftLastWriteTime; newest = fd.cFileName; dir = d; }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
        break;
    }
    if (newest.empty()) return;
    HANDLE f = CreateFileW((dir + newest).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD size = GetFileSize(f, nullptr), got = 0;
    std::vector<BYTE> raw;
    if (size != INVALID_FILE_SIZE && size > 2 && size < (8u << 20)) { raw.resize(size); if (!ReadFile(f, raw.data(), size, &got, nullptr)) got = 0; }
    CloseHandle(f);
    if (got < 2) return;
    std::wstring x;
    if (raw[0] == 0xFF && raw[1] == 0xFE) x.assign((const wchar_t*)(raw.data() + 2), (got - 2) / 2);
    else {
        int n = MultiByteToWideChar(CP_UTF8, 0, (const char*)raw.data(), (int)got, nullptr, 0);
        x.resize(n > 0 ? n : 0);
        if (n > 0) MultiByteToWideChar(CP_UTF8, 0, (const char*)raw.data(), (int)got, &x[0], n);
    }
    auto value = [&](const wchar_t* tag, size_t from, size_t to) -> unsigned long long {
        size_t p = x.find(tag, from);
        if (p == std::wstring::npos || p >= to) return 0;
        p = x.find(L'>', p);
        return p == std::wstring::npos ? 0 : wcstoull(x.c_str() + p + 1, nullptr, 10);
    };
    const std::wstring open = L"<Process Name=\"";
    for (size_t p = x.find(open); p != std::wstring::npos; p = x.find(open, p + 1)) {
        size_t a = p + open.size(), q = x.find(L'"', a), end = x.find(L"</Process>", a);
        if (q == std::wstring::npos) break;
        unsigned long long disk = value(L"<DiskUsage", a, end), cpu = value(L"<CpuUsage", a, end);
        int impact = (cpu > 1000000 || disk > 3 * 1048576) ? 4 : (cpu >= 300000 || disk >= 300 * 1024) ? 3 : 2;
        int& slot = m[Lower(x.substr(a, q - a))];
        slot = std::max(slot, impact);
    }
}

static void AddStartup(int src, const std::wstring& value, const std::wstring& path, const std::wstring& fallbackName) {
    Startup s;
    s.src = src; s.value = value; s.path = path;
    s.name = VerString(path, L"FileDescription");
    if (s.name.empty()) s.name = fallbackName;
    s.publisher = VerString(path, L"CompanyName");
    s.enabled = StartupIsEnabled(src, value);
    SHFILEINFOW sfi{};
    if (!path.empty() && SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof sfi, SHGFI_SYSICONINDEX | SHGFI_SMALLICON)) s.icon = sfi.iIcon;
    g_start.push_back(std::move(s));
}
static void EnumRunKey(int src, HKEY root, REGSAM view) {
    HKEY k;
    if (RegOpenKeyExW(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_QUERY_VALUE | view, &k) != ERROR_SUCCESS) return;
    for (DWORD i = 0;; i++) {
        wchar_t name[512]; DWORD nl = 512, ty = 0;
        wchar_t data[2050]; DWORD dl = sizeof(data) - 4;
        LONG r = RegEnumValueW(k, i, name, &nl, nullptr, &ty, (BYTE*)data, &dl);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r == ERROR_MORE_DATA) continue;
        if (r != ERROR_SUCCESS) break;
        if ((ty != REG_SZ && ty != REG_EXPAND_SZ) || !name[0]) continue;
        data[dl / sizeof(wchar_t)] = 0;
        AddStartup(src, name, TargetFromCommand(data), name);
    }
    RegCloseKey(k);
}
static std::wstring ResolveShortcut(const std::wstring& lnk) {
    std::wstring r;
    IShellLinkW* sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl))) return r;
    IPersistFile* pf = nullptr;
    if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
        wchar_t t[MAX_PATH] = L"";
        if (SUCCEEDED(pf->Load(lnk.c_str(), STGM_READ)) && SUCCEEDED(sl->GetPath(t, MAX_PATH, nullptr, 0))) r = t;
        pf->Release();
    }
    sl->Release();
    return r;
}
static const wchar_t* kAppModel = L"Software\\Classes\\Local Settings\\Software\\Microsoft\\Windows\\CurrentVersion\\AppModel\\";
static std::vector<std::wstring> SubKeys(const std::wstring& path) {
    std::vector<std::wstring> v; HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, KEY_ENUMERATE_SUB_KEYS, &k) != ERROR_SUCCESS) return v;
    for (DWORD i = 0;; i++) {
        wchar_t n[256]; DWORD len = 256;
        if (RegEnumKeyExW(k, i, n, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        v.push_back(n);
    }
    RegCloseKey(k);
    return v;
}
static std::wstring PackageString(const std::wstring& key, const wchar_t* name) {
    wchar_t b[1024] = L""; DWORD sz = sizeof b;
    if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), name, RRF_RT_REG_SZ, nullptr, b, &sz) != ERROR_SUCCESS) return L"";
    wchar_t r[512] = L"";
    if (b[0] == L'@') return SUCCEEDED(SHLoadIndirectString(b, r, 512, nullptr)) ? r : L"";
    return wcsncmp(b, L"ms-resource:", 12) ? b : L"";
}
static void EnumStoreStartup() {
    std::wstring data = std::wstring(kAppModel) + L"SystemAppData", repo = std::wstring(kAppModel) + L"Repository\\Packages";
    std::vector<std::wstring> packages = SubKeys(repo);
    for (const std::wstring& family : SubKeys(data)) {
        for (const std::wstring& task : SubKeys(data + L"\\" + family)) {
            std::wstring key = data + L"\\" + family + L"\\" + task;
            DWORD state = 0, sz = sizeof state;
            if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), L"State", RRF_RT_REG_DWORD, nullptr, &state, &sz) != ERROR_SUCCESS) continue;
            Startup s; s.src = 5; s.value = key; s.enabled = state == 2 || state == 4;
            size_t us = family.rfind(L'_');
            std::wstring base = family.substr(0, us), id = us == std::wstring::npos ? L"" : family.substr(us + 1);
            for (const std::wstring& full : packages) {
                if (full.rfind(base + L"_", 0) != 0 || full.size() < id.size() || full.compare(full.size() - id.size(), id.size(), id)) continue;
                s.name = PackageString(repo + L"\\" + full, L"DisplayName");
                s.publisher = PackageString(repo + L"\\" + full, L"PublisherDisplayName");
                if (!s.name.empty()) break;
            }
            if (s.name.empty()) s.name = base;
            g_start.push_back(std::move(s));
        }
    }
}
static void EnumStartupFolder(int src, int csidl) {
    wchar_t dir[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, csidl, nullptr, 0, dir))) return;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((std::wstring(dir) + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !_wcsicmp(fd.cFileName, L"desktop.ini")) continue;
        std::wstring file = fd.cFileName, full = std::wstring(dir) + L"\\" + file, target = full;
        size_t dot = file.rfind(L'.');
        if (dot != std::wstring::npos && !_wcsicmp(file.c_str() + dot, L".lnk")) {
            std::wstring t = ResolveShortcut(full);
            if (!t.empty()) target = t;
        }
        AddStartup(src, file, target, file.substr(0, dot));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static const wchar_t* ImpactText(const Startup& s) {
    if (!s.enabled) return L"None";
    return s.impact == 4 ? L"High" : s.impact == 3 ? L"Medium" : s.impact == 2 ? L"Low" : L"Not measured";
}
static bool BLess(const Startup& a, const Startup& b) {
    int c = 0;
    switch (g_bSortCol) {
        case ST_NAME: c = _wcsicmp(a.name.c_str(), b.name.c_str()); break;
        case ST_PUB: c = _wcsicmp(a.publisher.c_str(), b.publisher.c_str()); break;
        case ST_STATUS: c = (int)b.enabled - (int)a.enabled; break;
        case ST_IMPACT: c = (a.enabled ? a.impact : -1) - (b.enabled ? b.impact : -1); break;
    }
    if (!g_bSortAsc) c = -c;
    if (c) return c < 0;
    return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
}
static void StartupApply(int src, const std::wstring& value) {
    std::sort(g_start.begin(), g_start.end(), BLess);
    g_bInRefresh = true;
    ListView_SetItemState(g_blist, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_SetItemCountEx(g_blist, (int)g_start.size(), LVSICF_NOSCROLL);
    g_bSelIdx = -1;
    for (int i = 0; i < (int)g_start.size(); i++)
        if (g_start[i].src == src && g_start[i].value == value) { g_bSelIdx = i; break; }
    if (g_bSelIdx >= 0) ListView_SetItemState(g_blist, g_bSelIdx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    g_bInRefresh = false;
    InvalidateRect(g_blist, nullptr, FALSE);
    if (g_bhdr) InvalidateRect(g_bhdr, nullptr, FALSE);
    InvalidateRect(g_main, nullptr, FALSE);
}
static void StartupEnter() {
    int src = -1; std::wstring value;
    if (Startup* s = BSel()) { src = s->src; value = s->value; }
    g_start.clear();
    EnumRunKey(0, HKEY_CURRENT_USER, KEY_WOW64_64KEY);
    EnumRunKey(1, HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY);
    if (NativeArch() != 1) EnumRunKey(2, HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY);
    EnumStartupFolder(3, CSIDL_STARTUP);
    EnumStartupFolder(4, CSIDL_COMMON_STARTUP);
    EnumStoreStartup();
    std::unordered_map<std::wstring, int> impact;
    LoadImpact(impact);
    for (auto& s : g_start) { auto it = impact.find(Lower(s.path)); if (it != impact.end()) s.impact = it->second; }
    DWORD v = 0, sz = sizeof v;
    g_biosMs = RegGetValueW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Power", L"FwPOSTTime",
                            RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS ? v : 0;
    StartupApply(src, value);
}

static void BCellText(const Startup& s, int col, wchar_t* b, int n) {
    b[0] = 0;
    switch (col) {
        case ST_NAME: lstrcpynW(b, s.name.c_str(), n); break;
        case ST_PUB: lstrcpynW(b, s.publisher.c_str(), n); break;
        case ST_STATUS: lstrcpynW(b, s.enabled ? L"Enabled" : L"Disabled", n); break;
        case ST_IMPACT: lstrcpynW(b, ImpactText(s), n); break;
    }
}
static void DrawBCell(NMLVCUSTOMDRAW* cd) {
    HDC dc = cd->nmcd.hdc;
    int idx = (int)cd->nmcd.dwItemSpec, col = cd->iSubItem;
    if (idx < 0 || idx >= (int)g_start.size() || col < 0 || col >= ST_N) return;
    RECT hr;
    if (!Header_GetItemRect(g_bhdr, col, &hr)) return;
    POINT o = {0, 0}; MapWindowPoints(g_bhdr, g_blist, &o, 1);
    RECT ir;
    if (!ListView_GetItemRect(g_blist, idx, &ir, LVIR_BOUNDS)) return;
    RECT rc = {hr.left + o.x, ir.top, hr.right + o.x, ir.bottom};
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    const Startup& s = g_start[idx];
    Fill(dc, rc, g_bCurSel ? C_SEL : C_LIST);
    COLORREF fg = g_bCurSel ? RGB(255, 255, 255) : C_TEXT;
    wchar_t buf[400];
    BCellText(s, col, buf, 400);
    RECT tr = rc; tr.left += S(8);
    if (col == ST_NAME) {
        int cy = (rc.top + rc.bottom) / 2;
        if (g_sysIL) ImageList_DrawEx(g_sysIL, s.icon >= 0 ? s.icon : g_genericIcon, dc, tr.left, cy - g_iconPx / 2, g_iconPx, g_iconPx,
                                      CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
        tr.left += g_iconPx + S(6);
    }
    Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, fg, g_font);
}
static LRESULT StartupCustomDraw(NMLVCUSTOMDRAW* cd) {
    switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT:
            g_bCurSel = (ListView_GetItemState(g_blist, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
            return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: DrawBCell(cd); return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}
static PlainHdr g_bHdrCfg;
static void ApplyStartupColumns() {
    if (!g_blist) return;
    for (int i = 0; i < ST_N; i++) if (ListView_GetColumnWidth(g_blist, i) > 0) ListView_SetColumnWidth(g_blist, i, S(kBColW[i]));
}
static void CreateStartupList(HWND parent) {
    g_blist = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS |
                              LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                              0, 0, 0, 0, parent, nullptr, g_inst, nullptr);
    StyleList(g_blist);
    for (int i = 0; i < ST_N; i++) {
        LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
        c.pszText = (LPWSTR)kBCols[i]; c.cx = S(kBColW[i]); c.iSubItem = i; c.fmt = LVCFMT_LEFT;
        ListView_InsertColumn(g_blist, i, &c);
    }
    g_bhdr = ListView_GetHeader(g_blist);
    g_bHdrCfg = {kBCols, ST_N, BRight, &g_bSortCol, &g_bSortAsc, -1};
    SetWindowSubclass(g_bhdr, PlainHeaderProc, 4, (DWORD_PTR)&g_bHdrCfg);
}

static void StartupToggle() {
    Startup* s = BSel();
    if (!s) return;
    int src = s->src; std::wstring value = s->value;
    bool enable = !s->enabled;
    if (StartupSetEnabled(src, value, enable)) { s->enabled = enable; StartupApply(src, value); }
    else MessageBoxW(g_main, L"Unable to change this startup item.\n\nAccess is denied. Items that apply to all users need "
                             L"administrator rights.", L"Task Manager", MB_OK | MB_ICONERROR);
}
static void StartupCommand(int id) {
    Startup* s = BSel();
    if (!s) return;
    if (id == IDM_B_TOGGLE) StartupToggle();
    else if (id == IDM_B_OPENLOC && !s->path.empty()) {
        std::wstring a = L"/select,\"" + s->path + L"\"";
        ShellExecuteW(g_main, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOW);
    } else if (id == IDM_B_SEARCH) {
        SearchOnline(s->name);
    } else if (id == IDM_B_PROPS && !s->path.empty()) {
        SHELLEXECUTEINFOW sei{sizeof sei};
        sei.fMask = SEE_MASK_INVOKEIDLIST; sei.hwnd = g_main; sei.lpVerb = L"properties";
        sei.lpFile = s->path.c_str(); sei.nShow = SW_SHOW;
        ShellExecuteExW(&sei);
    }
}
static void BShowContext(POINT screen) {
    Startup* s = BSel();
    if (!s) return;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, IDM_B_TOGGLE, s->enabled ? L"Disable" : L"Enable");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    UINT f = s->path.empty() ? MF_GRAYED : 0;
    AppendMenuW(m, MF_STRING | f, IDM_B_OPENLOC, L"Open file location");
    AppendMenuW(m, MF_STRING, IDM_B_SEARCH, L"Search online");
    AppendMenuW(m, MF_STRING | f, IDM_B_PROPS, L"Properties");
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd) DoCommand(cmd);
}
static LRESULT OnNotifyStartup(NMHDR* nm) {
    switch (nm->code) {
        case NM_CUSTOMDRAW: return StartupCustomDraw((NMLVCUSTOMDRAW*)nm);
        case LVN_GETDISPINFOW: {
            NMLVDISPINFOW* di = (NMLVDISPINFOW*)nm;
            if ((di->item.mask & LVIF_TEXT) && di->item.iItem >= 0 && di->item.iItem < (int)g_start.size())
                BCellText(g_start[di->item.iItem], di->item.iSubItem, di->item.pszText, di->item.cchTextMax);
            return 0;
        }
        case LVN_ODFINDITEMW: return -1;
        case LVN_COLUMNCLICK: {
            int c = ((NMLISTVIEW*)nm)->iSubItem;
            if (c == g_bSortCol) g_bSortAsc = !g_bSortAsc; else { g_bSortCol = c; g_bSortAsc = c != ST_IMPACT; }
            int src = -1; std::wstring value;
            if (Startup* s = BSel()) { src = s->src; value = s->value; }
            StartupApply(src, value);
            return 0;
        }
        case LVN_ITEMCHANGED: {
            if (g_bInRefresh) return 0;
            NMLISTVIEW* n = (NMLISTVIEW*)nm;
            if (!(n->uChanged & LVIF_STATE)) return 0;
            if (n->uNewState & LVIS_SELECTED) g_bSelIdx = n->iItem;
            else if (n->iItem == -1 || n->iItem == g_bSelIdx) g_bSelIdx = -1;
            RECT b = BotRect(); InvalidateRect(g_main, &b, FALSE);
            return 0;
        }
        case NM_RCLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_blist, &hti) >= 0 && hti.iItem >= 0) {
                ListView_SetItemState(g_blist, hti.iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                POINT p; GetCursorPos(&p); BShowContext(p);
            }
            return 0;
        }
        case LVN_KEYDOWN:
            if (((NMLVKEYDOWN*)nm)->wVKey == VK_F5) StartupEnter();
            return 0;
    }
    return 0;
}

enum { AH_NAME, AH_CPU, AH_NET, AH_METERED, AH_N };
static const wchar_t* kACols[AH_N] = {L"Name", L"CPU time", L"Network", L"Metered network"};
static const int kAColW[AH_N] = {340, 130, 130, 170};
static bool ARight(int c) { return c != AH_NAME; }

static std::vector<std::pair<std::wstring, AppUse*>> g_arows;
static int g_aSortCol = AH_CPU; static bool g_aSortAsc = false;
static int g_aSelIdx = -1; static bool g_aInRefresh = false, g_aCurSel = false;
static std::wstring g_aSelKey;

static AppUse* ASel() { return (g_aSelIdx >= 0 && g_aSelIdx < (int)g_arows.size()) ? g_arows[g_aSelIdx].second : nullptr; }

static void HistoryApply() {
    g_arows.clear();
    for (auto& kv : g_appUse) g_arows.push_back({kv.first, &kv.second});
    std::sort(g_arows.begin(), g_arows.end(), [](const std::pair<std::wstring, AppUse*>& x, const std::pair<std::wstring, AppUse*>& y) {
        const AppUse &a = *x.second, &b = *y.second;
        auto cmp = [](ULONGLONG p, ULONGLONG q) { return p < q ? -1 : p > q ? 1 : 0; };
        int c = 0;
        switch (g_aSortCol) {
            case AH_NAME: c = _wcsicmp(a.name.c_str(), b.name.c_str()); break;
            case AH_CPU: c = cmp(a.cpu / 10000000ull, b.cpu / 10000000ull); break;
            case AH_NET: c = cmp(a.net, b.net); break;
            case AH_METERED: c = cmp(a.metered, b.metered); break;
        }
        if (!g_aSortAsc) c = -c;
        if (c) return c < 0;
        int n = _wcsicmp(a.name.c_str(), b.name.c_str());
        return n ? n < 0 : x.first < y.first;
    });
    g_aInRefresh = true;
    ListView_SetItemCountEx(g_alist, (int)g_arows.size(), LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    int found = -1;
    if (!g_aSelKey.empty()) for (int i = 0; i < (int)g_arows.size(); i++) if (g_arows[i].first == g_aSelKey) { found = i; break; }
    if (found != g_aSelIdx) {
        ListView_SetItemState(g_alist, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        if (found >= 0) ListView_SetItemState(g_alist, found, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    g_aSelIdx = found;
    g_aInRefresh = false;
    InvalidateRect(g_alist, nullptr, FALSE);
    if (g_ahdr) InvalidateRect(g_ahdr, nullptr, FALSE);
}
static void HistoryEnter() { HistoryApply(); InvalidateRect(g_main, nullptr, FALSE); }

static void ACellText(const AppUse& u, int col, wchar_t* b, int n) {
    b[0] = 0;
    switch (col) {
        case AH_NAME: lstrcpynW(b, u.name.c_str(), n); break;
        case AH_CPU: { ULONGLONG t = u.cpu / 10000000ull; swprintf(b, n, L"%llu:%02llu:%02llu", t / 3600, (t / 60) % 60, t % 60); break; }
        case AH_NET: swprintf(b, n, L"%.1f MB", (double)u.net / 1048576.0); break;
        case AH_METERED: swprintf(b, n, L"%.1f MB", (double)u.metered / 1048576.0); break;
    }
}
static void DrawACell(NMLVCUSTOMDRAW* cd) {
    HDC dc = cd->nmcd.hdc;
    int idx = (int)cd->nmcd.dwItemSpec, col = cd->iSubItem;
    if (idx < 0 || idx >= (int)g_arows.size() || col < 0 || col >= AH_N) return;
    RECT hr;
    if (!Header_GetItemRect(g_ahdr, col, &hr)) return;
    POINT o = {0, 0}; MapWindowPoints(g_ahdr, g_alist, &o, 1);
    RECT ir;
    if (!ListView_GetItemRect(g_alist, idx, &ir, LVIR_BOUNDS)) return;
    RECT rc = {hr.left + o.x, ir.top, hr.right + o.x, ir.bottom};
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    AppUse& u = *g_arows[idx].second;
    Fill(dc, rc, g_aCurSel ? C_SEL : C_LIST);
    COLORREF fg = g_aCurSel ? RGB(255, 255, 255) : C_TEXT;
    wchar_t buf[300];
    ACellText(u, col, buf, 300);
    RECT tr = rc;
    if (ARight(col)) { tr.right -= S(10); Txt(dc, buf, tr, DT_VCENTER | DT_RIGHT, fg, g_font); return; }
    tr.left += S(8);
    if (u.icon == -2) {
        SHFILEINFOW sfi{};
        u.icon = (!u.path.empty() && SHGetFileInfoW(u.path.c_str(), 0, &sfi, sizeof sfi, SHGFI_SYSICONINDEX | SHGFI_SMALLICON)) ? sfi.iIcon : -1;
    }
    int cy = (rc.top + rc.bottom) / 2;
    if (g_sysIL) ImageList_DrawEx(g_sysIL, u.icon >= 0 ? u.icon : g_genericIcon, dc, tr.left, cy - g_iconPx / 2, g_iconPx, g_iconPx,
                                  CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
    tr.left += g_iconPx + S(6);
    Txt(dc, buf, tr, DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS, fg, g_font);
}
static LRESULT HistoryCustomDraw(NMLVCUSTOMDRAW* cd) {
    switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT:
            g_aCurSel = (ListView_GetItemState(g_alist, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
            return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: DrawACell(cd); return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}
static PlainHdr g_aHdrCfg;
static void ApplyHistoryColumns() {
    if (!g_alist) return;
    for (int i = 0; i < AH_N; i++) if (ListView_GetColumnWidth(g_alist, i) > 0) ListView_SetColumnWidth(g_alist, i, S(kAColW[i]));
}
static void CreateHistoryList(HWND parent) {
    g_alist = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_TABSTOP | WS_CLIPSIBLINGS |
                              LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                              0, 0, 0, 0, parent, nullptr, g_inst, nullptr);
    StyleList(g_alist);
    for (int i = 0; i < AH_N; i++) {
        LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
        c.pszText = (LPWSTR)kACols[i]; c.cx = S(kAColW[i]); c.iSubItem = i; c.fmt = ARight(i) ? LVCFMT_RIGHT : LVCFMT_LEFT;
        ListView_InsertColumn(g_alist, i, &c);
    }
    g_ahdr = ListView_GetHeader(g_alist);
    g_aHdrCfg = {kACols, AH_N, ARight, &g_aSortCol, &g_aSortAsc, -1};
    SetWindowSubclass(g_ahdr, PlainHeaderProc, 5, (DWORD_PTR)&g_aHdrCfg);
}
static void HistoryDelete() {
    if (MessageBoxW(g_main, L"Delete the recorded usage history?", L"Task Manager", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    g_arows.clear(); g_aSelIdx = -1; g_aSelKey.clear();
    g_appUse.clear();
    GetSystemTimeAsFileTime(&g_histSince);
    g_histDirty = true;
    HistorySave();
    HistoryEnter();
}
static std::wstring HistorySinceText() {
    FILETIME local; SYSTEMTIME st; wchar_t d[64] = L"";
    FileTimeToLocalFileTime(&g_histSince, &local);
    FileTimeToSystemTime(&local, &st);
    GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, nullptr, d, 64);
    return std::wstring(L"Resource usage since ") + d + L" for current user account.";
}
static void HistoryCommand(int id) {
    if (id == IDM_A_DELETE) { HistoryDelete(); return; }
    AppUse* u = ASel();
    if (!u) return;
    if (id == IDM_A_OPENLOC && !u->path.empty()) {
        std::wstring a = L"/select,\"" + u->path + L"\"";
        ShellExecuteW(g_main, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOW);
    } else if (id == IDM_A_SEARCH) {
        SearchOnline(u->name);
    } else if (id == IDM_A_PROPS && !u->path.empty()) {
        SHELLEXECUTEINFOW sei{sizeof sei};
        sei.fMask = SEE_MASK_INVOKEIDLIST; sei.hwnd = g_main; sei.lpVerb = L"properties";
        sei.lpFile = u->path.c_str(); sei.nShow = SW_SHOW;
        ShellExecuteExW(&sei);
    }
}
static void AShowContext(POINT screen) {
    AppUse* u = ASel();
    HMENU m = CreatePopupMenu();
    if (u) {
        UINT f = u->path.empty() ? MF_GRAYED : 0;
        AppendMenuW(m, MF_STRING | f, IDM_A_OPENLOC, L"Open file location");
        AppendMenuW(m, MF_STRING, IDM_A_SEARCH, L"Search online");
        AppendMenuW(m, MF_STRING | f, IDM_A_PROPS, L"Properties");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    }
    AppendMenuW(m, MF_STRING, IDM_A_DELETE, L"Delete usage history");
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd) DoCommand(cmd);
}
static LRESULT OnNotifyHistory(NMHDR* nm) {
    switch (nm->code) {
        case NM_CUSTOMDRAW: return HistoryCustomDraw((NMLVCUSTOMDRAW*)nm);
        case LVN_GETDISPINFOW: {
            NMLVDISPINFOW* di = (NMLVDISPINFOW*)nm;
            if ((di->item.mask & LVIF_TEXT) && di->item.iItem >= 0 && di->item.iItem < (int)g_arows.size())
                ACellText(*g_arows[di->item.iItem].second, di->item.iSubItem, di->item.pszText, di->item.cchTextMax);
            return 0;
        }
        case LVN_ODFINDITEMW: return -1;
        case LVN_COLUMNCLICK: {
            int c = ((NMLISTVIEW*)nm)->iSubItem;
            if (c == g_aSortCol) g_aSortAsc = !g_aSortAsc; else { g_aSortCol = c; g_aSortAsc = c == AH_NAME; }
            HistoryApply();
            return 0;
        }
        case LVN_ITEMCHANGED: {
            if (g_aInRefresh) return 0;
            NMLISTVIEW* n = (NMLISTVIEW*)nm;
            if (!(n->uChanged & LVIF_STATE)) return 0;
            if (n->uNewState & LVIS_SELECTED) {
                if (n->iItem >= 0 && n->iItem < (int)g_arows.size()) { g_aSelIdx = n->iItem; g_aSelKey = g_arows[n->iItem].first; }
            } else if (n->iItem == -1 || n->iItem == g_aSelIdx) { g_aSelIdx = -1; g_aSelKey.clear(); }
            return 0;
        }
        case NM_RCLICK: {
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)nm;
            LVHITTESTINFO hti{}; hti.pt = ia->ptAction;
            if (ListView_HitTest(g_alist, &hti) >= 0 && hti.iItem >= 0)
                ListView_SetItemState(g_alist, hti.iItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            POINT p; GetCursorPos(&p); AShowContext(p);
            return 0;
        }
        case LVN_KEYDOWN:
            if (((NMLVKEYDOWN*)nm)->wVKey == VK_F5) Refresh();
            return 0;
    }
    return 0;
}

static const wchar_t* kRegKey = L"Software\\TaskMgrDark";

static DWORD RegRead(const wchar_t* name, DWORD def) {
    DWORD v = 0, sz = sizeof v;
    return RegGetValueW(HKEY_CURRENT_USER, kRegKey, name, RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS ? v : def;
}
static void RegWrite(const wchar_t* name, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, kRegKey, name, REG_DWORD, &v, sizeof v); }

static void SaveSettings() {
    RECT r; GetWindowRect(g_main, &r);
    if (IsIconic(g_main) || IsZoomed(g_main)) { WINDOWPLACEMENT wp{sizeof wp}; GetWindowPlacement(g_main, &wp); r = wp.rcNormalPosition; }
    if (g_summary) r = g_savedRc;
    if (g_simple) { RegWrite(L"SmallW", r.right - r.left); RegWrite(L"SmallH", r.bottom - r.top); r = g_fullRc; }
    RegWrite(L"X", (DWORD)r.left); RegWrite(L"Y", (DWORD)r.top); RegWrite(L"W", r.right - r.left); RegWrite(L"H", r.bottom - r.top);
    RegWrite(L"Tab", g_tab); RegWrite(L"Simple", g_simple); RegWrite(L"Topmost", g_topmost); RegWrite(L"Group", g_groupPref);
    RegWrite(L"Speed", g_speedCmd - IDM_SPEED_HIGH); RegWrite(L"MinOnUse", g_minOnUse); RegWrite(L"HideMin", g_hideMin);
    HWND lists[] = {g_list, g_dlist, g_slist, g_blist, g_alist};
    for (int i = 0; i < 5; i++) {
        DWORD mask = 0; int n = Header_GetItemCount(ListView_GetHeader(lists[i]));
        for (int c = 1; c < n && c < 32; c++) if (ListView_GetColumnWidth(lists[i], c) == 0) mask |= 1u << c;
        wchar_t nm[16]; swprintf(nm, 16, L"Hidden%d", i); RegWrite(nm, mask);
    }
}
static void LoadSettings() {
    HWND lists[] = {g_list, g_dlist, g_slist, g_blist, g_alist};
    for (int i = 0; i < 5; i++) {
        wchar_t nm[16]; swprintf(nm, 16, L"Hidden%d", i); DWORD mask = RegRead(nm, 0);
        for (int c = 1; c < 32; c++) if (mask & (1u << c)) ListView_SetColumnWidth(lists[i], c, 0);
    }
    g_minOnUse = RegRead(L"MinOnUse", 0) != 0; g_hideMin = RegRead(L"HideMin", 0) != 0;
    g_groupPref = g_groupByType = RegRead(L"Group", 1) != 0;
    DWORD sp = RegRead(L"Speed", 1); if (sp <= 3) SetSpeed(IDM_SPEED_HIGH + (int)sp);
    if (RegRead(L"Topmost", 0)) DoCommand(IDM_TOP);
    int w = (int)RegRead(L"W", 0), h = (int)RegRead(L"H", 0);
    if (w > 100 && h > 100) MoveFit((int)RegRead(L"X", 0), (int)RegRead(L"Y", 0), w, h);
    DWORD t = RegRead(L"Tab", 0); if (t > 0 && t < 7) SetTab((int)t);
    int sw = (int)RegRead(L"SmallW", 0), sh = (int)RegRead(L"SmallH", 0);
    if (sw > 100 && sh > 100) g_smallRc = {0, 0, sw, sh};
    if (RegRead(L"Simple", 0)) SetSimple(true);
}

static void ColumnMenu(HWND hdr) {
    HWND lv = GetParent(hdr);
    int n = Header_GetItemCount(hdr);
    HMENU m = CreatePopupMenu();
    for (int i = 1; i < n; i++) {
        wchar_t t[64] = L""; LVCOLUMNW c{}; c.mask = LVCF_TEXT; c.pszText = t; c.cchTextMax = 64;
        ListView_GetColumn(lv, i, &c);
        AppendMenuW(m, MF_STRING | (ListView_GetColumnWidth(lv, i) > 0 ? MF_CHECKED : 0), i, t);
    }
    POINT p; GetCursorPos(&p);
    int i = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (i > 0) {
        ListView_SetColumnWidth(lv, i, ListView_GetColumnWidth(lv, i) > 0 ? 0 : S(100));
        InvalidateRect(lv, nullptr, FALSE); InvalidateRect(hdr, nullptr, FALSE);
    }
}

static int g_popResult = 0;
static LRESULT CALLBACK PopupProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static HBRUSH br = CreateSolidBrush(C_CHROME);
    switch (m) {
        case WM_COMMAND: if (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL) g_popResult = LOWORD(w); return 0;
        case WM_CLOSE: g_popResult = IDCANCEL; return 0;
        case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN:
            SetTextColor((HDC)w, C_TEXT); SetBkColor((HDC)w, C_CHROME); return (LRESULT)br;
        case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, br); return 1; }
    }
    return DefWindowProcW(h, m, w, l);
}
static HWND PopupControl(HWND p, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h), p, (HMENU)(INT_PTR)id, g_inst, nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    return c;
}
static HWND OpenPopup(const wchar_t* title, int cw, int ch) {
    static bool reg = false;
    if (!reg) {
        WNDCLASSEXW wc{sizeof wc}; wc.lpfnWndProc = PopupProc; wc.hInstance = g_inst; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"TaskMgrDarkPopup"; RegisterClassExW(&wc); reg = true;
    }
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    RECT r = {0, 0, S(cw), S(ch)}; AdjustWindowRectExForDpi(&r, style, FALSE, 0, (UINT)g_dpi);
    RECT o; GetWindowRect(g_main, &o);
    HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME | (g_topmost ? WS_EX_TOPMOST : 0), L"TaskMgrDarkPopup", title, style,
                             o.left + S(40), o.top + S(40), r.right - r.left, r.bottom - r.top, g_main, nullptr, g_inst, nullptr);
    DarkWindow(h);
    return h;
}
static void PopupButtons(HWND h, int cw, int y) {
    SetWindowTheme(PopupControl(h, L"BUTTON", L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, cw - 190, y, 85, 28, IDOK), L"DarkMode_Explorer", nullptr);
    SetWindowTheme(PopupControl(h, L"BUTTON", L"Cancel", WS_TABSTOP, cw - 95, y, 85, 28, IDCANCEL), L"DarkMode_Explorer", nullptr);
}
static bool RunPopup(HWND h) {
    g_popResult = 0;
    EnableWindow(g_main, FALSE);
    ShowWindow(h, SW_SHOW);
    MSG msg{};
    while (!g_popResult) {
        BOOL got = GetMessageW(&msg, nullptr, 0, 0);
        if (got <= 0) { if (!got) PostQuitMessage((int)msg.wParam); break; }
        if (!IsDialogMessageW(h, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    EnableWindow(g_main, TRUE);
    SetForegroundWindow(g_main);
    return g_popResult == IDOK;
}

static void DAffinity() {
    Proc* p = DSel();
    if (!p || !p->pid) return;
    const DWORD pid = p->pid; const LONGLONG created = p->create; const std::wstring image = p->image;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_INFORMATION, FALSE, pid);
    DWORD_PTR pm = 0, sm = 0;
    if (!h || !GetProcessAffinityMask(h, &pm, &sm) || !sm) {
        if (h) CloseHandle(h);
        MessageBoxW(g_main, L"Unable to access or set process affinity.\n\nAccess is denied.", L"Task Manager", MB_OK | MB_ICONERROR);
        return;
    }
    std::vector<int> cpus;
    for (int i = 0; i < (int)(sizeof(DWORD_PTR) * 8); i++) if (sm & ((DWORD_PTR)1 << i)) cpus.push_back(i);
    int rows = ((int)cpus.size() + 3) / 4, cw = 340, y = 44 + rows * 24;
    HWND d = OpenPopup(L"Processor affinity", cw, y + 40);
    PopupControl(d, L"STATIC", (L"Which processors are allowed to run \"" + image + L"\"?").c_str(), SS_LEFTNOWORDWRAP, 10, 12, cw - 20, 20, 0);
    std::vector<HWND> boxes;
    for (int i = 0; i < (int)cpus.size(); i++) {
        wchar_t t[16]; swprintf(t, 16, L"CPU %d", cpus[i]);
        HWND b = PopupControl(d, L"BUTTON", t, WS_TABSTOP | BS_AUTOCHECKBOX, 10 + (i % 4) * 82, 40 + (i / 4) * 24, 78, 22, 100 + i);
        SetWindowTheme(b, L"", L"");
        if (pm & ((DWORD_PTR)1 << cpus[i])) SendMessageW(b, BM_SETCHECK, BST_CHECKED, 0);
        boxes.push_back(b);
    }
    PopupButtons(d, cw, y + 4);
    bool ok = RunPopup(d);
    DWORD_PTR nm = 0;
    for (int i = 0; i < (int)cpus.size(); i++) if (SendMessageW(boxes[i], BM_GETCHECK, 0, 0) == BST_CHECKED) nm |= (DWORD_PTR)1 << cpus[i];
    DestroyWindow(d);
    if (ok && SameProc(pid, created)) {
        if (!nm) MessageBoxW(g_main, L"The process must have affinity with at least one processor.", L"Task Manager", MB_OK | MB_ICONERROR);
        else if (!SetProcessAffinityMask(h, nm)) MessageBoxW(g_main, L"Unable to set process affinity.", L"Task Manager", MB_OK | MB_ICONERROR);
    }
    CloseHandle(h);
}

static void DVirtualization() {
    Proc* p = DSel();
    if (!p || !p->pid || p->uac == 0) return;
    const DWORD pid = p->pid; const LONGLONG created = p->create;
    DWORD enable = p->uac == 1 ? 0 : 1;
    if (MessageBoxW(g_main, L"Do you want to change virtualization for this process?\n\nChanging virtualization may lead to undesired results including loss of data.",
                    L"Task Manager", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES || !SameProc(pid, created)) return;
    bool ok = false;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid), tok = nullptr;
    if (h && OpenProcessToken(h, TOKEN_QUERY | TOKEN_ADJUST_DEFAULT, &tok))
        ok = SetTokenInformation(tok, (TOKEN_INFORMATION_CLASS)24, &enable, sizeof enable) != 0;
    if (tok) CloseHandle(tok);
    if (h) CloseHandle(h);
    if (ok) g_procs[pid]->uac = enable ? 1 : 2;
    else MessageBoxW(g_main, L"Unable to change virtualization.\n\nAccess is denied.", L"Task Manager", MB_OK | MB_ICONERROR);
    DetailsTick();
}

static void DWaitChain() {
    Proc* p = DSel();
    if (!p || !p->pid) return;
    const DWORD pid = p->pid; const std::wstring image = p->image;
    HWCT wct = OpenThreadWaitChainSession(0, nullptr);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    std::wstring out;
    int lines = 0; bool deadlock = false;
    if (wct && snap != INVALID_HANDLE_VALUE) {
        THREADENTRY32 te{sizeof te};
        for (BOOL more = Thread32First(snap, &te); more; more = Thread32Next(snap, &te)) {
            if (te.th32OwnerProcessID != pid) continue;
            WAITCHAIN_NODE_INFO nodes[WCT_MAX_NODE_COUNT]; DWORD count = WCT_MAX_NODE_COUNT; BOOL cycle = FALSE;
            if (!GetThreadWaitChain(wct, 0, WCT_OUT_OF_PROC_FLAG | WCT_OUT_OF_PROC_COM_FLAG | WCT_OUT_OF_PROC_CS_FLAG, te.th32ThreadID, &count, nodes, &cycle)) continue;
            count = std::min<DWORD>(count, WCT_MAX_NODE_COUNT);
            for (DWORD i = count; i-- > 1;) {
                if (nodes[i].ObjectType != WctThreadType || nodes[i].ThreadObject.ThreadId == te.th32ThreadID) continue;
                auto it = g_procs.find(nodes[i].ThreadObject.ProcessId);
                if (lines++ < 20)
                    out += L"Thread " + std::to_wstring(te.th32ThreadID) + L" is waiting on thread " + std::to_wstring(nodes[i].ThreadObject.ThreadId) +
                           L" of " + (it != g_procs.end() ? it->second->image : std::to_wstring(nodes[i].ThreadObject.ProcessId)) + L"\n";
                break;
            }
            deadlock |= cycle != FALSE;
        }
    }
    bool ok = wct && snap != INVALID_HANDLE_VALUE;
    if (snap != INVALID_HANDLE_VALUE) CloseHandle(snap);
    if (wct) CloseThreadWaitChainSession(wct);
    if (!ok) out = L"Unable to analyze the wait chain.";
    else if (out.empty()) out = image + L" is running normally.";
    if (deadlock) out = L"A deadlock was detected.\n\n" + out;
    MessageBoxW(g_main, out.c_str(), (L"Analyze wait chain - " + image).c_str(), MB_OK | (deadlock ? MB_ICONWARNING : MB_ICONINFORMATION));
}

static void SendUserMessage() {
    if (g_selIdx < 0 || g_selIdx >= (int)g_rows.size() || g_rows[g_selIdx].kind != 4) return;
    DWORD id = (DWORD)g_rows[g_selIdx].aux;
    HWND d = OpenPopup(L"Send message", 360, 232);
    PopupControl(d, L"STATIC", L"Message title:", 0, 10, 10, 340, 18, 0);
    HWND t = PopupControl(d, L"EDIT", L"Message from Task Manager", WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, 10, 30, 340, 24, 101);
    PopupControl(d, L"STATIC", L"Message:", 0, 10, 62, 340, 18, 0);
    HWND e = PopupControl(d, L"EDIT", L"", WS_TABSTOP | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN, 10, 82, 340, 104, 102);
    PopupButtons(d, 360, 196);
    SetFocus(e);
    bool ok = RunPopup(d);
    wchar_t title[128] = L"", text[1024] = L"";
    GetWindowTextW(t, title, 128); GetWindowTextW(e, text, 1024);
    DestroyWindow(d);
    DWORD resp = 0;
    if (ok && !WTSSendMessageW(WTS_CURRENT_SERVER_HANDLE, id, title, (DWORD)wcslen(title) * 2, text, (DWORD)wcslen(text) * 2, MB_OK, 0, &resp, FALSE))
        MessageBoxW(g_main, L"Unable to send the message.", L"Task Manager", MB_OK | MB_ICONERROR);
}

static void GoToDetails() {
    if (g_selIdx < 0 || g_selIdx >= (int)g_rows.size() || !g_rows[g_selIdx].p) return;
    Proc* p = g_rows[g_selIdx].p;
    g_dHasSel = true; g_dSelPid = p->pid; g_dSelCreate = p->create;
    SetTab(5);
    if (g_dSelIdx >= 0) ListView_EnsureVisible(g_dlist, g_dSelIdx, FALSE);
}

static UINT g_taskbarMsg = 0;
static HICON g_trayHicon = nullptr;
static bool g_trayAdded = false;

static HICON MakeMeterIcon(int pct) {
    int n = std::max(16, GetSystemMetrics(SM_CXSMICON));
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = n; bi.bmiHeader.biHeight = -n;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    DWORD* px = nullptr;
    HBITMAP color = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, (void**)&px, nullptr, 0);
    if (!color) return nullptr;
    int fill = ((n - 2) * pct + 50) / 100;
    if (pct > 0 && fill < 1) fill = 1;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            bool edge = x == 0 || y == 0 || x == n - 1 || y == n - 1;
            px[y * n + x] = edge ? 0xFF8FDC8F : y >= n - 1 - fill ? 0xFF35D035 : 0xFF0C200C;
        }
    std::vector<BYTE> zero((size_t)((n + 15) / 16) * 2 * n, 0);
    HBITMAP mask = CreateBitmap(n, n, 1, 1, zero.data());
    ICONINFO ii{};
    ii.fIcon = TRUE; ii.hbmMask = mask; ii.hbmColor = color;
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(mask); DeleteObject(color);
    return icon;
}
static void TrayUpdate(bool readd) {
    static ULONGLONG prevIdle = 0, prevTotal = 0;
    static int lastCpu = 0;
    static std::wstring lastTip;
    FILETIME fi, fk, fu;
    int cpu = lastCpu;
    if (GetSystemTimes(&fi, &fk, &fu)) {
        ULONGLONG idle = FT(fi), total = FT(fk) + FT(fu);
        if (!prevTotal) { prevIdle = idle; prevTotal = total; }
        else if (total > prevTotal) {
            cpu = (int)(100.0 * (1.0 - (double)(idle - prevIdle) / (double)(total - prevTotal)) + 0.5);
            cpu = std::max(0, std::min(100, cpu));
            prevIdle = idle; prevTotal = total;
        }
    }
    MEMORYSTATUSEX ms{sizeof ms};
    GlobalMemoryStatusEx(&ms);
    wchar_t tip[128];
    if (IsIconic(g_main) || !IsWindowVisible(g_main))
        swprintf(tip, 128, L"CPU: %d%%\nMemory: %lu%%", cpu, ms.dwMemoryLoad);
    else
        swprintf(tip, 128, L"CPU: %d%%\nMemory: %lu%%\nDisk: %d%%\nNetwork: %d%%", cpu, ms.dwMemoryLoad,
                 (int)(g_diskPct + 0.5), (int)(g_netPct + 0.5));
    if (!readd && g_trayAdded && cpu == lastCpu && lastTip == tip) return;
    HICON icon = MakeMeterIcon(cpu);
    if (!icon) return;
    NOTIFYICONDATAW n{};
    n.cbSize = sizeof n; n.hWnd = g_main; n.uID = 1;
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; n.uCallbackMessage = WM_APP + 4; n.hIcon = icon;
    lstrcpynW(n.szTip, tip, 128);
    if (readd || !g_trayAdded || !Shell_NotifyIconW(NIM_MODIFY, &n)) g_trayAdded = Shell_NotifyIconW(NIM_ADD, &n) != 0;
    if (g_trayHicon) DestroyIcon(g_trayHicon);
    g_trayHicon = icon; lastCpu = cpu; lastTip = tip;
}
static void TrayRemove() {
    if (g_trayAdded) {
        NOTIFYICONDATAW n{};
        n.cbSize = sizeof n; n.hWnd = g_main; n.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &n);
        g_trayAdded = false;
    }
    if (g_trayHicon) { DestroyIcon(g_trayHicon); g_trayHicon = nullptr; }
}
static void ShowFromTray() {
    ShowWindow(g_main, SW_SHOW);
    if (IsIconic(g_main)) ShowWindow(g_main, SW_RESTORE);
    SetForegroundWindow(g_main);
}
static void TrayMenu() {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"Restore");
    AppendMenuW(m, MF_STRING | (g_topmost ? MF_CHECKED : 0), IDM_TOP, L"Always on top");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, IDM_EXIT, L"Exit");
    POINT p; GetCursorPos(&p);
    SetForegroundWindow(g_main);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_BOTTOMALIGN, p.x, p.y, 0, g_main, nullptr);
    PostMessageW(g_main, WM_NULL, 0, 0);
    DestroyMenu(m);
    if (cmd == 1) ShowFromTray();
    else if (cmd) DoCommand(cmd);
}

static RECT BtnRect(int which) {
    RECT c; GetClientRect(g_main, &c);
    int h = S(28), y = c.bottom - g_bottomH + (g_bottomH - h) / 2;
    int rw = (g_tab == 1 && !g_simple) ? S(140) : S(96);
    if (which == 0) return RECT{S(14), y, S(14) + S(120), y + h};
    return RECT{c.right - S(14) - rw, y, c.right - S(14), y + h};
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
static void DoCommand(int id);

static COLORREF Blend(COLORREF a, COLORREF b, float t) {
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
               (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
}
static const COLORREF G_BG = RGB(20, 20, 20), G_GRID = RGB(40, 40, 40);

struct Series { const Hist* h; COLORREF line, fill; bool dashed, doFill; };

static int VisSamples() { return std::max(10, 60000 / (int)g_interval); }
static float HistMax(const Hist& h) {
    float m = 0; int n = std::min(h.cnt, VisSamples());
    for (int i = 0; i < n; i++) m = std::max(m, h.at(i));
    return m;
}
static float NiceMax(float v, float minv) {
    if (v < minv) v = minv;
    float p = std::pow(10.f, std::floor(std::log10(v)));
    float m = v / p;
    return (m <= 1.f ? 1.f : m <= 2.f ? 2.f : m <= 5.f ? 5.f : 10.f) * p;
}

static void DrawGraph(HDC dc, const RECT& r, const Series* ser, int ns, float vmax, COLORREF frame, bool grid) {
    Fill(dc, r, G_BG);
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w < 4 || h < 4) return;
    int nvis = VisSamples();
    float dx = (float)w / (float)(nvis - 1);
    if (grid) {
        for (int k = 1; k < 10; k++) { int y = r.top + h * k / 10; RECT l = {r.left, y, r.right, y + 1}; Fill(dc, l, G_GRID); }
        float sp = (float)w / 10.f, shift = std::fmod((float)g_perfTicks * dx, sp);
        for (int k = 0;; k++) {
            int x = r.right - (int)(shift + k * sp);
            if (x <= r.left) break;
            RECT l = {x, r.top, x + 1, r.bottom}; Fill(dc, l, G_GRID);
        }
    }
    int saved = SaveDC(dc);
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    SetBkMode(dc, TRANSPARENT);
    static std::vector<POINT> pts;
    for (int si = 0; si < ns; si++) {
        const Series& s = ser[si];
        int m = std::min(s.h->cnt, nvis);
        if (m < 2) continue;
        pts.clear();
        for (int k = m - 1; k >= 0; k--) {
            float v = std::min(1.f, std::max(0.f, s.h->at(k) / vmax));
            pts.push_back({(LONG)(r.right - k * dx), (LONG)(r.bottom - 1 - v * (h - 2))});
        }
        if (s.doFill) {
            pts.push_back({pts.back().x, r.bottom});
            pts.push_back({pts.front().x, r.bottom});
            SelectObject(dc, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc, s.fill);
            SelectObject(dc, GetStockObject(NULL_PEN));
            Polygon(dc, pts.data(), (int)pts.size());
            pts.pop_back(); pts.pop_back();
        }
        HPEN pen = CreatePen(s.dashed ? PS_DOT : PS_SOLID, s.dashed ? 1 : std::max(1, S(1)), s.line);
        HGDIOBJ op = SelectObject(dc, pen);
        Polyline(dc, pts.data(), (int)pts.size());
        SelectObject(dc, op); DeleteObject(pen);
    }
    RestoreDC(dc, saved);
    Frame(dc, r, frame);
}

static void FmtBytes(double b, wchar_t* o, int n) {
    if (b >= 1073741824.0) swprintf(o, n, L"%.1f GB", b / 1073741824.0);
    else if (b >= 1048576.0) swprintf(o, n, L"%.0f MB", b / 1048576.0);
    else swprintf(o, n, L"%.0f KB", b / 1024.0);
}
static void FmtBitRate(double bps, wchar_t* o, int n) {
    if (bps >= 1e9) swprintf(o, n, L"%.1f Gbps", bps / 1e9);
    else if (bps >= 1e6) swprintf(o, n, L"%.1f Mbps", bps / 1e6);
    else swprintf(o, n, L"%.0f Kbps", bps / 1e3);
}
static void FmtByteRate(double bps, wchar_t* o, int n) {
    if (bps >= 1048576.0) swprintf(o, n, L"%.1f MB/s", bps / 1048576.0);
    else swprintf(o, n, L"%.0f KB/s", bps / 1024.0);
}

struct Pane { int x, xr, y, bottom; };
static void PTitle(HDC dc, const Pane& p, int& y, const wchar_t* title, const wchar_t* right) {
    RECT t = {p.x, y, p.x + S(220), y + S(34)};
    Txt(dc, title, t, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_TEXT, g_fontTitle);
    RECT r = {p.x + S(220), y, p.xr, y + S(34)};
    Txt(dc, right, r, DT_RIGHT | DT_VCENTER | DT_END_ELLIPSIS, C_DIM, g_font);
    y += S(38);
}
static void PLabel(HDC dc, const Pane& p, int& y, const wchar_t* left, const wchar_t* right) {
    RECT a = {p.x, y, p.xr, y + S(18)};
    Txt(dc, left, a, DT_LEFT | DT_VCENTER, C_DIM, g_font);
    Txt(dc, right, a, DT_RIGHT | DT_VCENTER, C_DIM, g_font);
    y += S(20);
}
static void PCaption(HDC dc, const Pane& p, int& y) {
    RECT a = {p.x, y + S(2), p.xr, y + S(20)};
    Txt(dc, L"60 seconds", a, DT_LEFT | DT_VCENTER, C_DIM, g_font);
    Txt(dc, L"0", a, DT_RIGHT | DT_VCENTER, C_DIM, g_font);
    y += S(24);
}
static void PBig(HDC dc, int x, int y, const wchar_t* label, const wchar_t* val) {
    RECT a = {x, y, x + S(125), y + S(17)};
    Txt(dc, label, a, DT_LEFT | DT_VCENTER, C_DIM, g_font);
    RECT b = {x, y + S(17), x + S(125), y + S(46)};
    Txt(dc, val, b, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_TEXT, g_fontNum);
}
static void PRow(HDC dc, int x, int xr, int y, const wchar_t* label, const wchar_t* val) {
    int lw = S(125);
    RECT a = {x, y, x + lw, y + S(20)};
    Txt(dc, label, a, DT_LEFT | DT_VCENTER, C_DIM, g_font);
    RECT b = {x + lw, y, std::max(x + lw + S(40), xr), y + S(20)};
    Txt(dc, val, b, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_TEXT, g_font);
}
static int ListX(const Pane& p) { return std::max(p.x + S(390), p.xr - S(280)); }

static void PaintCpu(HDC dc, const Pane& p) {
    int y = p.y; wchar_t b[96];
    PTitle(dc, p, y, L"CPU", g_cpu.name.c_str());
    PLabel(dc, p, y, g_cpuLogical ? L"% Utilization over 60 seconds" : L"% Utilization", L"100%");
    int gh = std::max(S(90), std::min(S(340), p.bottom - y - S(230)));
    RECT g = {p.x, y, p.xr, y + gh};
    if (!g_cpuLogical) {
        Series s[2]; int n = 0;
        s[n++] = {&g_hCpu, P_CPU, Blend(G_BG, P_CPU, 0.30f), false, true};
        if (g_showKernel) s[n++] = {&g_hKernel, Blend(P_CPU, G_BG, 0.35f), Blend(G_BG, P_CPU, 0.55f), false, true};
        DrawGraph(dc, g, s, n, 100.f, P_CPU, true);
    } else {
        int nc = std::max(1, (int)g_coreHist.size());
        int cols = (int)std::ceil(std::sqrt((double)nc)), rows = (nc + cols - 1) / cols, gap = S(4);
        int cw = (g.right - g.left - (cols - 1) * gap) / cols, ch = (g.bottom - g.top - (rows - 1) * gap) / rows;
        for (int i = 0; i < (int)g_coreHist.size(); i++) {
            int cx = i % cols, cy = i / cols;
            RECT cell = {g.left + cx * (cw + gap), g.top + cy * (ch + gap), 0, 0};
            cell.right = cell.left + cw; cell.bottom = cell.top + ch;
            Series s = {&g_coreHist[i], P_CPU, Blend(G_BG, P_CPU, 0.30f), false, true};
            DrawGraph(dc, cell, &s, 1, 100.f, P_CPU, false);
        }
    }
    y = g.bottom; PCaption(dc, p, y);
    int sy = y + S(6);
    swprintf(b, 96, L"%d%%", (int)(g_cpuTotal + 0.5)); PBig(dc, p.x, sy, L"Utilization", b);
    swprintf(b, 96, L"%.2f GHz", g_cpu.curMhz / 1000.0); PBig(dc, p.x + S(130), sy, L"Speed", b);
    swprintf(b, 96, L"%lu", (unsigned long)g_procCount); PBig(dc, p.x, sy + S(52), L"Processes", b);
    swprintf(b, 96, L"%lu", (unsigned long)g_thrCount); PBig(dc, p.x + S(130), sy + S(52), L"Threads", b);
    swprintf(b, 96, L"%lu", (unsigned long)g_hndCount); PBig(dc, p.x + S(260), sy + S(52), L"Handles", b);
    PBig(dc, p.x, sy + S(104), L"Up time", g_uptime);
    int x2 = ListX(p), ry = sy;
    swprintf(b, 96, L"%.2f GHz", g_cpu.baseMhz / 1000.0); PRow(dc, x2, p.xr, ry, L"Base speed:", b); ry += S(21);
    swprintf(b, 96, L"%d", g_cpu.sockets); PRow(dc, x2, p.xr, ry, L"Sockets:", b); ry += S(21);
    swprintf(b, 96, L"%d", g_cpu.cores); PRow(dc, x2, p.xr, ry, L"Cores:", b); ry += S(21);
    swprintf(b, 96, L"%d", g_cpu.logical); PRow(dc, x2, p.xr, ry, L"Logical processors:", b); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"Virtualization:", g_cpu.virt ? L"Enabled" : L"Disabled"); ry += S(21);
    FmtBytes((double)g_cpu.l1, b, 96); PRow(dc, x2, p.xr, ry, L"L1 cache:", g_cpu.l1 ? b : L"N/A"); ry += S(21);
    FmtBytes((double)g_cpu.l2, b, 96); PRow(dc, x2, p.xr, ry, L"L2 cache:", g_cpu.l2 ? b : L"N/A"); ry += S(21);
    FmtBytes((double)g_cpu.l3, b, 96); PRow(dc, x2, p.xr, ry, L"L3 cache:", g_cpu.l3 ? b : L"N/A");
}

static void PaintMem(HDC dc, const Pane& p) {
    int y = p.y; wchar_t b[96], b2[96];
    swprintf(b, 96, L"%.1f GB", (double)g_ml.total / 1073741824.0);
    PTitle(dc, p, y, L"Memory", b);
    PLabel(dc, p, y, L"Memory usage", b);
    int gh = std::max(S(80), std::min(S(300), p.bottom - y - S(290)));
    RECT g = {p.x, y, p.xr, y + gh};
    Series s = {&g_hMem, P_MEM, Blend(G_BG, P_MEM, 0.30f), false, true};
    DrawGraph(dc, g, &s, 1, 100.f, P_MEM, true);
    y = g.bottom; PCaption(dc, p, y);
    PLabel(dc, p, y, L"Memory composition", L"");
    RECT bar = {p.x, y, p.xr, y + S(28)};
    Fill(dc, bar, G_BG);
    ULONGLONG used = g_ml.total > g_ml.avail ? g_ml.total - g_ml.avail : 0;
    if (g_ml.total) {
        RECT f = bar; f.right = bar.left + (int)((double)(bar.right - bar.left) * used / g_ml.total);
        Fill(dc, f, Blend(G_BG, P_MEM, 0.55f));
    }
    Frame(dc, bar, P_MEM);
    y = bar.bottom + S(10);
    FmtBytes((double)used, b, 96); FmtBytes((double)g_ml.avail, b2, 96);
    PBig(dc, p.x, y, L"In use", b); PBig(dc, p.x + S(130), y, L"Available", b2);
    wchar_t c1[48], c2[48]; FmtBytes((double)g_ml.commit, c1, 48); FmtBytes((double)g_ml.commitLimit, c2, 48);
    swprintf(b, 96, L"%ls/%ls", c1, c2); PBig(dc, p.x, y + S(52), L"Committed", b);
    FmtBytes((double)g_ml.cached, b, 96); PBig(dc, p.x + S(130), y + S(52), L"Cached", b);
    FmtBytes((double)g_ml.paged, b, 96); PBig(dc, p.x, y + S(104), L"Paged pool", b);
    FmtBytes((double)g_ml.nonpaged, b, 96); PBig(dc, p.x + S(130), y + S(104), L"Non-paged pool", b);
    int x2 = ListX(p), ry = y;
    PRow(dc, x2, p.xr, ry, L"Speed:", g_memSpeed.empty() ? L"N/A" : g_memSpeed.c_str()); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"Slots used:", g_memSlots.empty() ? L"N/A" : g_memSlots.c_str()); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"Form factor:", g_memForm.empty() ? L"N/A" : g_memForm.c_str()); ry += S(21);
    FmtBytes((double)g_ml.reserved, b, 96); PRow(dc, x2, p.xr, ry, L"Hardware reserved:", b);
}

static void PaintDisk(HDC dc, const Pane& p, DiskInfo& d) {
    int y = p.y; wchar_t b[96];
    PTitle(dc, p, y, d.name.c_str(), d.model.c_str());
    PLabel(dc, p, y, L"Active time", L"100%");
    int gh = std::max(S(70), std::min(S(260), p.bottom - y - S(330)));
    RECT g = {p.x, y, p.xr, y + gh};
    Series s = {&d.active, P_DISK, Blend(G_BG, P_DISK, 0.30f), false, true};
    DrawGraph(dc, g, &s, 1, 100.f, P_DISK, true);
    y = g.bottom; PCaption(dc, p, y);
    float vmax = NiceMax(std::max(HistMax(d.rd), HistMax(d.wr)), 100.f * 1024.f);
    FmtByteRate(vmax, b, 96);
    PLabel(dc, p, y, L"Disk transfer rate", b);
    RECT g2 = {p.x, y, p.xr, y + S(80)};
    Series s2[2] = {{&d.rd, P_DISK, Blend(G_BG, P_DISK, 0.30f), false, true}, {&d.wr, P_DISK, 0, true, false}};
    DrawGraph(dc, g2, s2, 2, vmax, P_DISK, true);
    y = g2.bottom + S(8);
    swprintf(b, 96, L"%d%%", (int)(d.activePct + 0.5)); PBig(dc, p.x, y, L"Active time", b);
    swprintf(b, 96, L"%.1f ms", d.respMs); PBig(dc, p.x + S(130), y, L"Average response time", b);
    FmtByteRate(d.rdBps, b, 96); PBig(dc, p.x, y + S(52), L"Read speed", b);
    FmtByteRate(d.wrBps, b, 96); PBig(dc, p.x + S(130), y + S(52), L"Write speed", b);
    int x2 = ListX(p), ry = y;
    FmtBytes((double)d.capacity, b, 96); PRow(dc, x2, p.xr, ry, L"Capacity:", d.capacity ? b : L"N/A"); ry += S(21);
    FmtBytes((double)d.formatted, b, 96); PRow(dc, x2, p.xr, ry, L"Formatted:", d.formatted ? b : L"N/A"); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"System disk:", d.sys ? L"Yes" : L"No"); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"Page file:", d.pagefile ? L"Yes" : L"No"); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"Type:", d.type.c_str());
}

static void PaintNet(HDC dc, const Pane& p, NetIf& n) {
    int y = p.y; wchar_t b[96];
    PTitle(dc, p, y, n.alias.c_str(), n.desc.c_str());
    float vmax = NiceMax(std::max(HistMax(n.recv), HistMax(n.send)), 100000.f);
    FmtBitRate(vmax, b, 96);
    PLabel(dc, p, y, L"Throughput", b);
    int gh = std::max(S(90), std::min(S(320), p.bottom - y - S(240)));
    RECT g = {p.x, y, p.xr, y + gh};
    Series s[2] = {{&n.recv, P_NET, Blend(G_BG, P_NET, 0.30f), false, true}, {&n.send, P_NET, 0, true, false}};
    DrawGraph(dc, g, s, 2, vmax, P_NET, true);
    y = g.bottom; PCaption(dc, p, y);
    y += S(4);
    FmtBitRate(n.sendBps, b, 96); PBig(dc, p.x, y, L"Send", b);
    FmtBitRate(n.recvBps, b, 96); PBig(dc, p.x + S(130), y, L"Receive", b);
    int x2 = ListX(p), ry = y;
    const wchar_t* kind = n.type == IF_TYPE_IEEE80211 ? L"Wi-Fi" : n.type == IF_TYPE_ETHERNET_CSMACD ? L"Ethernet" : L"Other";
    PRow(dc, x2, p.xr, ry, L"Connection type:", kind); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"IPv4 address:", n.ipv4.empty() ? L"Not available" : n.ipv4.c_str()); ry += S(21);
    PRow(dc, x2, p.xr, ry, L"IPv6 address:", n.ipv6.empty() ? L"Not available" : n.ipv6.c_str()); ry += S(21);
    FmtBitRate((double)n.speed, b, 96); PRow(dc, x2, p.xr, ry, L"Link speed:", n.speed ? b : L"Unknown");
}

static void PaintGpu(HDC dc, const Pane& p) {
    int y = p.y; wchar_t b[96];
    const GpuAdapter& ga = g_gpus[0];
    PTitle(dc, p, y, L"GPU 0", ga.name.c_str());
    if (!g_gpuOk) {
        RECT r = {p.x, y, p.xr, y + S(80)};
        SelectObject(dc, g_font); SetTextColor(dc, C_DIM); SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, L"GPU usage isn't available on this system.\nIt needs a Windows 10 graphics driver (WDDM 2.0 or newer) "
                      L"that provides the \"GPU Engine\" performance counters.", -1, &r, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
        return;
    }
    const int slot[4] = {GE_3D, GE_COPY, GE_DEC, g_gSawProc ? GE_PROC : GE_ENC};
    const wchar_t* nm[4] = {L"3D", L"Copy", L"Video Decode", g_gSawProc ? L"Video Processing" : L"Video Encode"};
    int gap = S(14), colw = (p.xr - p.x - gap) / 2;
    int eh = std::max(S(40), std::min(S(110), (p.bottom - y - S(240)) / 2));
    for (int i = 0; i < 4; i++) {
        int cx = i % 2, cy = i / 2;
        int x = p.x + cx * (colw + gap), ly = y + cy * (eh + S(24));
        RECT lab = {x, ly, x + colw, ly + S(18)};
        Txt(dc, nm[i], lab, DT_LEFT | DT_VCENTER, C_DIM, g_font);
        swprintf(b, 96, L"%d%%", (int)(g_gNow[slot[i]] + 0.5));
        Txt(dc, b, lab, DT_RIGHT | DT_VCENTER, C_DIM, g_font);
        RECT gr = {x, ly + S(20), x + colw, ly + S(20) + eh};
        Series s = {&g_gEng[slot[i]], P_GPU, Blend(G_BG, P_GPU, 0.30f), false, true};
        DrawGraph(dc, gr, &s, 1, 100.f, P_GPU, true);
    }
    y += 2 * (eh + S(24)) + S(2);
    float dedMax = ga.ded >= (1u << 20) ? (float)ga.ded : NiceMax(HistMax(g_gDed), 64.f * 1048576.f);
    float shrMax = ga.shared ? (float)ga.shared : NiceMax(HistMax(g_gShr), 64.f * 1048576.f);
    int mh = std::max(S(36), std::min(S(70), p.bottom - y - S(160)));
    RECT l1 = {p.x, y, p.x + colw, y + S(18)}, l2 = {p.x + colw + gap, y, p.xr, y + S(18)};
    Txt(dc, L"Dedicated GPU memory usage", l1, DT_LEFT | DT_VCENTER, C_DIM, g_font);
    FmtBytes(dedMax, b, 96); Txt(dc, b, l1, DT_RIGHT | DT_VCENTER, C_DIM, g_font);
    Txt(dc, L"Shared GPU memory usage", l2, DT_LEFT | DT_VCENTER, C_DIM, g_font);
    FmtBytes(shrMax, b, 96); Txt(dc, b, l2, DT_RIGHT | DT_VCENTER, C_DIM, g_font);
    RECT m1 = {p.x, y + S(20), p.x + colw, y + S(20) + mh}, m2 = {p.x + colw + gap, y + S(20), p.xr, y + S(20) + mh};
    Series sd = {&g_gDed, P_GPU, Blend(G_BG, P_GPU, 0.30f), false, true};
    Series ss = {&g_gShr, P_GPU, Blend(G_BG, P_GPU, 0.30f), false, true};
    DrawGraph(dc, m1, &sd, 1, dedMax, P_GPU, true);
    DrawGraph(dc, m2, &ss, 1, shrMax, P_GPU, true);
    y = m1.bottom + S(10);
    wchar_t a1[40], a2[40];
    swprintf(b, 96, L"%d%%", (int)(g_gUtil + 0.5)); PBig(dc, p.x, y, L"Utilization", b);
    FmtBytes((double)g_gDedUse, a1, 40); FmtBytes(dedMax, a2, 40);
    swprintf(b, 96, L"%ls/%ls", a1, a2); PBig(dc, p.x + S(130), y, L"Dedicated memory", b);
    FmtBytes((double)g_gShrUse, a1, 40); FmtBytes(shrMax, a2, 40);
    swprintf(b, 96, L"%ls/%ls", a1, a2); PBig(dc, p.x + S(260), y, L"Shared memory", b);
    int x2 = ListX(p);
    PRow(dc, x2, p.xr, y + S(52), L"Driver version:", ga.driver.empty() ? L"N/A" : ga.driver.c_str());
    if (g_gInst == 0 && g_perfTicks > 2) {
        RECT r = {p.x, y + S(110), p.xr, y + S(170)};
        SelectObject(dc, g_font); SetTextColor(dc, RGB(230, 170, 90)); SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, L"The graphics driver isn't reporting any GPU engine data, so Windows can't measure GPU usage on this system. "
                      L"Windows needs a WDDM 2.0 or newer driver for that.", -1, &r, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    }
}

static int SideW() {
    if (!g_summary) return S(240);
    RECT c; GetClientRect(g_main, &c); return c.right;
}
static int SideItemH() { return S(66); }
struct SideView { wchar_t t[64], s1[64], s2[64]; COLORREF col; const Hist* h1; const Hist* h2; float vmax; };
static void SideInfo(const SideItem& it, SideView& v) {
    v.t[0] = v.s1[0] = v.s2[0] = 0; v.h1 = v.h2 = nullptr; v.vmax = 100.f; v.col = P_CPU;
    switch (it.kind) {
        case 0:
            lstrcpynW(v.t, L"CPU", 64);
            swprintf(v.s1, 64, L"%d%%  %.2f GHz", (int)(g_cpuTotal + 0.5), g_cpu.curMhz / 1000.0);
            v.h1 = &g_hCpu; v.col = P_CPU; break;
        case 1: {
            lstrcpynW(v.t, L"Memory", 64);
            double tot = (double)g_ml.total / 1073741824.0, used = tot - (double)g_ml.avail / 1073741824.0;
            swprintf(v.s1, 64, L"%.1f/%.1f GB (%d%%)", used, tot, (int)(g_memPct + 0.5));
            v.h1 = &g_hMem; v.col = P_MEM; break;
        }
        case 2: {
            if (it.idx >= (int)g_disks.size()) break;
            DiskInfo& d = g_disks[it.idx];
            lstrcpynW(v.t, d.name.c_str(), 64); lstrcpynW(v.s1, d.type.c_str(), 64);
            swprintf(v.s2, 64, L"%d%%", (int)(d.activePct + 0.5));
            v.h1 = &d.active; v.col = P_DISK; break;
        }
        case 3: {
            if (it.idx >= (int)g_nifs.size()) break;
            NetIf& n = g_nifs[it.idx];
            lstrcpynW(v.t, n.alias.c_str(), 64);
            wchar_t a[32], b[32]; FmtBitRate(n.sendBps, a, 32); FmtBitRate(n.recvBps, b, 32);
            swprintf(v.s1, 64, L"S: %ls", a); swprintf(v.s2, 64, L"R: %ls", b);
            v.h1 = &n.recv; v.h2 = &n.send; v.col = P_NET;
            v.vmax = NiceMax(std::max(HistMax(n.recv), HistMax(n.send)), 100000.f); break;
        }
        case 4:
            lstrcpynW(v.t, L"GPU 0", 64);
            if (!g_gpus.empty()) lstrcpynW(v.s1, g_gpus[0].name.c_str(), 64);
            if (g_gpuOk) swprintf(v.s2, 64, L"%d%%", (int)(g_gUtil + 0.5));
            v.h1 = &g_gEng[GE_3D]; v.col = P_GPU; break;
    }
}
static void PaintPerf(HDC dc, const RECT& c) {
    Fill(dc, c, C_LIST);
    int sw = SideW(), ih = SideItemH();
    RECT sb = {0, c.top, sw, c.bottom}; Fill(dc, sb, C_CHROME);
    RECT ln = {sw - 1, c.top, sw, c.bottom}; Fill(dc, ln, C_LINE);
    for (int i = 0; i < (int)g_side.size(); i++) {
        RECT ir = {0, c.top + i * ih, sw - 1, c.top + (i + 1) * ih};
        SideView v; SideInfo(g_side[i], v);
        bool sel = g_side[i].kind == g_perfKind && g_side[i].idx == g_perfIdx;
        if (sel) { Fill(dc, ir, RGB(46, 46, 46)); RECT ab = {ir.left, ir.top, ir.left + S(3), ir.bottom}; Fill(dc, ab, v.col); }
        RECT gr = {S(14), ir.top + S(10), S(14) + S(72), ir.bottom - S(10)};
        Series s[2]; int ns = 0;
        if (v.h1) s[ns++] = {v.h1, v.col, Blend(G_BG, v.col, 0.30f), false, true};
        if (v.h2) s[ns++] = {v.h2, v.col, 0, true, false};
        DrawGraph(dc, gr, s, ns, v.vmax, v.col, false);
        RECT t1 = {S(98), ir.top + S(7), sw - S(6), ir.top + S(26)};
        Txt(dc, v.t, t1, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_TEXT, g_fontB);
        RECT t2 = {S(98), ir.top + S(26), sw - S(6), ir.top + S(44)};
        Txt(dc, v.s1, t2, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_DIM, g_font);
        RECT t3 = {S(98), ir.top + S(44), sw - S(6), ir.top + S(62)};
        Txt(dc, v.s2, t3, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_DIM, g_font);
    }
    if (g_summary) return;
    Pane p = {sw + S(20), c.right - S(20), c.top + S(10), c.bottom - S(8)};
    switch (g_perfKind) {
        case 0: PaintCpu(dc, p); break;
        case 1: PaintMem(dc, p); break;
        case 2: if (g_perfIdx < (int)g_disks.size()) PaintDisk(dc, p, g_disks[g_perfIdx]); break;
        case 3: if (g_perfIdx < (int)g_nifs.size()) PaintNet(dc, p, g_nifs[g_perfIdx]); break;
        case 4: if (!g_gpus.empty()) PaintGpu(dc, p); break;
    }
}
static bool PerfClick(POINT pt) {
    int top = g_menuH + g_tabH, ih = SideItemH();
    RECT c; GetClientRect(g_main, &c);
    if (pt.x < 0 || pt.x >= SideW() || pt.y < top || pt.y >= c.bottom - g_bottomH) return false;
    int i = (pt.y - top) / ih;
    if (i < 0 || i >= (int)g_side.size()) return true;
    g_perfKind = g_side[i].kind; g_perfIdx = g_side[i].idx;
    PerfInvalidate();
    return true;
}
static void ToggleSummary() {
    if (!g_summary && g_tab != 1) return;
    if (!g_summary) {
        if (IsZoomed(g_main)) ShowWindow(g_main, SW_RESTORE);
        GetWindowRect(g_main, &g_savedRc);
        g_summary = true;
        ApplyChromeMetrics(); ComputeChrome();
        RECT r = {0, 0, S(270), std::max(1, (int)g_side.size()) * SideItemH()};
        AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongPtrW(g_main, GWL_STYLE), FALSE, 0, (UINT)g_dpi);
        SetWindowPos(g_main, nullptr, g_savedRc.left, g_savedRc.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
    } else {
        g_summary = false;
        ApplyChromeMetrics(); ComputeChrome();
        SetWindowPos(g_main, nullptr, g_savedRc.left, g_savedRc.top, g_savedRc.right - g_savedRc.left,
                     g_savedRc.bottom - g_savedRc.top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    Layout();
    InvalidateRect(g_main, nullptr, FALSE);
}
static void PerfContext(POINT pt) {
    if (pt.y < g_menuH + g_tabH) return;
    HMENU m = CreatePopupMenu();
    if (!g_summary && g_perfKind == 0 && pt.x >= SideW()) {
        HMENU sub = CreatePopupMenu();
        AppendMenuW(sub, MF_STRING | (g_cpuLogical ? 0 : MF_CHECKED), IDM_CPU_OVERALL, L"Overall utilization");
        AppendMenuW(sub, MF_STRING | (g_cpuLogical ? MF_CHECKED : 0), IDM_CPU_LOGICAL, L"Logical processors");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"Change graph to");
        AppendMenuW(m, MF_STRING | (g_showKernel ? MF_CHECKED : 0), IDM_KERNEL, L"Show kernel times");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    }
    AppendMenuW(m, MF_STRING, IDM_SUMMARY, g_summary ? L"Restore full view" : L"Graph summary view");
    if (g_summary) AppendMenuW(m, MF_STRING | (g_topmost ? MF_CHECKED : 0), IDM_TOP, L"Always on top");
    POINT s = pt; ClientToScreen(g_main, &s);
    int cmd = TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, s.x, s.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd) DoCommand(cmd);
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
        {
            DrawButton(m.dc, BtnRect(0), g_simple ? L"More details" : L"Fewer details", true, g_hotBtn == 0, g_downBtn == 0, g_simple ? 1 : 0);
            if (g_simple) { bool en = EndEnabled(); DrawButton(m.dc, BtnRect(1), L"End task", en, en && g_hotBtn == 1, en && g_downBtn == 1, -1); }
            else if (g_tab == 6) DrawButton(m.dc, BtnRect(1), L"Open Services", true, g_hotBtn == 1, g_downBtn == 1, -1);
            else if (g_tab == 2) DrawButton(m.dc, BtnRect(1), L"Delete history", true, g_hotBtn == 1, g_downBtn == 1, -1);
            else if (g_tab == 3) {
                Startup* su = BSel();
                DrawButton(m.dc, BtnRect(1), su && !su->enabled ? L"Enable" : L"Disable", su != nullptr, su && g_hotBtn == 1, su && g_downBtn == 1, -1);
            }
            else if (g_tab == 1) DrawButton(m.dc, BtnRect(1), L"Resource Monitor", true, g_hotBtn == 1, g_downBtn == 1, -1);
            else {
                bool en = EndEnabled();
                const wchar_t* label = (g_tab == 4 && (!en || g_rows[g_selIdx].kind == 4)) ? L"Disconnect" : L"End task";
                DrawButton(m.dc, BtnRect(1), label, en, en && g_hotBtn == 1, en && g_downBtn == 1, -1);
            }
        }
    }
    if (!g_simple && g_tab != 0 && g_tab != 4 && g_tab != 5 && g_tab != 6) {
        RECT ct = {0, g_menuH + g_tabH, c.right, c.bottom - g_bottomH};
        if (IntersectRect(&tmp, &paint, &ct)) {
            if (g_tab == 1) { MemDC m(dc, tmp); PaintPerf(m.dc, ct); }
            else if (g_tab == 2) {
                RECT st = {0, ct.top, c.right, ct.top + S(46)};
                MemDC m(dc, st);
                Fill(m.dc, st, C_CHROME);
                RECT a = {S(14), st.top + S(3), st.right - S(10), st.top + S(23)};
                Txt(m.dc, HistorySinceText().c_str(), a, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_TEXT, g_font);
                RECT b = {S(14), st.top + S(23), st.right - S(10), st.top + S(43)};
                Txt(m.dc, L"Recorded only from what this program has seen. It doesn't include Windows' own history.", b,
                    DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS, C_DIM, g_font);
            }
            else if (g_tab == 3) {
                RECT st = {0, ct.top, c.right, ct.top + S(26)};
                MemDC m(dc, st);
                Fill(m.dc, st, C_CHROME);
                if (g_biosMs) {
                    wchar_t t[64]; swprintf(t, 64, L"Last BIOS time: %.1f seconds", g_biosMs / 1000.0);
                    RECT tr = st; tr.right -= S(14);
                    Txt(m.dc, t, tr, DT_RIGHT | DT_VCENTER, C_TEXT, g_font);
                }
            }
        }
    }
}

static void ToggleRow(int idx) {
    if (idx < 0 || idx >= (int)g_rows.size()) return;
    const Row& r = g_rows[idx];
    if (r.kind == 0) g_groupCollapsed[r.group] = !g_groupCollapsed[r.group];
    else if (r.kind == 1 && r.expandable) {
        if (r.expanded) g_expanded.erase(r.p->key); else g_expanded.insert(r.p->key);
    } else if (r.kind == 4) {
        if (r.expanded) g_userExpanded.erase((DWORD)r.aux); else g_userExpanded.insert((DWORD)r.aux);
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
static void UserAction(bool signOff) {
    if (g_selIdx < 0 || g_selIdx >= (int)g_rows.size() || g_rows[g_selIdx].kind != 4) return;
    DWORD id = (DWORD)g_rows[g_selIdx].aux;
    std::wstring who = g_users[g_rows[g_selIdx].user].name;
    std::wstring q = signOff ? L"Sign off " + who + L"? Any unsaved data in that session will be lost."
                             : L"Disconnect " + who + L"? Their programs keep running and they can reconnect by signing in again.";
    if (MessageBoxW(g_main, q.c_str(), L"Task Manager", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    BOOL ok = signOff ? WTSLogoffSession(WTS_CURRENT_SERVER_HANDLE, id, FALSE) : WTSDisconnectSession(WTS_CURRENT_SERVER_HANDLE, id, FALSE);
    if (!ok) MessageBoxW(g_main, signOff ? L"Unable to sign off the user." : L"Unable to disconnect the user.", L"Task Manager", MB_OK | MB_ICONERROR);
}
static void EndSelectedTask() {
    if (!EndEnabled()) return;
    Row r = g_rows[g_selIdx];
    if (r.kind == 4) { UserAction(false); return; }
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
    std::vector<std::pair<DWORD, LONGLONG>> ids;
    for (Proc* t : targets) ids.push_back({t->pid, t->create});
    if (r.p->isWin && r.kind != 1) {
        if (MessageBoxW(g_main, L"Ending a Windows process can make the system unstable or shut it down immediately, "
                                L"and unsaved data will be lost.\n\nEnd it anyway?",
                        L"Task Manager", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    for (auto& t : ids) {
        if (!SameProc(t.first, t.second)) continue;
        HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, t.first);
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
    if (id >= IDM_D_END && id <= IDM_D_PROPS) { DetailsCommand(id); return; }
    if (id >= IDM_S_START && id <= IDM_S_FROMDETAILS) { ServicesCommand(id); return; }
    if (id >= IDM_B_TOGGLE && id <= IDM_B_PROPS) { StartupCommand(id); return; }
    if (id >= IDM_A_OPENLOC && id <= IDM_A_DELETE) { HistoryCommand(id); return; }
    if (id == IDM_SWITCH || (id >= IDM_F_END && id <= IDM_F_PROPS)) { SimpleCommand(id); return; }
    switch (id) {
        case IDM_RUN: RunDialog(); break;
        case IDM_EXIT: DestroyWindow(g_main); break;
        case IDM_TOP:
            g_topmost = !g_topmost;
            SetWindowPos(g_main, g_topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            break;
        case IDM_X_AFFINITY: DAffinity(); break;
        case IDM_X_UAC: DVirtualization(); break;
        case IDM_X_WAIT: DWaitChain(); break;
        case IDM_X_SENDMSG: SendUserMessage(); break;
        case IDM_X_DETAILS: GoToDetails(); break;
        case IDM_X_DUMP: if (g_selIdx >= 0 && g_selIdx < (int)g_rows.size()) DDump(g_rows[g_selIdx].p); break;
        case IDM_X_MINUSE: g_minOnUse = !g_minOnUse; break;
        case IDM_X_HIDEMIN: g_hideMin = !g_hideMin; break;
        case IDM_REFRESH: Refresh(); if (g_tab == 3) StartupEnter(); break;
        case IDM_SPEED_HIGH: case IDM_SPEED_NORMAL: case IDM_SPEED_LOW: case IDM_SPEED_PAUSED: SetSpeed(id); break;
        case IDM_EXPANDALL: g_expandAllPending = true; for (auto& g : g_groupCollapsed) g = false; Rebuild(); break;
        case IDM_COLLAPSEALL: g_expanded.clear(); g_userExpanded.clear(); Rebuild(); break;
        case IDM_U_DISCONNECT: UserAction(false); break;
        case IDM_U_SIGNOFF: UserAction(true); break;
        case IDM_U_MANAGE: ShellExecuteW(g_main, L"open", L"control.exe", L"/name Microsoft.UserAccounts", nullptr, SW_SHOW); break;
        case IDM_CPU_OVERALL: g_cpuLogical = false; PerfInvalidate(); break;
        case IDM_CPU_LOGICAL: g_cpuLogical = true; PerfInvalidate(); break;
        case IDM_KERNEL: g_showKernel = !g_showKernel; PerfInvalidate(); break;
        case IDM_SUMMARY: ToggleSummary(); break;
        case IDM_ENDTASK: EndSelectedTask(); break;
        case IDM_GROUPTYPE: g_groupByType = g_groupPref = !g_groupByType; if (g_tab == 0) Rebuild(); break;
        case IDM_TOGGLE: ToggleRow(g_selIdx); break;
        case IDM_OPENLOC:
            if (EndEnabled() && !g_rows[g_selIdx].p->path.empty()) {
                std::wstring a = L"/select,\"" + g_rows[g_selIdx].p->path + L"\"";
                ShellExecuteW(g_main, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOW);
            }
            break;
        case IDM_SEARCH:
            if (EndEnabled()) {
                SearchOnline(g_rows[g_selIdx].p->image);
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
        AppendMenuW(m, MF_STRING | (g_minOnUse ? MF_CHECKED : 0), IDM_X_MINUSE, L"Minimize on use");
        AppendMenuW(m, MF_STRING | (g_hideMin ? MF_CHECKED : 0), IDM_X_HIDEMIN, L"Hide when minimized");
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
        AppendMenuW(m, MF_STRING | (g_groupByType ? MF_CHECKED : 0), IDM_GROUPTYPE, L"Group by type");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING | (g_tab == 1 ? 0 : MF_GRAYED), IDM_SUMMARY, L"Graph summary view");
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
    if (r.kind == 4) {
        AppendMenuW(m, MF_STRING, IDM_U_DISCONNECT, L"Disconnect");
        AppendMenuW(m, MF_STRING, IDM_U_SIGNOFF, L"Sign off");
        AppendMenuW(m, MF_STRING, IDM_X_SENDMSG, L"Send message");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, IDM_U_MANAGE, L"Manage user accounts");
    } else if (r.kind != 0) {
        AppendMenuW(m, MF_STRING, IDM_ENDTASK, L"End task");
        AppendMenuW(m, MF_STRING, IDM_X_DUMP, L"Create dump file");
        AppendMenuW(m, MF_STRING, IDM_X_DETAILS, L"Go to details");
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
            if (g_tab == 0) g_groupByType = g_groupPref && c == 0;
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
                    int lvl = RowLevel(r);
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

static int HitMenu(POINT p) { for (int i = 0; i < 3; i++) if (PtInRect(&g_menuRc[i], p)) return i; return -1; }
static int HitTab(POINT p)  { for (int i = 0; i < 7; i++) if (PtInRect(&g_tabRc[i], p)) return i; return -1; }
static int HitBtn(POINT p) {
    RECT a = BtnRect(0), b = BtnRect(1);
    if (PtInRect(&a, p)) return 0;
    if (g_simple) return (PtInRect(&b, p) && EndEnabled()) ? 1 : -1;
    if (g_tab == 1 && PtInRect(&b, p)) return 1;
    if (g_tab != 1 && PtInRect(&b, p) && (g_tab == 6 || g_tab == 2 || (g_tab == 3 ? BSel() != nullptr : EndEnabled()))) return 1;
    return -1;
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (g_taskbarMsg && m == g_taskbarMsg) { TrayUpdate(true); return 0; }
    switch (m) {
        case WM_CREATE: {
            g_main = h;
            g_dpi = (int)GetDpiForWindow(h);
            DarkWindow(h);
            RebuildGdi();
            g_list = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS |
                                     LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                     0, 0, 0, 0, h, nullptr, g_inst, nullptr);
            StyleList(g_list);
            for (int i = 0; i < 6; i++) {
                LVCOLUMNW c{}; c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
                c.pszText = (LPWSTR)kCols[i]; c.cx = S(kColW[i]); c.iSubItem = i;
                c.fmt = i >= 2 ? LVCFMT_RIGHT : LVCFMT_LEFT;
                ListView_InsertColumn(g_list, i, &c);
            }
            g_hdr = ListView_GetHeader(g_list);
            SetWindowSubclass(g_hdr, HeaderProc, 1, 0);
            CreateDetailsList(h);
            CreateServicesList(h);
            CreateStartupList(h);
            CreateHistoryList(h);
            CreateSimpleList(h);
            RebuildGdi();
            ComputeChrome();

            SHFILEINFOW sfi{};
            g_sysIL = (HIMAGELIST)SHGetFileInfoW(L"C:\\", 0, &sfi, sizeof sfi, SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
            SHFILEINFOW gi{};
            if (SHGetFileInfoW(L"x.exe", FILE_ATTRIBUTE_NORMAL, &gi, sizeof gi,
                               SHGFI_USEFILEATTRIBUTES | SHGFI_SYSICONINDEX | SHGFI_SMALLICON)) g_genericIcon = gi.iIcon;

            SHSTOCKICONINFO sii{}; sii.cbSize = sizeof sii;
            if (SUCCEEDED(SHGetStockIconInfo(SIID_USERS, SHGSI_SYSICONINDEX | SHGSI_SMALLICON, &sii))) g_userIcon = sii.iSysImageIndex;

            HistoryLoad();
            InitDisks();
            SetTimer(h, ID_TIMER_ETW, 60, nullptr);
            g_worker = std::thread(WorkerMain);
            Layout();
            Refresh();
            SetTimer(h, ID_TIMER, 400, nullptr);
            return 0;
        }
        case WM_SIZE:
            if (w == SIZE_MINIMIZED) {
                KillTimer(h, ID_TIMER); g_timerSuspended = true;
                if (g_hideMin) ShowWindow(h, SW_HIDE);
                return 0;
            }
            if (g_timerSuspended) {
                g_timerSuspended = false;
                if (!g_paused) { Refresh(); SetTimer(h, ID_TIMER, g_interval, nullptr); }
            }
            Layout(); InvalidateRect(h, nullptr, FALSE); return 0;
        case WM_LBUTTONDBLCLK: {
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            RECT c; GetClientRect(h, &c);
            if (!g_simple && g_tab == 1 && p.y >= g_menuH + g_tabH && p.y < c.bottom - g_bottomH) { ToggleSummary(); return 0; }
            return WndProc(h, WM_LBUTTONDOWN, w, l);
        }
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mm = (MINMAXINFO*)l; mm->ptMinTrackSize.x = g_summary ? S(200) : g_simple ? S(280) : S(520);
            mm->ptMinTrackSize.y = g_summary ? S(100) : g_simple ? S(180) : S(380); return 0;
        }
        case WM_DPICHANGED: {
            g_dpi = HIWORD(w);
            RebuildGdi(); ComputeChrome();
            const RECT* nr = (const RECT*)l;
            SetWindowPos(h, nullptr, nr->left, nr->top, nr->right - nr->left, nr->bottom - nr->top, SWP_NOZORDER | SWP_NOACTIVATE);
            ApplyColumnDefaults();
            ApplyDetailsColumns();
            ApplyServicesColumns();
            ApplyStartupColumns();
            ApplyHistoryColumns();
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
        case WM_SETFOCUS:
            if (g_simple && g_flist) SetFocus(g_flist);
            else if ((g_tab == 0 || g_tab == 4) && g_list) SetFocus(g_list);
            else if (g_tab == 5 && g_dlist) SetFocus(g_dlist);
            else if (g_tab == 6 && g_slist) SetFocus(g_slist);
            else if (g_tab == 3 && g_blist) SetFocus(g_blist);
            else if (g_tab == 2 && g_alist) SetFocus(g_alist);
            return 0;
        case WM_TIMER:
            if (w == 3) { TrayUpdate(false); return 0; }
            if (w == ID_TIMER_ETW) { KillTimer(h, ID_TIMER_ETW); StartEtw(); UpdateMetered(); return 0; }
            if (w == ID_TIMER) {
                if (g_firstTick) { g_firstTick = false; if (!g_paused) SetTimer(h, ID_TIMER, g_interval, nullptr); }
                if (!IsIconic(h)) Refresh();
                static ULONGLONG lastSave = GetTickCount64();
                if (GetTickCount64() - lastSave > 60000) { lastSave = GetTickCount64(); UpdateMetered(); HistorySave(); }
            }
            return 0;
        case WM_NOTIFY: {
            NMHDR* nm = (NMHDR*)l;
            if (g_flist && nm->hwndFrom == g_flist) return OnNotifySimple(nm);
            if (g_dlist && nm->hwndFrom == g_dlist) return OnNotifyDetails(nm);
            if (g_slist && nm->hwndFrom == g_slist) return OnNotifyServices(nm);
            if (g_blist && nm->hwndFrom == g_blist) return OnNotifyStartup(nm);
            if (g_alist && nm->hwndFrom == g_alist) return OnNotifyHistory(nm);
            return OnNotify(nm);
        }
        case WM_COMMAND: DoCommand((int)LOWORD(w)); return 0;
        case WM_APP + 4:
            if (LOWORD(l) == WM_LBUTTONUP) ShowFromTray();
            else if (LOWORD(l) == WM_RBUTTONUP) TrayMenu();
            return 0;
        case WM_SVCERR: {
            std::unique_ptr<std::wstring> msg((std::wstring*)w);
            MessageBoxW(h, msg->c_str(), L"Task Manager", MB_OK | MB_ICONERROR);
            return 0;
        }
        case WM_RESOLVED: {
            std::unique_ptr<Res> r((Res*)w);
            auto it = g_procs.find(r->pid);
            if (it != g_procs.end() && it->second->create == r->create) {
                it->second->desc = r->name;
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
            if (g_tab == 1 && PerfClick(p)) return 0;
            int bi = HitBtn(p);
            if (bi >= 0) { g_downBtn = bi; SetCapture(h); RECT b = BotRect(); InvalidateRect(h, &b, FALSE); }
            return 0;
        }
        case WM_LBUTTONUP:
            if (g_downBtn >= 0) {
                POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
                int b = g_downBtn; g_downBtn = -1; ReleaseCapture();
                RECT br = BotRect(); InvalidateRect(h, &br, FALSE);
                if (HitBtn(p) == b) { if (b == 0) SetSimple(!g_simple); else if (g_simple) SimpleEndTask(); else if (g_tab == 1) ShellExecuteW(g_main, L"open", L"resmon.exe", nullptr, nullptr, SW_SHOW); else if (g_tab == 5) DEndTask(); else if (g_tab == 6) OpenServicesMsc(); else if (g_tab == 3) StartupToggle(); else if (g_tab == 2) HistoryDelete(); else EndSelectedTask(); }
            }
            return 0;
        case WM_RBUTTONUP:
            if (!g_simple && g_tab == 1) PerfContext({GET_X_LPARAM(l), GET_Y_LPARAM(l)});
            return 0;
        case WM_ENDSESSION:
            if (w) { SaveSettings(); Sample(); HistorySave(); }
            return 0;
        case WM_DESTROY:
            KillTimer(h, ID_TIMER);
            SaveSettings();
            KillTimer(h, 3);
            TrayRemove();
            Sample();
            HistorySave();
            PerfShutdown();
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
    SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
    typedef BOOL(WINAPI * FnDpi)(HANDLE);
    FnDpi setDpi = (FnDpi)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (setDpi) setDpi((HANDLE)-4);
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
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.hIcon = icon; wc.hIconSm = icon;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = nullptr;
    wc.lpszClassName = L"TaskMgrDarkWnd";
    RegisterClassExW(&wc);

    HWND hw = CreateWindowExW(0, wc.lpszClassName, L"Task Manager", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                              CW_USEDEFAULT, CW_USEDEFAULT, S(880), S(640), nullptr, nullptr, hi, nullptr);
    if (!hw) return 1;
    LoadSettings();
    ShowWindow(hw, nShow);
    g_taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated");
    ChangeWindowMessageFilterEx(hw, g_taskbarMsg, MSGFLT_ALLOW, nullptr);
    TrayUpdate(true);
    SetTimer(hw, 3, 1000, nullptr);
    UpdateWindow(hw);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
