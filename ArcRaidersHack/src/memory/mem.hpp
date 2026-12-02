// mem.hpp — ArcRaiders-Win64-Shipping.exe | External | Windows 11 | MSVC C++17
// NtReadVirtualMemory direct syscall (bypasses BE's ntdll hook on ReadProcessMemory)
// Handle via NtGetNextProcess (avoids monitored OpenProcess patterns)
#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <vector>
#include <string>

namespace mem {

// ── syscall stub ─────────────────────────────────────────────────────────────
// Hell's Gate: resolve SSN from ntdll bytes at runtime
inline uint16_t resolve_ssn(const char* fn_name) {
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    auto fn = reinterpret_cast<uint8_t*>(GetProcAddress(ntdll, fn_name));
    if (!fn) return 0;
    // If BE patched first byte with jmp, walk halos-gate style
    for (int i = 0; i < 32; ++i) {
        if (fn[i] == 0x4C && fn[i+1] == 0x8B && fn[i+2] == 0xD1) { // mov r10, rcx
            if (fn[i+3] == 0xB8)                                      // mov eax, ssn
                return *reinterpret_cast<uint16_t*>(&fn[i+4]);
        }
    }
    return 0;
}

// Runtime stub: allocate executable memory, write syscall sequence
// Layout: 4c8bd1 b8[ssn16]0000 0f05 c3
inline void* make_stub(uint16_t ssn) {
    static uint8_t tmpl[] = {
        0x4C,0x8B,0xD1,          // mov r10, rcx
        0xB8,0x00,0x00,0x00,0x00, // mov eax, ssn (patched below)
        0x0F,0x05,                // syscall
        0xC3                      // ret
    };
    *reinterpret_cast<uint16_t*>(&tmpl[4]) = ssn;
    void* buf = VirtualAlloc(nullptr, sizeof(tmpl), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(buf, tmpl, sizeof(tmpl));
    return buf;
}

// NtReadVirtualMemory signature
using NtRVMFn = NTSTATUS(NTAPI*)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
using NtWVMFn = NTSTATUS(NTAPI*)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
using NtGNPFn = NTSTATUS(NTAPI*)(HANDLE, ACCESS_MASK, HANDLE*);

inline NtRVMFn g_NtRVM = nullptr;
inline NtWVMFn g_NtWVM = nullptr;
inline NtGNPFn g_NtGNP = nullptr;
inline HANDLE  g_proc  = nullptr;

inline void init_syscalls() {
    g_NtRVM = reinterpret_cast<NtRVMFn>(make_stub(resolve_ssn("NtReadVirtualMemory")));
    g_NtWVM = reinterpret_cast<NtWVMFn>(make_stub(resolve_ssn("NtWriteVirtualMemory")));
    g_NtGNP = reinterpret_cast<NtGNPFn>(make_stub(resolve_ssn("NtGetNextProcess")));
}

// ── process attach ────────────────────────────────────────────────────────────
inline DWORD find_pid(const wchar_t* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W pe{ sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (!_wcsicmp(pe.szExeFile, name)) { pid = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

// Use NtGetNextProcess to avoid OpenProcess(PROCESS_ALL_ACCESS) pattern
inline bool attach(const wchar_t* target_name) {
    if (!g_NtGNP) init_syscalls();
    DWORD target_pid = find_pid(target_name);
    if (!target_pid) return false;

    HANDLE cur = nullptr;
    while (g_NtGNP(cur, PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, &cur) == 0) {
        if (GetProcessId(cur) == target_pid) {
            g_proc = cur;
            return true;
        }
    }
    return false;
}

// ── read / write ──────────────────────────────────────────────────────────────
template<typename T>
T read(uintptr_t addr) {
    T val{};
    g_NtRVM(g_proc, reinterpret_cast<PVOID>(addr), &val, sizeof(T), nullptr);
    return val;
}

template<typename T>
bool write(uintptr_t addr, const T& val) {
    return g_NtWVM(g_proc, reinterpret_cast<PVOID>(addr), const_cast<T*>(&val), sizeof(T), nullptr) == 0;
}

inline std::vector<uint8_t> read_buf(uintptr_t addr, size_t size) {
    std::vector<uint8_t> buf(size);
    g_NtRVM(g_proc, reinterpret_cast<PVOID>(addr), buf.data(), size, nullptr);
    return buf;
}

inline std::string read_str(uintptr_t addr, size_t max = 64) {
    char buf[256]{};
    g_NtRVM(g_proc, reinterpret_cast<PVOID>(addr), buf, min(max, sizeof(buf)-1), nullptr);
    return std::string(buf);
}

// ── module base ───────────────────────────────────────────────────────────────
inline uintptr_t get_base(DWORD pid, const wchar_t* mod_name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    MODULEENTRY32W me{ sizeof(me) };
    uintptr_t base = 0;
    if (Module32FirstW(snap, &me)) {
        do {
            if (!_wcsicmp(me.szModule, mod_name)) { base = reinterpret_cast<uintptr_t>(me.modBaseAddr); break; }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return base;
}

// ── pattern scan (remote) ─────────────────────────────────────────────────────
struct PatternByte { uint8_t val; bool wild; };

inline std::vector<PatternByte> parse_pattern(const char* pattern) {
    std::vector<PatternByte> result;
    for (const char* p = pattern; *p; ) {
        while (*p == ' ') ++p;
        if (!*p) break;
        if (*p == '?') {
            result.push_back({0, true});
            ++p; if (*p == '?') ++p;
        } else {
            uint8_t b = static_cast<uint8_t>(strtol(p, const_cast<char**>(&p), 16));
            result.push_back({b, false});
        }
    }
    return result;
}

inline uintptr_t scan(uintptr_t base, size_t region_size, const char* pattern) {
    auto pat = parse_pattern(pattern);
    constexpr size_t CHUNK = 0x10000;
    std::vector<uint8_t> buf(CHUNK);

    for (size_t off = 0; off < region_size; off += CHUNK) {
        size_t to_read = min(CHUNK, region_size - off);
        SIZE_T got = 0;
        g_NtRVM(g_proc, reinterpret_cast<PVOID>(base + off), buf.data(), to_read, &got);
        if (!got) continue;

        for (size_t i = 0; i + pat.size() <= got; ++i) {
            bool ok = true;
            for (size_t j = 0; j < pat.size(); ++j) {
                if (!pat[j].wild && buf[i+j] != pat[j].val) { ok = false; break; }
            }
            if (ok) return base + off + i;
        }
    }
    return 0;
}

// resolve relative offset after pattern: addr + 3 + read_i32(addr+3)  (lea/mov rip-rel)
inline uintptr_t rip_rel(uintptr_t addr, int offset_to_rel = 3, int instr_size = 7) {
    int32_t rel = read<int32_t>(addr + offset_to_rel);
    return addr + instr_size + rel;
}

} // namespace mem
