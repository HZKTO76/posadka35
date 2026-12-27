// GroundStream [runtime/flora.bin]. Сравнение кольца ISM с прямым обходом поля.
#include "../Source/Posadka35/PosadkaGroundStream.h"
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <tuple>

using namespace PosadkaFlora;
using Key=std::tuple<int,int,int>;
using Bytes=std::vector<std::uint8_t>;

static void Check(bool Ok,const char* Message)
{
    if (!Ok) throw std::runtime_error(Message);
}

static bool Same(const Plant& A,const Plant& B)
{
    return A.Type==B.Type && A.X==B.X && A.Y==B.Y && A.Z==B.Z &&
           A.Yaw==B.Yaw && A.Width==B.Width && A.Height==B.Height;
}

static void Drive(const Field& F)
{
    Stream S;
    std::map<Key,int> Active;
    std::vector<int> Types;
    std::vector<Key> Owner;
    int Peak=0,PeakPlants=0,PeakVisible=0,PeakUploads=0;
    auto Move=[&](double X,double Y,bool Driving)
    {
        // Эталон берёт 16-метровые участки в заведомо большем окне. Определяем
        // принадлежность квадрату прямо из дробных координат каждого корня.
        std::map<Key,std::vector<Plant>> Expected;
        int Plants=0,Visible=0,Uploads=0;
        for (int J=int(std::floor(Y/16))-10;J<=int(std::floor(Y/16))+10;++J)
            for (int I=int(std::floor(X/16))-10;I<=int(std::floor(X/16))+10;++I)
                for (const auto& P : F.Emit(F.Find(I,J)))
                {
                    const int A=int(std::floor(P.X/32)),B=int(std::floor(P.Y/32));
                    const double DX=X-std::clamp(X,A*32.,A*32.+32);
                    const double DY=Y-std::clamp(Y,B*32.,B*32.+32);
                    if (std::hypot(DX,DY)>CullRadius(P.Type)+14) continue;
                    Expected[{A,B,P.Type}].push_back(P);
                    ++Plants;
                    if (std::hypot(X-P.X,Y-P.Y)<=CullRadius(P.Type)) ++Visible;
                }
        const auto Remove=[&](int Slot,int Type)
        {
            Check(!Uploads && Types.at(Slot)==Type,"unload order/type");
            const auto& K=Owner.at(Slot);
            Check(!Expected.contains(K) && Active.at(K)==Slot,"lost stable slot");
            Active.erase(K);
            Owner.at(Slot)={0,0,-1};
        };
        const auto Add=[&](int Slot,int Type,const std::vector<Plant>& Group)
        {
            ++Uploads;
            Check(Slot>=0 && Slot<Stream::MaxSlots && !Group.empty() && Group.size()<=1024,"group size");
            const auto& P=Group.front();
            const Key K={int(std::floor(P.X/32)),int(std::floor(P.Y/32)),Type};
            const auto& Wanted=Expected.at(K);
            Check(std::equal(Group.begin(),Group.end(),Wanted.begin(),Wanted.end(),Same),"wrong group or pose");
            if (Slot==int(Types.size()))
            {
                Types.push_back(Type);
                Owner.push_back(K);
            }
            else
            {
                Check(Types.at(Slot)==Type && std::get<2>(Owner.at(Slot))==-1,"slot reuse");
                Owner.at(Slot)=K;
            }
            Check(Active.emplace(K,Slot).second,"duplicate slot");
        };
        S.Update(F,X,Y,Remove,Add);
        Check(Active.size()==Expected.size() && int(Types.size())==S.Slots(),"missing or stale group");
        for (const auto& [K,Slot] : Active) Check(Owner.at(Slot)==K && Expected.contains(K),"wrong slot");
        // При повторном показе того же окна не должно быть ни одной выгрузки.
        S.Update(F,X,Y,[](int,int){Check(false,"repeated remove");},
                 [](int,int,const auto&){Check(false,"repeated add");});
        Peak=std::max(Peak,int(Active.size()));
        PeakPlants=std::max(PeakPlants,Plants);
        PeakVisible=std::max(PeakVisible,Visible);
        if (Driving) PeakUploads=std::max(PeakUploads,Uploads);
    };
    // Смена стороны нулевой границы, движение по 6 м, разворот и дальние переезды.
    Move(-.001,-.001,false);
    Move(0,0,true);
    for (int I=1;I<=72;++I) Move(4.8*I,-3.6*I,true);
    for (int I=71;I>=-35;--I) Move(4.8*I,-3.6*I,true);
    Move(101.19867,-122.01544,false);
    Move(-640,448,false);
    Move(0,0,false);
    Move(700000,700000,false);
    Check(Active.empty() && Peak>0 && PeakVisible>0 && Peak<=241 && S.Slots()<=241,"pool bound");
    std::cout<<"slots="<<S.Slots()<<" peakActive="<<Peak<<" peakPlants="<<PeakPlants
             <<" peakVisible="<<PeakVisible<<" peakNewGroupsPer6m="<<PeakUploads<<'\n';
}

static Field Read(const Bytes& D)
{
    Field F;
    Check(F.Load(D.data(),D.size()),"invalid file");
    return F;
}

static Field Dense()
{
    constexpr int Span=24,N=Span*Span;
    Bytes D={'P','3','5','F',1,0,0,0,N%256,N/256,0,0};
    for (int K=0;K<N;++K)
    {
        for (int V : {K%Span-12,K/Span-12})
        {
            D.push_back(std::uint8_t(V));
            D.push_back(std::uint8_t(std::uint16_t(V)>>8));
        }
        for (int I=0;I<256;++I)
            D.insert(D.end(),{128,128,2,255,170,std::uint8_t(I%6<3 ? 0 : I%6)});
    }
    return Read(D);
}

int main(int argc,char** argv)
try
{
    Check(argc<=2,"usage: GroundStream [flora.bin]");
    Drive(Dense());
    if (argc==2)
    {
        std::ifstream In(argv[1],std::ios::binary|std::ios::ate);
        const std::streamoff Size=In.tellg();
        Check(Size>0,"missing input");
        In.seekg(0);
        Bytes D(static_cast<std::size_t>(Size));
        Check(In.read(reinterpret_cast<char*>(D.data()),Size).good(),"read error");
        Drive(Read(D));
    }
    std::cout<<"ground stream OK\n";
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
