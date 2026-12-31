// «На спор». Версия с пойманным звоном и обеими дорожками.
// Дорожка голоса для внешнего монтажа. В кадр не добавляются тестовые данные.
#include "PosadkaKeysLines.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    using namespace PosadkaStory;
    std::vector<int16_t> Mix(16*Keys::Rate*2);
    Encore R;
    R.Start(Hero::Tsarev,Job::Kept,false);
    R.Sampled=true;
    size_t Last=0;
    for (double T:{0.,3.2,6.4,14.})
    {
        R.Time=T;
        const auto L=Keys::Select({}, {},R,{},false,false);
        assert(L.Part && L.Elapsed==0.);
        std::ifstream File(std::filesystem::path(argv[1])/(std::string(L.Part->Key)+".pcm"),std::ios::binary);
        std::cout<<T<<","<<L.Part->Key<<",";
        if (!File) {std::cout<<"missing\n";continue;}
        const std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        const auto Samples=Keys::Render(L,Bytes.data(),Bytes.size());
        const size_t Start=2*size_t(std::llround(T*Keys::Rate));
        assert(!Samples.empty() && Start>=Last && Start+Samples.size()<=Mix.size());
        std::copy(Samples.begin(),Samples.end(),Mix.begin()+Start);
        Last=Start+Samples.size();
        std::cout<<Samples.size()/96.<<" ms\n";
    }
    std::ofstream Out(argv[2],std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Mix.data()),std::streamsize(2*Mix.size()));
    return Out.good() ? 0:1;
}
