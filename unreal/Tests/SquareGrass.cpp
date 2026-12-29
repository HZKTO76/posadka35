// Full C++20 replay of both stages, including the supplemental northern seeds.
// Usage: SquareGrass runtime/flora.bin Removed.csv
#include "PosadkaGroundStream.h"
#include "PosadkaNorthGrass.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

namespace
{
using namespace PosadkaFlora;
using Bytes=std::vector<std::uint8_t>;
using Key=std::pair<double,double>;

void Check(bool Good)
{
    if(!Good) throw std::runtime_error("square grass regression");
}

bool Same(const Plant& A,const Plant& B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Width==B.Width &&
           A.Height==B.Height && A.Yaw==B.Yaw && A.Type==B.Type;
}

void Synthetic()
{
    const auto& Block=PosadkaSquareFlora::Blocks[0];
    const auto& Entry=PosadkaSquareFlora::Cells[Block.Begin];
    Bytes Data={'P','3','5','F',1,0,0,0,1,0,0,0};
    for(int V:{Block.X,Block.Y})
    {
        Data.push_back(std::uint8_t(V));
        Data.push_back(std::uint8_t(std::uint16_t(V)>>8));
    }
    Data.resize(16+256*6);
    const std::size_t K=16+6*Entry[0];
    std::copy_n(Entry+1,6,Data.data()+K);
    Field F;
    Check(F.Load(Data.data(),Data.size()) && F.Emit(0).empty() &&
          F.Visible(Block.X*16.,Block.Y*16.).empty());
    Check(F.Load(Data.data(),Data.size(),{},false,true) && F.Emit(0).size()==1);
    for(int D=0;D<6;++D)
    {
        Bytes Other=Data;
        Other[K+D]^=1;
        if(D==4) Other[K+D]=std::uint8_t(Entry[5]==1 ? 2 : 1);
        if(D==5) Other[K+D]=5;
        Check(F.Load(Other.data(),Other.size()) && F.Emit(0).size()==1);
    }
    Bytes Moved=Data;
    Moved[13]^=64;
    Check(F.Load(Moved.data(),Moved.size()) && F.Emit(0).size()==1);
    const auto Last=F.Emit(0).front();
    Data[K+5]=17;
    Check(!F.Load(Data.data(),Data.size()) && Same(F.Emit(0).front(),Last));
    Data[K+5]=Entry[6];
    const Seed Extra[]={{std::int16_t(16*Block.X+Entry[0]%16),std::int16_t(16*Block.Y+Entry[0]/16),
                         Entry[1],Entry[2],std::int16_t(Entry[3]+256*Entry[4]),Entry[5],Entry[6]}};
    Check(!F.Load(Data.data(),Data.size(),Extra) && Same(F.Emit(0).front(),Last));
    // The supplemental record is byte-identical. Its absent original must not trigger removal.
    Data[K+4]=0;
    Check(F.Load(Data.data(),Data.size(),Extra) && F.Emit(0).size()==1);
}

void Drive(const Field& F,const std::set<Key>& Excluded)
{
    Stream Window;
    std::map<int,int> Slots;
    std::size_t Peak=0;
    auto Move=[&](double X,double Y)
    {
        Window.Update(F,X,Y,[&](int Slot,int Kind)
        {
            Check(Slots.at(Slot)==Kind);
            Slots.erase(Slot);
        },[&](int Slot,int Kind,const std::vector<Plant>& Plants)
        {
            Check(!Plants.empty() && Slots.emplace(Slot,Kind).second);
            for(const auto& P:Plants) Check(P.Type==Kind && !Excluded.contains({P.X,P.Y}));
        });
        Peak=std::max(Peak,Slots.size());
        Window.Update(F,X,Y,[](int,int){Check(false);},[](int,int,const auto&){Check(false);});
    };
    for(int I=0;I<=42;++I) Move(-220.,-4.*I);
    for(int I=42;I>=0;--I) Move(-169.,-4.*I);
    Move(-220.,-78.);
    Move(-202.,-131.);
    Move(700000.,700000.);
    Check(Slots.empty() && Peak>0 && Window.Slots()<=Stream::MaxSlots);
    std::cout<<"active groups peak "<<Peak<<", slots "<<Window.Slots()<<'\n';
}

void Run(const Bytes& Data,const char* Path)
{
    Field Before,After;
    Check(Before.Load(Data.data(),Data.size(),NorthGrass,false,true) &&
          After.Load(Data.data(),Data.size(),NorthGrass));
    Check(Before.Count()==After.Count());
    std::set<Key> Removed;
    std::ofstream File(Path);
    File<<"x_m,y_m,z_m,type\n"<<std::setprecision(17);
    std::array<int,6> ByType{};
    std::size_t Total=0,Kept=0,Touched=0;
    for(int I=0;I<After.Count();++I)
    {
        const auto A=Before.Emit(I),B=After.Emit(I);
        Total+=A.size();
        Kept+=B.size();
        Touched+=A.size()!=B.size();
        std::size_t J=0;
        for(const auto& P:A)
        {
            if(J<B.size() && Same(P,B[J])) { ++J; continue; }
            Check(Removed.emplace(P.X,P.Y).second);
            ++ByType.at(P.Type);
            File<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.Type<<'\n';
        }
        Check(J==B.size());
    }
    File.close();
    Check(File.good() && Touched==33 && Total==5407849 && Kept==Total-1925 &&
          ByType[0]+ByType[1]+ByType[2]==1363 && ByType[3]==506 && ByType[4]==56 && !ByType[5]);
    std::cout<<"P35F plus D1 "<<Total<<" to "<<Kept<<", touched "<<Touched<<" / "<<After.Count()
             <<", table bytes "<<sizeof(PosadkaSquareFlora::Blocks)+sizeof(PosadkaSquareFlora::Cells)<<'\n';
    Drive(After,Removed);
}
}

int main(int Argc,char** Argv)
try
{
    if(Argc!=3) return 2;
    Synthetic();
    std::ifstream Input(Argv[1],std::ios::binary|std::ios::ate);
    const std::streamoff Size=Input.tellg();
    Check(Size>0);
    Bytes Data(static_cast<std::size_t>(Size));
    Input.seekg(0);
    Check(bool(Input.read(reinterpret_cast<char*>(Data.data()),Size)));
    Run(Data,Argv[2]);
    return 0;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
