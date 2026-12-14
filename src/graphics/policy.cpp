#include "policy.h"
#include <windows.h>
#include <bcrypt.h>
#include <softpub.h>
#include <wintrust.h>
#include <fstream>
#include <vector>
#include <set>
#include <memory>
#pragma comment(lib, "bcrypt")
#pragma comment(lib, "wintrust")
#pragma comment(lib, "crypt32")
#pragma comment(lib, "version")

namespace rrxx::graphics {
namespace fs = std::filesystem;

Choice resolve(Request r, Adapter a, Inventory files) {
    if (r.mode != Mode::Dlaa || !a.capable || a.vendor != 0x10de || !files.base)
        return {Mode::Off, Model::None, "Stock graphics"};
    if (!r.nr) return {r.mode, Model::None, "DLAA"};
    if (a.device == 0x2684 && files.fp16) return {r.mode, Model::Fp16, "FP16"};
    if (a.device == 0x2b85 && files.signedModel) return {r.mode, Model::Signed, "Signed"};
    if (a.device == 0x2684) return {r.mode, Model::None, "DLAA only. RTX 4090 requires FP16."};
    if (a.device == 0x2b85) return {r.mode, Model::None, "DLAA only. RTX 5090 requires NVIDIA-signed 310.9.16."};
    return {r.mode, Model::None, "DLAA only. DLSS 5 unavailable on this GPU."};
}

std::string digest(const fs::path& path) {
    std::ifstream f(path, std::ios::binary);
    BCRYPT_HASH_HANDLE hash{};
    if (!f || BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr,0,nullptr,0,0)) return {};
    std::vector<BYTE> buf(1024*1024);
    bool ok = true;
    while (f.read(reinterpret_cast<char*>(buf.data()),buf.size()) || f.gcount()) {
        if (BCryptHashData(hash,buf.data(),ULONG(f.gcount()),0)) { ok = false; break; }
    }
    BYTE bytes[32];
    ok = ok && f.eof() && !f.bad() && !BCryptFinishHash(hash,bytes,sizeof bytes,0);
    BCryptDestroyHash(hash);
    std::string result;
    if (ok) for (BYTE b : bytes) {
        constexpr char hex[] = "0123456789ABCDEF";
        result += hex[b >> 4];
        result += hex[b & 15];
    }
    return result;
}

bool neuralProduct(const fs::path& p) {
    DWORD size = GetFileVersionInfoSizeW(p.c_str(),nullptr);
    if (!size) return false;
    std::vector<BYTE> data(size);
    VS_FIXEDFILEINFO* v{};
    UINT len{};
    if (!GetFileVersionInfoW(p.c_str(),0,size,data.data()) ||
        !VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&v),&len) ||
        len < sizeof(*v) || v->dwFileVersionMS != MAKELONG(9,310) ||
        HIWORD(v->dwFileVersionLS) != 16) return false;
    struct Translation { WORD lang, code; };
    Translation* t{};
    if (!VerQueryValueW(data.data(),L"\\VarFileInfo\\Translation",reinterpret_cast<void**>(&t),&len)
        || len < sizeof(*t)) return false;
    wchar_t key[96]{};
    swprintf_s(key,L"\\StringFileInfo\\%04x%04x\\ProductName",t->lang,t->code);
    wchar_t* product{};
    return VerQueryValueW(data.data(),key,reinterpret_cast<void**>(&product),&len) &&
           len && std::wstring_view(product,len-1)==L"NVIDIA DLSSNR";
}

static bool signedRuntime(const fs::path& p) {
    if (!neuralProduct(p)) return false;
    WINTRUST_FILE_INFO file{sizeof(file),p.c_str()};
    WINTRUST_DATA t{sizeof(t)};
    t.dwUIChoice = WTD_UI_NONE;
    t.dwUnionChoice = WTD_CHOICE_FILE;
    t.pFile = &file;
    t.dwStateAction = WTD_STATEACTION_VERIFY;
    t.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL;
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    bool valid = false;
    if (!WinVerifyTrust(nullptr,&policy,&t)) {
        auto provider = WTHelperProvDataFromStateData(t.hWVTStateData);
        auto signer = provider ? WTHelperGetProvSignerFromChain(provider,0,FALSE,0) : nullptr;
        if (signer && signer->csCertChain) {
            wchar_t name[256]{};
            CertGetNameStringW(signer->pasCertChain->pCert,CERT_NAME_SIMPLE_DISPLAY_TYPE,0,nullptr,name,256);
            valid = !_wcsicmp(name,L"NVIDIA Corporation");
        }
    }
    t.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(nullptr,&policy,&t);
    return valid;
}

bool validModel(const fs::path& path, Model model, const std::string& expected) {
    if (expected.size()!=64 || digest(path)!=expected) return false;
    return model==Model::Fp16 ? expected==fp16Hash : model==Model::Signed && signedRuntime(path);
}

Inventory inspect(const fs::path& root) {
    Inventory result{};
    std::ifstream manifest(root / "manifest.txt");
    std::set<fs::path> verified;
    std::string line;
    while (std::getline(manifest,line)) {
        if (line.size() < 66 || line[64] != ' ') return {};
        auto name = fs::u8path(line.substr(65));
        if (name.has_root_path() || name != name.lexically_normal() ||
            *name.begin() == ".." || !verified.insert(name).second) return {};
        auto path = root / name;
        if (digest(path) != line.substr(0,64)) return {};
    }
    for (auto f : {"client/ReShade64.dll","client/rrxx_graphics.addon64","client/ReShade.ini",
                   "client/ReShadePreset.ini","host/dlss5-feed-host64.exe","host/dxgi.dll",
                   "host/OptiScaler.ini","host/winmm.dll","host/nvngx_dlss.dll"})
        if (!verified.contains(f)) return {};
    for (auto sub : {"client","host"})
        for (auto& e : fs::recursive_directory_iterator(root / sub)) {
            if (GetFileAttributesW(e.path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) return {};
            if (e.is_regular_file() && !verified.contains(e.path().lexically_relative(root))) return {};
        }
    result.base = true;
    result.fp16 = digest(root/"models/fp16/nvngx_dlssnr.dll") == fp16Hash;
    auto signedPath = root/"models/nvngx_dlssnr.dll";
    result.signedModel = signedRuntime(signedPath);
    if (result.signedModel) result.signedDigest = digest(signedPath);
    return result;
}
}
