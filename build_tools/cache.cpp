// WORKFLOW[WF07]: portable content keys and artifact receipts. No renderer or GPU dependency.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace buildcache {
namespace fs = std::filesystem;

class Sha256 {
    std::array<std::uint32_t, 8> state_{{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19}};
    std::array<unsigned char, 64> block_{};
    std::uint64_t bytes_ = 0;
    std::size_t used_ = 0;
    static std::uint32_t rotate(std::uint32_t n, unsigned r) { return (n >> r) | (n << (32-r)); }
    void transform() {
        static constexpr std::uint32_t k[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        std::uint32_t w[64]{};
        for (unsigned i=0;i<16;++i)
            w[i]=(std::uint32_t(block_[4*i])<<24)|(std::uint32_t(block_[4*i+1])<<16)|
                 (std::uint32_t(block_[4*i+2])<<8)|block_[4*i+3];
        for (unsigned i=16;i<64;++i) {
            const auto a=rotate(w[i-15],7)^rotate(w[i-15],18)^(w[i-15]>>3);
            const auto b=rotate(w[i-2],17)^rotate(w[i-2],19)^(w[i-2]>>10);
            w[i]=w[i-16]+a+w[i-7]+b;
        }
        auto a=state_[0],b=state_[1],c=state_[2],d=state_[3];
        auto e=state_[4],f=state_[5],g=state_[6],h=state_[7];
        for (unsigned i=0;i<64;++i) {
            const auto s1=rotate(e,6)^rotate(e,11)^rotate(e,25);
            const auto t1=h+s1+((e&f)^(~e&g))+k[i]+w[i];
            const auto s0=rotate(a,2)^rotate(a,13)^rotate(a,22);
            const auto t2=s0+((a&b)^(a&c)^(b&c));
            h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
        }
        state_[0]+=a;state_[1]+=b;state_[2]+=c;state_[3]+=d;
        state_[4]+=e;state_[5]+=f;state_[6]+=g;state_[7]+=h;
    }
public:
    void update(const char* data, std::size_t size) {
        bytes_ += size;
        while (size) {
            const auto n=std::min(size,block_.size()-used_);
            std::copy_n(reinterpret_cast<const unsigned char*>(data),n,block_.begin()+used_);
            used_+=n;data+=n;size-=n;
            if (used_==block_.size()) { transform();used_=0; }
        }
    }
    void update(const std::string& text) { update(text.data(),text.size()); }
    std::string finish() {
        const std::uint64_t bits=bytes_*8;
        block_[used_++]=0x80;
        if (used_>56) { std::fill(block_.begin()+used_,block_.end(),0);transform();used_=0; }
        std::fill(block_.begin()+used_,block_.begin()+56,0);
        for (unsigned i=0;i<8;++i) block_[63-i]=static_cast<unsigned char>(bits>>(8*i));
        transform();
        std::ostringstream out;
        out<<std::hex<<std::setfill('0');
        for (auto n:state_) out<<std::setw(8)<<n;
        return out.str();
    }
};

std::string digest(const std::string& text) { Sha256 h;h.update(text);return h.finish(); }

std::string fileDigest(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    if (!in) throw std::runtime_error("FILE_UNREADABLE="+path.string());
    Sha256 hash;
    std::array<char,65536> buffer{};
    while (in) {
        in.read(buffer.data(),buffer.size());
        hash.update(buffer.data(),static_cast<std::size_t>(in.gcount()));
    }
    if (!in.eof()) throw std::runtime_error("FILE_READ_ERROR="+path.string());
    return hash.finish();
}

void field(Sha256& hash, const std::string& name, const std::string& value) {
    hash.update(std::to_string(name.size())+":"+name+std::to_string(value.size())+":"+value);
}
void file(Sha256& hash, const std::string& name, const fs::path& path) {
    field(hash,name,fileDigest(path));
}
fs::path resolveProgram(const std::string& name) {
    const fs::path direct(name);
    if (fs::is_regular_file(direct)) return fs::canonical(direct);
    const char* value=std::getenv("PATH");
    std::istringstream paths(value?value:"");
    std::string directory;
#ifdef _WIN32
    constexpr char separator=';';
#else
    constexpr char separator=':';
#endif
    while (std::getline(paths,directory,separator)) {
        if (directory.size()>1 && directory.front()=='"' && directory.back()=='"')
            directory=directory.substr(1,directory.size()-2);
        auto candidate=fs::path(directory)/name;
        if (fs::is_regular_file(candidate)) return fs::canonical(candidate);
#ifdef _WIN32
        candidate+=L".exe";
        if (fs::is_regular_file(candidate)) return fs::canonical(candidate);
#endif
    }
    throw std::runtime_error("COMPILER_COMPONENT_MISSING="+name);
}
void toolchain(Sha256& hash, const fs::path& compiler, const fs::path& info) {
    field(hash,"format","FRAKTAL_CONTENT_KEY_1");
    field(hash,"compiler-path",fs::canonical(compiler).generic_string());
    file(hash,"compiler",compiler);
    file(hash,"compiler-info",info);
    // Driver/frontends/assembler/linker and specs are covered. External C++ SDK
    // headers and linked libraries are not inventoried: force build after changes.
    std::ifstream components(info.parent_path()/"compiler-components.txt");
    std::string line;
    if (!std::getline(components,line)) throw std::runtime_error("COMPILER_COMPONENTS_MISSING");
    if (!line.empty() && line.back()=='\r') line.pop_back();
    if (line!="FRAKTAL_COMPONENTS_1") throw std::runtime_error("COMPILER_COMPONENTS_INVALID");
    unsigned index=0;
    while (std::getline(components,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        if (line.empty()) throw std::runtime_error("COMPILER_COMPONENT_PATH_EMPTY");
        const auto path=resolveProgram(line);
        field(hash,"component-path-"+std::to_string(index),path.generic_string());
        file(hash,"component-"+std::to_string(index++),path);
    }
    if (!components.eof() || index!=4) throw std::runtime_error("COMPILER_COMPONENTS_INVALID");
    for (const auto* name:{"FRAKTAL_CXX","PATH","CPATH","C_INCLUDE_PATH","CPLUS_INCLUDE_PATH",
                          "COMPILER_PATH","LIBRARY_PATH","GCC_EXEC_PREFIX","SOURCE_DATE_EPOCH"}) {
        const char* value=std::getenv(name);
        field(hash,name,value?std::string("set:")+value:"unset");
    }
}

std::string sourceKey(const fs::path& root, const fs::path& compiler, const fs::path& info) {
    Sha256 hash;toolchain(hash,compiler,info);
    field(hash,"kind","runner");
    field(hash,"root",fs::canonical(root).generic_string());
    file(hash,"build.cmd",root/"build.cmd");
    file(hash,"run.cmd",root/"run.cmd");
    std::vector<fs::path> files;
    // QFT test headers are included by the runner translation unit. Their
    // content belongs to the executable key just like production headers.
    for (const auto* directory:{"src","tests","build_tools"}) {
        const auto base=root/directory;
        if (!fs::is_directory(base)) throw std::runtime_error("SOURCE_DIRECTORY_MISSING="+base.string());
        for (fs::recursive_directory_iterator it(base),end;it!=end;++it) {
            if (it->is_directory() && it->path()==root/"build_tools"/"cache") {
                it.disable_recursion_pending();continue;
            }
            if (it->is_regular_file()) files.push_back(it->path());
        }
    }
    std::sort(files.begin(),files.end());
    field(hash,"file-count",std::to_string(files.size()));
    for (const auto& path:files) file(hash,path.lexically_relative(root).generic_string(),path);
    return hash.finish();
}

std::string readKey(const fs::path& path);
std::string toolchainKey(const fs::path& compiler, const fs::path& info) {
    Sha256 hash;toolchain(hash,compiler,info);
    field(hash,"kind","toolchain-snapshot");
    return hash.finish();
}
std::string objectKey(const fs::path& compilerKey, const fs::path& preprocessed, const fs::path& recipe) {
    // One immutable compiler key per build avoids rehashing large backends for
    // each C unit. Full sourceKey checks before/after the build guard publication.
    Sha256 hash;field(hash,"toolchain-key",readKey(compilerKey));
    field(hash,"kind","audio-c11-o2-preprocessed-v1");
    file(hash,"preprocessed",preprocessed);
    file(hash,"recipe",recipe);
    return hash.finish();
}

std::string readText(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    if (!in) throw std::runtime_error("FILE_UNREADABLE="+path.string());
    std::ostringstream text;text<<in.rdbuf();
    if (in.bad()) throw std::runtime_error("FILE_READ_ERROR="+path.string());
    std::string result=text.str();
    result.erase(std::remove(result.begin(),result.end(),'\r'),result.end());
    return result;
}
std::string readKey(const fs::path& path) {
    auto key=readText(path);
    if (!key.empty() && key.back()=='\n') key.pop_back();
    if (key.size()!=64 || key.find_first_not_of("0123456789abcdef")!=std::string::npos)
        throw std::runtime_error("KEY_INVALID="+path.string());
    return key;
}
std::string receipt(const fs::path& key, const fs::path& artifact) {
    return "FRAKTAL_CACHE_RECEIPT_1\nKEY="+readKey(key)+"\nARTIFACT_SHA256="+fileDigest(artifact)+"\n";
}
bool verify(const fs::path& key, const fs::path& artifact, const fs::path& saved) {
    if (!fs::is_regular_file(artifact) || !fs::is_regular_file(saved)) return false;
    return readText(saved)==receipt(key,artifact);
}
bool selfTest() {
    return digest("")=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        && digest("abc")=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
        && digest(std::string(1000000,'a'))=="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0";
}
} // namespace buildcache

int main(int argc,char** argv) {
    try {
        const std::string command=argc>1?argv[1]:"";
        if (command=="source-key" && argc==5)
            std::cout<<buildcache::sourceKey(argv[2],argv[3],argv[4])<<'\n';
        else if (command=="toolchain-key" && argc==4)
            std::cout<<buildcache::toolchainKey(argv[2],argv[3])<<'\n';
        else if (command=="object-key" && argc==5)
            std::cout<<buildcache::objectKey(argv[2],argv[3],argv[4])<<'\n';
        else if (command=="seal" && argc==4)
            std::cout<<buildcache::receipt(argv[2],argv[3]);
        else if (command=="verify" && argc==5)
            return buildcache::verify(argv[2],argv[3],argv[4])?0:1;
        else if (command=="self-test" && argc==2) {
            if (!buildcache::selfTest()) throw std::runtime_error("SHA256_SELF_TEST_FAILED");
            std::cout<<"BUILD_CACHE_SELF_TEST=PASS\n";
        } else throw std::runtime_error("USAGE: source-key ROOT COMPILER INFO | toolchain-key COMPILER INFO | object-key TOOLCHAIN_KEY INPUT RECIPE | seal KEY ARTIFACT | verify KEY ARTIFACT RECEIPT | self-test");
        if (!std::cout) throw std::runtime_error("OUTPUT_FAILED");
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"BUILD_CACHE=ERROR "<<e.what()<<'\n';
        return 2;
    }
}
