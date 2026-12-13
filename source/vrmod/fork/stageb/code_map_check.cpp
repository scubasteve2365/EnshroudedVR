// fork Stage B (2026-12-13): runs the mod's own code map (include/evr/code_map.hpp) against a game exe file, offline.
//   code_map_check <enshrouded.exe> [rva ...]   prints found / kept / total, the time, and each rva's place in that exe
#include <evr/code_map.hpp>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv){
    if(argc<2){std::puts("usage: code_map_check <exe> [rva ...]");return 2;}
    std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> file((std::istreambuf_iterator<char>(f)),{});
    if(file.size()<4096)return 3;
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());
    const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(file.data()+dos->e_lfanew);
    std::vector<uint8_t> image(nt->OptionalHeader.SizeOfImage,0);
    std::memcpy(image.data(),file.data(),nt->OptionalHeader.SizeOfHeaders);
    auto s=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;i++,s++)
        std::memcpy(image.data()+s->VirtualAddress,file.data()+s->PointerToRawData,std::min<size_t>(s->SizeOfRawData,image.size()-s->VirtualAddress));
    auto& st=evr::codeMap::state();
    std::call_once(st.once,[&]{evr::codeMap::build(image.data());});
    std::printf("identity %d usable %d found %u kept %u total %u ms %.1f\n",st.identity,st.usable,st.found,st.kept,st.total,st.milliseconds);
    for(int i=2;i<argc;i++){const auto r=std::strtoull(argv[i],nullptr,16);std::printf("%llx %llx\n",r,(unsigned long long)evr::codeMap::forward(r));}
}
