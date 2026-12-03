#pragma once
#include "shader_cache.hpp"
#include <ostream>
#include <string>
#include <vector>

// Isolated on-disk cache test: no user cache files are touched.
namespace shader_cache_tests {
inline int run(std::ostream& log) {
    std::string compilerIdentity;
    if (!shadercache::detail::compilerIdentity(compilerIdentity)) {
        log << "SHADER_CACHE_TEST=SKIP REASON=COMPILER_IDENTITY_UNAVAILABLE\n"; return 0;
    }
    wchar_t tmp[MAX_PATH + 1] = {}, name[MAX_PATH + 1] = {};
    if (!GetTempPathW(MAX_PATH, tmp) || !GetTempFileNameW(tmp, L"fsc", 0, name)) {
        log << "SHADER_CACHE_TEST=SKIP REASON=TEMP_PATH_UNAVAILABLE\n"; return 0;
    }
    DeleteFileW(name);
    if (!CreateDirectoryW(name, nullptr)) {
        log << "SHADER_CACHE_TEST=SKIP REASON=TEMP_DIR_UNAVAILABLE\n"; return 0;
    }
    std::wstring dir(name);
    const std::wstring probe = dir + L"\\write-probe.tmp";
    HANDLE probeFile = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr,
                                   CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (probeFile == INVALID_HANDLE_VALUE) {
        RemoveDirectoryW(dir.c_str());
        log << "SHADER_CACHE_TEST=SKIP REASON=TEMP_DIR_UNWRITABLE\n"; return 0;
    }
    CloseHandle(probeFile);
    DeleteFileW(probe.c_str());
    DWORD n = GetEnvironmentVariableW(L"FRAKTAL_SHADER_CACHE_DIR", nullptr, 0);
    bool hadOriginal = n != 0;
    std::vector<wchar_t> saved(n ? n : 1);
    if (hadOriginal) GetEnvironmentVariableW(L"FRAKTAL_SHADER_CACHE_DIR", saved.data(), n);
    if (!SetEnvironmentVariableW(L"FRAKTAL_SHADER_CACHE_DIR", dir.c_str())) {
        RemoveDirectoryW(dir.c_str());
        log << "SHADER_CACHE_TEST=SKIP REASON=ENVIRONMENT_UNAVAILABLE\n"; return 0;
    }
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL wanted = D3D_FEATURE_LEVEL_11_0, got{};
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                  &wanted, 1, D3D11_SDK_VERSION, &device, &got, &context);
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        if (!ok) { ++failures; log << "SHADER_CACHE_TEST_FAIL=" << label << '\n'; }
    };
    const char* source = "[numthreads(1,1,1)] void main(uint3 id:SV_DispatchThreadID) {}";
    const char* changed = "[numthreads(1,1,1)] void main(uint3 id:SV_DispatchThreadID) { uint v=id.x; }";
    const UINT flags = D3DCOMPILE_OPTIMIZATION_LEVEL3;
    auto invoke = [&](const char* src, UINT f, shadercache::Result& result) {
        ID3D11ComputeShader* shader = nullptr; std::string error;
        const HRESULT r = shadercache::create(device, src, "cache_test", "main", f, &shader, error, &result);
        if (shader) shader->Release();
        if (FAILED(r)) log << "SHADER_CACHE_TEST_ERROR=" << error << '\n';
        return SUCCEEDED(r);
    };
    if (SUCCEEDED(hr) && device) {
        shadercache::Result a, b, c, d, e, f;
        check(invoke(source, flags, a) && a.compiled && !a.cacheHit, "COLD_COMPILE");
        check(invoke(source, flags, b) && b.cacheHit && !b.compiled, "WARM_HIT");
        WIN32_FIND_DATAW found{};
        HANDLE scan = FindFirstFileW((dir + L"\\*.dxbc").c_str(), &found);
        bool damaged = false;
        if (scan != INVALID_HANDLE_VALUE) {
            HANDLE file = CreateFileW((dir + L"\\" + found.cFileName).c_str(), GENERIC_WRITE, 0,
                                      nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file != INVALID_HANDLE_VALUE) { CloseHandle(file); damaged = true; }
            FindClose(scan);
        }
        check(damaged && invoke(source, flags, c) && c.compiled && !c.cacheHit, "CORRUPT_RECOMPILE");
        check(invoke(source, flags, d) && d.cacheHit && !d.compiled, "REPAIRED_HIT");
        check(invoke(changed, flags, e) && e.compiled && !e.cacheHit, "SOURCE_INVALIDATION");
        check(invoke(source, D3DCOMPILE_DEBUG, f) && f.compiled && !f.cacheHit, "FLAGS_INVALIDATION");
        const std::wstring unavailable = dir + L"\\missing-parent\\child";
        SetEnvironmentVariableW(L"FRAKTAL_SHADER_CACHE_DIR", unavailable.c_str());
        shadercache::Result g, h;
        check(invoke(source, flags, g) && g.compiled && !g.cacheHit &&
              invoke(source, flags, h) && h.compiled && !h.cacheHit, "UNAVAILABLE_FALLBACK");
    } else { check(false, "DEVICE"); }
    if (context) context->Release();
    if (device) device->Release();
    SetEnvironmentVariableW(L"FRAKTAL_SHADER_CACHE_DIR", hadOriginal ? saved.data() : nullptr);
    WIN32_FIND_DATAW found{};
    HANDLE scan = FindFirstFileW((dir + L"\\*").c_str(), &found);
    if (scan != INVALID_HANDLE_VALUE) {
        do {
            if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteFileW((dir + L"\\" + found.cFileName).c_str());
        } while (FindNextFileW(scan, &found));
        FindClose(scan);
    }
    RemoveDirectoryW(dir.c_str());
    log << "SHADER_CACHE_TEST=" << (failures ? "FAIL" : "PASS") << '\n';
    return failures ? 1 : 0;
}
}
