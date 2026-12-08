#include "InfoSistema.h"

#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <dxgi1_4.h>
#include <vector>

#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "advapi32.lib")

namespace {
std::string aUtf8(const wchar_t* w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1) return std::string();
    std::string s(n - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
    return s;
}

unsigned long long aU64(const FILETIME& f) {
    return (static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime;
}
}

InfoSistema::InfoSistema() {
    leerEstatico();
    leerGpu();
    FILETIME i, k, u;
    if (GetSystemTimes(&i, &k, &u)) { idleAnt_ = aU64(i); kernelAnt_ = aU64(k); userAnt_ = aU64(u); }
    actualizar();
}

InfoSistema::~InfoSistema() {
    if (adaptador_) static_cast<IDXGIAdapter1*>(adaptador_)->Release();
}

void InfoSistema::leerEstatico() {
    // Nombre del procesador (registro de Windows).
    char buf[256];
    DWORD tam = sizeof(buf);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                     "ProcessorNameString", RRF_RT_REG_SZ, nullptr, buf, &tam) == ERROR_SUCCESS) {
        std::string s(buf);
        std::size_t p = s.find_first_not_of(' ');
        info_.cpuNombre = (p == std::string::npos) ? s : s.substr(p);
    }

    // Núcleos físicos.
    DWORD len = 0;
    GetLogicalProcessorInformation(nullptr, &len);
    if (len > 0) {
        std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> v(len / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION));
        if (GetLogicalProcessorInformation(v.data(), &len))
            for (const auto& e : v)
                if (e.Relationship == RelationProcessorCore) ++info_.nucleos;
    }

    // Procesadores lógicos (hilos de hardware).
    info_.logicos = static_cast<int>(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    if (info_.logicos == 0) {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        info_.logicos = static_cast<int>(si.dwNumberOfProcessors);
    }
}

void InfoSistema::leerGpu() {
    IDXGIFactory1* fab = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&fab)))) return;

    SIZE_T mejorVram = 0;
    IDXGIAdapter1* ad = nullptr;
    for (UINT i = 0; fab->EnumAdapters1(i, &ad) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 d;
        ad->GetDesc1(&d);
        bool software = (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
        bool mejor = !software && (adaptador_ == nullptr || d.DedicatedVideoMemory > mejorVram);
        if (mejor) {
            if (adaptador_) static_cast<IDXGIAdapter1*>(adaptador_)->Release();
            adaptador_ = ad;                       // conservamos la referencia
            mejorVram = d.DedicatedVideoMemory;
            info_.gpuNombre = aUtf8(d.Description);
            info_.vramTotalMB = static_cast<double>(d.DedicatedVideoMemory) / (1024.0 * 1024.0);
        } else {
            ad->Release();
        }
    }
    fab->Release();
}

void InfoSistema::actualizar() {
    // Uso de CPU global (diferencia entre dos lecturas).
    FILETIME i, k, u;
    if (GetSystemTimes(&i, &k, &u)) {
        unsigned long long idle = aU64(i), kern = aU64(k), user = aU64(u);
        unsigned long long dIdle = idle - idleAnt_;
        unsigned long long dTotal = (kern - kernelAnt_) + (user - userAnt_);   // kernel incluye idle
        if (dTotal > 0) info_.cpuUso = 100.0 * static_cast<double>(dTotal - dIdle) / static_cast<double>(dTotal);
        idleAnt_ = idle; kernelAnt_ = kern; userAnt_ = user;
    }

    // RAM.
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        const double gb = 1024.0 * 1024.0 * 1024.0;
        info_.ramTotalGB = ms.ullTotalPhys / gb;
        info_.ramUsoGB = (ms.ullTotalPhys - ms.ullAvailPhys) / gb;
        info_.ramPct = static_cast<int>(ms.dwMemoryLoad);
    }

    // Disco C:
    ULARGE_INTEGER libre, total, libreTotal;
    if (GetDiskFreeSpaceExA("C:\\", &libre, &total, &libreTotal)) {
        const double gb = 1024.0 * 1024.0 * 1024.0;
        info_.discoTotalGB = total.QuadPart / gb;
        info_.discoLibreGB = libre.QuadPart / gb;
    }

    // Procesos e hilos del sistema (y los de este programa).
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);
        int np = 0, nh = 0, mios = 0;
        DWORD pid = GetCurrentProcessId();
        if (Process32First(snap, &pe)) {
            do {
                ++np;
                nh += static_cast<int>(pe.cntThreads);
                if (pe.th32ProcessID == pid) mios = static_cast<int>(pe.cntThreads);
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        info_.procesos = np;
        info_.hilosSistema = nh;
        info_.hilosProceso = mios;
    }

    // Memoria de este programa.
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        info_.memProcesoMB = static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);

    // VRAM que usa esta aplicación (DXGI solo informa del proceso que consulta).
    if (adaptador_) {
        IDXGIAdapter3* a3 = nullptr;
        if (SUCCEEDED(static_cast<IDXGIAdapter1*>(adaptador_)->QueryInterface(__uuidof(IDXGIAdapter3),
                                                                             reinterpret_cast<void**>(&a3)))) {
            DXGI_QUERY_VIDEO_MEMORY_INFO vi;
            if (SUCCEEDED(a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &vi)))
                info_.vramAppMB = static_cast<double>(vi.CurrentUsage) / (1024.0 * 1024.0);
            a3->Release();
        }
    }
}
