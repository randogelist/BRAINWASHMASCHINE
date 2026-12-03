// WORKFLOW[WF08]: Standalone portable tests; no renderer/GPU/compiler invocation.
// g++ -std=c++17 -O2 build_tools/cache_tests.cpp -o <temporary-test-executable>
#define main build_cache_command_main
#include "cache.cpp"
#undef main
#include <chrono>

namespace {
void write(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    out.write(text.data(),static_cast<std::streamsize>(text.size()));
    if (!out) throw std::runtime_error("TEST_WRITE_FAILED");
}
struct Workspace {
    std::filesystem::path path=std::filesystem::temp_directory_path()/
        ("fraktal-cache-tests-"+std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    Workspace() { std::filesystem::create_directories(path); }
    ~Workspace() { std::error_code error;std::filesystem::remove_all(path,error); }
};
struct Override {
    bool existed=std::getenv("FRAKTAL_CXX")!=nullptr;
    std::string previous=existed?std::getenv("FRAKTAL_CXX"):"";
    static void set(const std::string& value) {
#ifdef _WIN32
        if (_putenv_s("FRAKTAL_CXX",value.c_str())) throw std::runtime_error("TEST_ENV_FAILED");
#else
        if (setenv("FRAKTAL_CXX",value.c_str(),1)) throw std::runtime_error("TEST_ENV_FAILED");
#endif
    }
    ~Override() {
#ifdef _WIN32
        _putenv_s("FRAKTAL_CXX",existed?previous.c_str():"");
#else
        if (existed) setenv("FRAKTAL_CXX",previous.c_str(),1);else unsetenv("FRAKTAL_CXX");
#endif
    }
};
}

int main() {
    try {
        using namespace buildcache;
        Workspace temporary;
        const auto root=temporary.path;
        fs::create_directories(root/"src");
        fs::create_directories(root/"tests");
        fs::create_directories(root/"build_tools"/"cache");
        write(root/"build.cmd","compile flags A");write(root/"run.cmd","launch A");
        write(root/"src"/"sample.hpp","value=1");
        write(root/"tests"/"sample_tests.hpp","test=1");
        write(root/"build_tools"/"prepare.cmd","prepare A");
        const auto compiler=root/"compiler.bin",info=root/"compiler-info.txt";
        write(compiler,"compiler A");write(info,"version 1 target x64 native ISA A specs A");
        std::string components="FRAKTAL_COMPONENTS_1\n";
        for (int i=0;i<4;++i) {
            const auto path=root/("component"+std::to_string(i));
            write(path,"component A");components+=path.string()+"\n";
        }
        write(root/"compiler-components.txt",components);
        unsigned checks=0;
        auto check=[&](bool result,const char* name) {
            ++checks;
            if (!result) throw std::runtime_error(std::string("CHECK=")+name);
        };
        check(selfTest(),"sha256-known-vectors");
        auto key=[&](){return sourceKey(root,compiler,info);};
        const auto original=key();
        check(key()==original,"repeatable-source-key");
        const auto source=root/"src"/"sample.hpp";
        const auto stamp=fs::last_write_time(source);
        fs::last_write_time(source,stamp+std::chrono::seconds(5));
        check(key()==original,"timestamp-only-no-invalidation");
        write(source,"value=2");fs::last_write_time(source,stamp);
        check(key()!=original,"same-size-restored-timestamp-source-change");
        write(source,"value=1");
        const auto testHeader=root/"tests"/"sample_tests.hpp";
        const auto testStamp=fs::last_write_time(testHeader);
        write(testHeader,"test=2");fs::last_write_time(testHeader,testStamp);
        check(key()!=original,"same-size-restored-timestamp-test-header-change");
        write(testHeader,"test=1");
        const auto compilerStamp=fs::last_write_time(compiler);
        write(compiler,"compiler B");fs::last_write_time(compiler,compilerStamp);
        check(key()!=original,"same-size-restored-timestamp-compiler-change");
        write(compiler,"compiler A");
        const auto alternate=root/"alternate-compiler.bin";write(alternate,"compiler A");
        check(sourceKey(root,alternate,info)!=original,"compiler-selection-change");
        { Override guard;Override::set("explicit-other-compiler");check(key()!=original,"compiler-override-change"); }
        write(info,"version 2 target x64 native ISA A specs A");
        check(key()!=original,"compiler-version-change");
        write(info,"version 1 target arm native ISA A specs A");
        check(key()!=original,"compiler-target-change");
        write(info,"version 1 target x64 native ISA B specs A");
        check(key()!=original,"native-isa-change");
        write(info,"version 1 target x64 native ISA A specs B");
        check(key()!=original,"compiler-specs-change");
        write(info,"version 1 target x64 native ISA A specs A");
        write(root/"component0","component B");
        check(key()!=original,"compiler-component-content-change");
        write(root/"component0","component A");
        write(root/"src"/"new.hpp","new header");check(key()!=original,"source-added");
        fs::remove(root/"src"/"new.hpp");
        fs::rename(source,root/"src"/"renamed.hpp");check(key()!=original,"source-renamed");
        fs::rename(root/"src"/"renamed.hpp",source);
        write(root/"build.cmd","compile flags B");check(key()!=original,"build-options-change");
        write(root/"build.cmd","compile flags A");
        write(root/"build_tools"/"cache"/"generated.tmp","cache-only");
        check(key()==original,"generated-cache-excluded");
        const auto keyFile=root/"key",artifact=root/"artifact",saved=root/"receipt";
        write(keyFile,original+"\n");write(artifact,"artifact A");
        write(saved,receipt(keyFile,artifact));
        check(verify(keyFile,artifact,saved),"receipt-hit");
        write(artifact,"artifact B");check(!verify(keyFile,artifact,saved),"artifact-tamper");
        write(artifact,"artifact A");write(keyFile,digest("other inputs")+"\n");
        check(!verify(keyFile,artifact,saved),"receipt-key-mismatch");
        write(keyFile,original+"\n");
        check(!verify(keyFile,root/"missing-artifact",saved),"missing-artifact");
        write(saved,"bad receipt");check(!verify(keyFile,artifact,saved),"malformed-receipt");
        write(saved,receipt(keyFile,artifact));write(keyFile,"bad key");
        bool invalid=false;try { verify(keyFile,artifact,saved); } catch (...) { invalid=true; }
        check(invalid,"malformed-key-error");
        const auto input=root/"sample.i",recipe=root/"audio.cmd";
        write(input,"preprocessed headers value=1");write(recipe,"c11 O2");
        const auto compilerKey=root/"compiler.key";
        write(compilerKey,toolchainKey(compiler,info)+"\n");
        const auto object=objectKey(compilerKey,input,recipe);
        check(objectKey(compilerKey,input,recipe)==object,"object-key-repeatable");
        write(source,"C++-only edit");
        check(objectKey(compilerKey,input,recipe)==object,"cpp-only-edit-preserves-audio-key");
        write(source,"value=1");
        write(input,"preprocessed headers value=2");
        check(objectKey(compilerKey,input,recipe)!=object,"transitive-header-content-key");
        write(input,"preprocessed headers value=1");write(recipe,"c11 O3");
        check(objectKey(compilerKey,input,recipe)!=object,"audio-flags-change");
        write(recipe,"c11 O2");write(root/"component0","component B");
        write(compilerKey,toolchainKey(compiler,info)+"\n");
        check(objectKey(compilerKey,input,recipe)!=object,"audio-codegen-component-change");
        std::cout<<"BUILD_CACHE_TEST=PASS CHECKS="<<checks<<'\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"BUILD_CACHE_TEST=FAIL "<<e.what()<<'\n';return 1;
    }
}
