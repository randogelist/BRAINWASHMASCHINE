#pragma once
// Persistent D3DCompiler bytecode cache. Failure to access the cache is never
// fatal: the shader is compiled normally and validated by the D3D11 device.
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <iostream>
#include <string>
#include <vector>

namespace shadercache {
struct Result { bool cacheHit=false, cacheRejected=false, compiled=false; };
namespace detail {
constexpr std::uint32_t maxIdentity=8u*1024u*1024u, maxBlob=32u*1024u*1024u;
inline std::uint64_t hash(const void* p, size_t n, std::uint64_t h=14695981039346656037ull) {
    const auto* b=static_cast<const unsigned char*>(p);
    for(size_t i=0;i<n;++i) { h^=b[i]; h*=1099511628211ull; }
    return h;
}
inline void field(std::string& out,const void* data,size_t n) {
    const auto len=static_cast<std::uint64_t>(n);
    out.append(reinterpret_cast<const char*>(&len),sizeof(len));
    out.append(static_cast<const char*>(data),n);
}
inline void field(std::string& out,const char* s) { field(out,s,std::strlen(s)); }
inline bool compilerIdentity(std::string& id) {
    // Compute once: hashing the actual loaded compiler file prevents stale
    // bytecode if a DLL is replaced while retaining its name or timestamp.
    static const std::string compiler=[]() -> std::string {
        std::string value;
        HMODULE module=nullptr;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&D3DCompile),&module)) return {};
        // A linker can expose an executable import thunk rather than the
        // compiler function address. In that case, use the DLL only when a
        // single loaded, known compiler module exports D3DCompile.
        if(GetProcAddress(module,"D3DCompile") != reinterpret_cast<FARPROC>(&D3DCompile)) {
            HMODULE found=nullptr;
            for(int version=33;version<=47;++version) {
                wchar_t name[40]; swprintf(name,40,L"d3dcompiler_%d.dll",version);
                HMODULE candidate=GetModuleHandleW(name);
                if(candidate&&GetProcAddress(candidate,"D3DCompile")) {
                    if(found&&found!=candidate)return {};
                    found=candidate;
                }
            }
            HMODULE generic=GetModuleHandleW(L"d3dcompiler.dll");
            if(generic&&GetProcAddress(generic,"D3DCompile")) {
                if(found&&found!=generic)return {};
                found=generic;
            }
            if(!found)return {};
            module=found;
        }
        std::vector<wchar_t> path(32768);
        DWORD n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
        if(!n||n>=path.size()) return {};
        HANDLE f=CreateFileW(path.data(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return {};
        BY_HANDLE_FILE_INFORMATION before{},after{};
        bool ok=GetFileInformationByHandle(f,&before)!=0;
        unsigned char buf[65536]; DWORD got=0;
        std::uint64_t digest=14695981039346656037ull, total=0;
        while(ok) {
            if(!ReadFile(f,buf,sizeof(buf),&got,nullptr)) { ok=false; break; }
            if(!got)break;
            digest=hash(buf,got,digest); total+=got;
        }
        ok=ok&&GetFileInformationByHandle(f,&after)&&
            before.nFileSizeHigh==after.nFileSizeHigh&&before.nFileSizeLow==after.nFileSizeLow&&
            before.ftLastWriteTime.dwLowDateTime==after.ftLastWriteTime.dwLowDateTime&&
            before.ftLastWriteTime.dwHighDateTime==after.ftLastWriteTime.dwHighDateTime&&
            total==((std::uint64_t(before.nFileSizeHigh)<<32)|before.nFileSizeLow);
        CloseHandle(f);
        if(!ok)return {};
        field(value,path.data(),size_t(n)*sizeof(wchar_t));
        field(value,&total,sizeof(total)); field(value,&digest,sizeof(digest));
        return value;
    }();
    if(compiler.empty())return false;
    field(id,compiler.data(),compiler.size());
    return true;
}
inline std::wstring env(const wchar_t* name) {
    DWORD n=GetEnvironmentVariableW(name,nullptr,0);
    if(!n||n>32767) return {};
    std::vector<wchar_t> buffer(n);
    DWORD got=GetEnvironmentVariableW(name,buffer.data(),n);
    return got&&got<n?std::wstring(buffer.data(),got):std::wstring();
}
inline bool directory(const std::wstring& p) {
    return CreateDirectoryW(p.c_str(),nullptr)||GetLastError()==ERROR_ALREADY_EXISTS;
}
inline std::wstring root() {
    auto override=env(L"FRAKTAL_SHADER_CACHE_DIR");
    if(!override.empty()) return directory(override)?override:std::wstring();
    auto base=env(L"LOCALAPPDATA");
    if(base.empty()) return {};
    base+=L"\\Fraktalfaktur"; if(!directory(base)) return {};
    base+=L"\\ShaderCache"; if(!directory(base)) return {};
    base+=L"\\v1"; return directory(base)?base:std::wstring();
}
inline std::wstring filename(const std::string& identity) {
    auto dir=root(); if(dir.empty()) return {};
    wchar_t suffix[32];
    swprintf(suffix,32,L"%016llx.dxbc",static_cast<unsigned long long>(hash(identity.data(),identity.size())));
    return dir+L"\\"+suffix;
}
struct Header { char magic[8]; std::uint32_t identitySize,blobSize; std::uint64_t blobHash; };
inline bool readAll(HANDLE f,void* ptr,DWORD n) {
    DWORD done=0; return ReadFile(f,ptr,n,&done,nullptr)&&done==n;
}
inline bool writeAll(HANDLE f,const void* ptr,DWORD n) {
    DWORD done=0; return WriteFile(f,ptr,n,&done,nullptr)&&done==n;
}
inline bool load(const std::wstring& name,const std::string& identity,std::vector<unsigned char>& blob) {
    HANDLE f=CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    Header h{}; LARGE_INTEGER size{};
    bool ok=GetFileSizeEx(f,&size)&&readAll(f,&h,sizeof(h))&&
        std::memcmp(h.magic,"FRKDXB1",8)==0&&h.identitySize<=maxIdentity&&h.blobSize>0&&h.blobSize<=maxBlob&&
        h.identitySize==identity.size()&&size.QuadPart==static_cast<LONGLONG>(sizeof(h))+h.identitySize+h.blobSize;
    if(ok) {
        std::string actual(h.identitySize,'\0'); blob.resize(h.blobSize);
        ok=readAll(f,&actual[0],h.identitySize)&&actual==identity&&readAll(f,blob.data(),h.blobSize)&&
           hash(blob.data(),blob.size())==h.blobHash;
    }
    CloseHandle(f); if(!ok)blob.clear(); return ok;
}
inline void save(const std::wstring& name,const std::string& identity,const void* blob,size_t size) {
    if(name.empty()||identity.size()>maxIdentity||!size||size>maxBlob)return;
    Header h{}; std::memcpy(h.magic,"FRKDXB1",8); h.identitySize=static_cast<std::uint32_t>(identity.size());
    h.blobSize=static_cast<std::uint32_t>(size); h.blobHash=hash(blob,size);
    static std::atomic<unsigned long> seq{0};
    wchar_t suffix[96]; swprintf(suffix,96,L".%lu.%lu.%lu.tmp",GetCurrentProcessId(),GetCurrentThreadId(),++seq);
    auto temp=name+suffix;
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return;
    bool ok=writeAll(f,&h,sizeof(h))&&writeAll(f,identity.data(),h.identitySize)&&writeAll(f,blob,h.blobSize);
    if(!CloseHandle(f))ok=false;
    if(ok)ok=MoveFileExW(temp.c_str(),name.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok)DeleteFileW(temp.c_str());
}
} // namespace detail

// WORKFLOW[WF06] See workflow/worker_entry.hpp. Keep specialization source,
// entry, target, flags and compiler identity in the bytecode identity. A cache
// hit still requires device validation and does not establish numerical parity.
inline HRESULT create(ID3D11Device* device,const char* source,const char* sourceName,const char* entry,
                      UINT flags,ID3D11ComputeShader** out,std::string& error,Result* result=nullptr) {
    if(result)*result={};
    if(!device||!source||!sourceName||!entry||!out)return E_INVALIDARG;
    *out=nullptr; error.clear();
    std::string identity; std::wstring path;
    try {
        detail::field(identity,"Fraktalfaktur DXBC cache v1");
        detail::field(identity,source); detail::field(identity,sourceName); detail::field(identity,entry);
        detail::field(identity,"cs_5_0"); detail::field(identity,&flags,sizeof(flags));
        if(identity.size()<=detail::maxIdentity&&detail::compilerIdentity(identity)) path=detail::filename(identity);
        std::vector<unsigned char> blob;
        if(!path.empty()&&detail::load(path,identity,blob)) {
            HRESULT hr=device->CreateComputeShader(blob.data(),blob.size(),nullptr,out);
            if(SUCCEEDED(hr)) {
                if(result)result->cacheHit=true;
                std::cout<<"SHADER_CACHE=HIT SHADER="<<sourceName<<" ENTRY="<<entry<<std::endl;
                return hr;
            }
            if(result)result->cacheRejected=true;
            *out=nullptr;
            std::cout<<"SHADER_CACHE=REJECTED SHADER="<<sourceName<<" ENTRY="<<entry<<std::endl;
        }
    } catch(...) { path.clear(); }
    std::cout<<"SHADER_CACHE=COMPILE SHADER="<<sourceName<<" ENTRY="<<entry<<std::endl;
    if(result)result->compiled=true;
    ID3DBlob *blob=nullptr,*errors=nullptr;
    HRESULT hr=D3DCompile(source,std::strlen(source),sourceName,nullptr,nullptr,entry,"cs_5_0",flags,0,&blob,&errors);
    if(FAILED(hr)) {
        try { error=errors?std::string(static_cast<const char*>(errors->GetBufferPointer()),errors->GetBufferSize()):"No compiler diagnostic returned"; } catch(...) {}
        if(errors)errors->Release(); if(blob)blob->Release(); return hr;
    }
    if(errors)errors->Release();
    hr=device->CreateComputeShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,out);
    if(SUCCEEDED(hr)) { try { detail::save(path,identity,blob->GetBufferPointer(),blob->GetBufferSize()); } catch(...) {} }
    else { try { error="CreateComputeShader failed"; } catch(...) {} }
    blob->Release(); return hr;
}
} // namespace shadercache
