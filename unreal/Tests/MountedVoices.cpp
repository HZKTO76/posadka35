// Read the actual accepted mono recordings, one at a time, without altering them.
#include "../Source/Posadka35/PosadkaMountedVoices.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

int main(int argc,char** argv)
{
    using namespace PosadkaMountedVoices;
    assert(argc==2);
    const std::filesystem::path root=argv[1];
    std::set<std::string> names,folders;
    std::vector<uint8_t> pcm;
    int64_t total=0;
    int knock=-1;
    const auto* failed=FirstFailure([&](const Take& clip)
    {
        const std::string name=clip.Path;
        assert(names.insert(name).second);
        folders.insert(name.substr(0,name.find('/')));
        const auto path=root/name;
        if (!std::filesystem::is_regular_file(path) ||
            std::filesystem::file_size(path)!=static_cast<uintmax_t>(clip.Bytes)) return false;
        pcm.resize(clip.Bytes);
        std::ifstream in(path,std::ios::binary);
        if (!in.read(reinterpret_cast<char*>(pcm.data()),clip.Bytes) ||
            !clip.Matches(pcm.data(),clip.Bytes)) return false;
        total+=clip.Bytes;
        if (name=="60/m60_knock.pcm")
        {
            const auto it=std::find_if(pcm.begin(),pcm.end(),[](uint8_t b){return b!=0;});
            knock=int((it-pcm.begin())/2);
            assert(knock>=21600 && knock<24000);
        }
        assert(!clip.Matches(nullptr,clip.Bytes) && !clip.Matches(pcm.data(),clip.Bytes-2));
        pcm.back()^=1;
        assert(!clip.Matches(pcm.data(),clip.Bytes));
        return true;
    });
    if (failed) { std::cerr<<"Missing or changed: "<<failed->Path<<'\n'; return 1; }
    assert(names.size()==Count && folders.size()==24 && folders.contains("Keys"));
    assert(total==61125702 && knock==21613);
    for (const Take& bad:Required)
        assert(FirstFailure([&](const Take& clip){return &clip!=&bad;})==&bad);
    std::cout<<names.size()<<" takes, "<<folders.size()<<" folders, "<<total
             <<" PCM bytes, knock first sample "<<knock
             <<", missing/truncated/corrupt rejected per take\n";
}
