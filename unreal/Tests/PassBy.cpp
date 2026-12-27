// Проверка звука встречных машин. Повтор реальных поз подаёт tools/test/unreal-passby.mjs.
#include "../Source/Posadka35/PosadkaPassBy.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace PosadkaPassBy;
using Block=std::array<std::int16_t,Mixer::Block*2>;

static bool Load(Mixer& M,const std::string& Dir)
{
    for (std::size_t I=0;I<M.Clips.size();++I)
    {
        std::ifstream File(Dir+"/"+M.Names[I]+".pcm",std::ios::binary|std::ios::ate);
        if (!File) return false;
        const auto Bytes=File.tellg();
        if (Bytes<64 || Bytes%2 || Bytes>4000000) return false;
        auto& C=M.Clips[I];
        C.resize(std::size_t(Bytes)/2);
        File.seekg(0);
        if (!File.read(reinterpret_cast<char*>(C.data()),Bytes)) return false;
    }
    return M.Ready();
}
static void Test(Mixer& M)
{
    Listener Ear;
    Fleet Cars{};
    Block Out{},Quiet{},Dry{};
    Cars[0].Path=0;
    auto& P=Cars[0].Car;
    P.X=-12;
    P.Speed=15;
    const double Up=Locate(Ear,P).Pitch;
    Ear.Vx=-15;
    assert(Up>1.04 && Locate(Ear,P).Pitch>Up);
    Ear.Vx=15;
    assert(Locate(Ear,P).Pitch==1);
    Ear.Vx=0;
    P.X=12;
    assert(Locate(Ear,P).Pitch<.96);
    P.X=46;
    M.Mix(Out.data(),Cars,Ear,1.);
    assert(Out==Quiet);
    P.X=0;
    P.Y=4;
    auto Render=[&](double Wet)
    {
        M.Reset();
        for (int I=0;I<100;++I) M.Mix(Out.data(),Cars,Ear,Wet);
        return Out;
    };
    Dry=Render(0.);
    assert(Dry!=Quiet && Render(1.)!=Dry && Render(0.)==Dry);
    P.Y=-4;
    Render(0.);
    double Left=0,Right=0;
    for (int I=0;I<2*Mixer::Block;I+=2)
    {
        Left+=std::abs(Out[I]);
        Right+=std::abs(Out[I+1]);
        assert(Out[I]==Dry[I+1] && Out[I+1]==Dry[I]);
    }
    assert(Left>4*Right && Right>0);
    Cars[1]=Cars[0];
    Cars[1].Car.Y=8.;
    Dry=Render(.4);
    Cars[2]=Cars[1];
    Cars[2].Car.Y=8.01;
    assert(Render(.4)==Dry);
    Cars[2].Car.Y=7.9; // Гистерезис не отдаёт второй голос из-за разницы в 10 см.
    M.Mix(Out.data(),Cars,Ear,.4);
    Dry=Out;
    Cars[2]={};
    Render(.4);
    M.Mix(Out.data(),Cars,Ear,.4);
    assert(Out==Dry);
    Cars={};
    M.Mix(Out.data(),Cars,Ear,0.);
    assert(Out!=Quiet);
    for (int I=0;I<100;++I) M.Mix(Out.data(),Cars,Ear,0.);
    assert(Out==Quiet);
    Cars[0].Path=0;
    assert(Render(0.)!=Quiet);
    M.Reset();
    Cars={};
    M.Mix(Out.data(),Cars,Ear,0.);
    assert(Out==Quiet);
    std::cout<<"PassBy: silence, stereo, Doppler, two engines, wet tyres, fade and reset OK\n";
}

static void Header(std::ofstream& File,int Frames)
{
    const auto Le=[&](int N,int Bytes=4){
        for (int I=0;I<Bytes;++I) File.put(char((N>>(8*I))&255));
    };
    File.write("RIFF",4); Le(36+Frames*4); File.write("WAVEfmt ",8); Le(16);
    Le(1,2); Le(2,2); Le(Mixer::Rate); Le(Mixer::Rate*4); Le(4,2); Le(16,2);
    File.write("data",4); Le(Frames*4);
}

static bool Trace(Mixer& M,const char* Path)
{
    constexpr int Steps=Mixer::Rate/(20*Mixer::Block);
    static_assert(Steps*Mixer::Block*20==Mixer::Rate);
    int Count;
    double Wet,Yaw;
    Listener Ear;
    if (!(std::cin>>Count>>Wet>>Ear.X>>Ear.Y>>Yaw) || Count<1 || Count>2400) return false;
    Ear.RightX=-std::sin(Yaw);
    Ear.RightY=std::cos(Yaw);
    std::vector<Fleet> Frames(Count);
    for (auto& Cars:Frames) for (auto& Slot:Cars)
    {
        auto& P=Slot.Car;
        if (!(std::cin>>P.Type)) return false;
        if (P.Type==0) continue;
        Slot.Path=0;
        if (!(std::cin>>P.X>>P.Y>>P.Heading>>P.Speed>>P.Brake)) return false;
    }
    const int Samples=Count*Steps*Mixer::Block;
    std::ofstream File;
    if (Path)
    {
        File.open(Path,std::ios::binary);
        if (!File) return false;
        Header(File,Samples);
    }
    double Energy[2]{};
    int Peak=0;
    for (int I=0;I<Count;++I) for (int J=0;J<Steps;++J)
    {
        const double T=double(J)/Steps;
        auto Cars=Frames[I];
        const auto& Next=Frames[std::min(I+1,Count-1)];
        for (std::size_t K=0;K<Cars.size();++K)
        {
            auto& P=Cars[K].Car;
            const auto& Q=Next[K].Car;
            if (!Cars[K].Active() || Q.Type!=P.Type || std::hypot(P.X-Q.X,P.Y-Q.Y)>4) continue;
            P.X+=T*(Q.X-P.X);
            P.Y+=T*(Q.Y-P.Y);
            P.Heading+=T*std::remainder(Q.Heading-P.Heading,6.283185307179586);
            P.Speed+=T*(Q.Speed-P.Speed);
        }
        Block Out;
        M.Mix(Out.data(),Cars,Ear,Wet);
        for (std::size_t K=0;K<Out.size();++K)
        {
            Energy[K%2]+=double(Out[K])*Out[K];
            Peak=std::max(Peak,std::abs(int(Out[K])));
        }
        if (Path) File.write(reinterpret_cast<const char*>(Out.data()),sizeof(Out));
    }
    const auto Db=[](double X){ return 20*std::log10(std::max(1.e-9,X)/32768); };
    std::cout<<std::fixed<<std::setprecision(2)<<Count*.05<<" s, L/R "
             <<Db(std::sqrt(Energy[0]/Samples))<<" / "<<Db(std::sqrt(Energy[1]/Samples))
             <<" dBFS, peak "<<Db(Peak)<<" dBFS\n";
    return (!Path || File.flush()) && Peak<32767 && (Path || (Energy[0]>0 && Energy[1]>0));
}

int main(int Argc,char** Argv)
{
    Mixer M;
    if (!Load(M,Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime/fx")) return 1;
    if (Argc<3) { Test(M); return 0; }
    if (Argc==3 && std::string(Argv[2])=="--trace") return Trace(M,nullptr) ? 0 : 1;
    if (Argc==4 && std::string(Argv[2])=="--wav") return Trace(M,Argv[3]) ? 0 : 1;
    return 2;
}
