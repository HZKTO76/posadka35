// Entire-field regression, including exact original seed matching and unloading.
// C++20 -ISource/Posadka35. Arguments: runtime/flora.bin Removed.csv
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
using Key=std::pair<int,int>;

void Check(bool Good)
{
    if (!Good) throw std::runtime_error("MI167 grass regression");
}

Key Cell(const Plant& P)
{
    return {int(std::floor(P.X)),int(std::floor(P.Y))};
}

bool Same(const Plant& A,const Plant& B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Width==B.Width && A.Height==B.Height &&
           A.Yaw==B.Yaw && A.Type==B.Type;
}

void Synthetic()
{
    // A patch is specific to the block, cell and all six P35F bytes.
    const auto& Block=PosadkaWaterFlora::Blocks[0];
    const auto& CellData=PosadkaWaterFlora::Cells[Block.Begin];
    Bytes Data={'P','3','5','F',1,0,0,0,1,0,0,0};
    for (const int V:{Block.X,Block.Y})
    {
        Data.push_back(std::uint8_t(V));
        Data.push_back(std::uint8_t(std::uint16_t(V)>>8));
    }
    Data.resize(16+256*6);
    const size_t K=16+CellData[0]*6;
    const auto* First=CellData+1;
    std::copy(First,First+6,Data.data()+K);
    Field F;
    Check(F.Load(Data.data(),Data.size()) && F.Emit(0).empty() &&
          F.Visible(Block.X*16.,Block.Y*16.).empty());
    Check(F.Load(Data.data(),Data.size(),{},true) && F.Emit(0).size()==1);
    for(int D=0;D<6;++D)
    {
        Bytes Changed=Data;
        Changed[K+D]^=1;
        if(D==4) Changed[K+D]=std::uint8_t(First[D]==1 ? 2 : 1);
        if(D==5) Changed[K+D]=5;
        Check(F.Load(Changed.data(),Changed.size()) && F.Emit(0).size()==1);
    }
    Bytes Moved=Data;
    Moved[13]^=64;
    Check(F.Load(Moved.data(),Moved.size()) && F.Emit(0).size()==1);
    const auto Saved=F.Emit(0).front();
    Data[K+5]=17;
    Check(!F.Load(Data.data(),Data.size()) && Same(F.Emit(0).front(),Saved));
    Data[K+5]=First[5];
    const Seed Occupied[]={{std::int16_t(16*Block.X+CellData[0]%16),
                            std::int16_t(16*Block.Y+CellData[0]/16),0,0,0,1,0}};
    Check(!F.Load(Data.data(),Data.size(),Occupied) && Same(F.Emit(0).front(),Saved));
    // A future extra seed is independent of the original file.
    Data[K+4]=0;
    Check(F.Load(Data.data(),Data.size(),Occupied) && F.Emit(0).size()==1);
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
            for(const auto& P:Plants) Check(P.Type==Kind && !Excluded.contains(Cell(P)));
        });
        Peak=std::max(Peak,Slots.size());
        Window.Update(F,X,Y,[](int,int){Check(false);},[](int,int,const auto&){Check(false);});
    };
    for(int I=0;I<=48;++I) Move(480.+4.*I,440.-4.*I);
    for(int I=47;I>=0;--I) Move(480.+4.*I,440.-4.*I);
    Move(11.8,1972.4);
    Move(1333.4,-226.8);
    Move(700000.,700000.);
    Check(Slots.empty() && Peak>0 && Window.Slots()<=Stream::MaxSlots);
    std::cout<<"active groups peak "<<Peak<<", slots "<<Window.Slots()<<'\n';
}

void Run(const Bytes& Data,const char* Path)
{
    Field Before,After;
    Check(Before.Load(Data.data(),Data.size(),NorthGrass,true,true) &&
          After.Load(Data.data(),Data.size(),NorthGrass,false,true));
    Check(Before.Count()==After.Count());
    std::set<Key> Removed;
    std::ofstream File(Path);
    File<<"x_m,y_m,z_m,type\n"<<std::setprecision(17);
    std::array<int,6> ByType{};
    std::size_t Total=0,Kept=0,Touched=0;
    for(int I=0;I<After.Count();++I)
    {
        auto A=Before.Emit(I),B=After.Emit(I);
        Total+=A.size();
        Kept+=B.size();
        Touched+=A.size()!=B.size();
        std::size_t J=0;
        for(const auto& P:A)
        {
            if(J<B.size() && Same(P,B[J])) { ++J; continue; }
            Check(Removed.insert(Cell(P)).second);
            ++ByType.at(P.Type);
            File<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.Type<<'\n';
        }
        Check(J==B.size());
    }
    File.close();
    Check(File.good() && Touched==261 && Total==Kept+6508 && Kept==5407849 &&
          ByType==std::array<int,6>{1573,1548,1512,1655,220,0});
    std::cout<<"P35F plus D1 "<<Total<<" to "<<Kept<<", touched "<<Touched<<" / "<<After.Count()
             <<", table bytes "<<sizeof(PosadkaWaterFlora::Blocks)+sizeof(PosadkaWaterFlora::Cells)<<'\n';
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
    Bytes Data(static_cast<size_t>(Size));
    Input.seekg(0);
    Check(Input.read(reinterpret_cast<char*>(Data.data()),Size).good());
    Run(Data,Argv[2]);
    return 0;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
