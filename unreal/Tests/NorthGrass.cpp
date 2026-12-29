// D1 north verge. From unreal/ with -std=c++20 -ISource/Posadka35.
// Run with flora.bin and a CSV output path. No engine or GPU performance test.
#include "PosadkaNorthGrass.h"
#include "PosadkaGroundStream.h"
#include "PosadkaNorthRoad.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

namespace
{
using namespace PosadkaFlora;
using Key=std::pair<int,int>;
using Grid=std::map<Key,Plant>;
using Bytes=std::vector<std::uint8_t>;

void Check(bool Ok)
{
    if(!Ok) throw std::runtime_error("North grass regression");
}

Key Cell(const Plant& P)
{
    return {int(std::floor(P.X)),int(std::floor(P.Y))};
}

bool Same(const Plant& A,const Plant& B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Type==B.Type &&
           A.Yaw==B.Yaw && A.Width==B.Width && A.Height==B.Height;
}

void Atomic()
{
    Bytes Map={'P','3','5','F',1,0,0,0,1,0,0,0};
    Map.resize(16+256*6);
    Map[16+4]=1;
    Field F;
    constexpr Seed Test[]={{-1,-16,32,0,-1245,3,3},{1,0,0,0,0,1,0}};
    Check(F.Load(Map.data(),Map.size(),Test) && F.Count()==2);
    const auto P=F.Emit(F.Find(-1,-1)).at(0);
    Check(P.X==-.875 && P.Y==-16. && std::abs(P.Z+1.245)<1.e-12 && P.Type==3);
    Check(F.Emit(F.Find(0,0)).size()==2);
    for(const Seed Bad:std::array<Seed,4>{{{0,0,0,0,0,1,0},Test[0],{3,0,0,0,0,0,0},{4,0,0,0,0,1,2}}})
    {
        const Seed Invalid[]={Test[0],Bad};
        Check(!F.Load(Map.data(),Map.size(),Invalid));
        Check(F.Count()==2 && Same(P,F.Emit(F.Find(-1,-1)).at(0)));
    }
    Check(F.Load(Map.data(),Map.size()) && F.Count()==1 && F.Emit(0).size()==1);
}

Grid Inspect(const Field& Before,const Field& After)
{
    std::set<Key> Blocks;
    Grid Added;
    for(const Seed& S:NorthGrass)
        Blocks.emplace(int(std::floor(S.X/16.)),int(std::floor(S.Y/16.)));
    int Fresh=0;
    for(auto [I,J]:Blocks)
    {
        const auto Old=Before.Find(I,J);
        if(Old<0) ++Fresh;
        Grid Prev;
        for(const auto& P:Before.Emit(Old)) Prev.emplace(Cell(P),P);
        for(const auto& P:After.Emit(After.Find(I,J)))
        {
            const auto It=Prev.find(Cell(P));
            if(It==Prev.end()) Check(Added.emplace(Cell(P),P).second);
            else
            {
                Check(Same(It->second,P));
                Prev.erase(It);
            }
        }
        Check(Prev.empty());
    }
    Check(After.Count()==Before.Count()+Fresh && Added.size()==std::size(NorthGrass));
    for(const Seed& S:NorthGrass)
    {
        const Plant& P=Added.at({S.X,S.Y});
        Check(P.X==S.X+S.DX/256. && P.Y==S.Y+S.DY/256. && P.Z==S.Z*.001);
        Check(P.Type>=0 && P.Type<=3 && P.Width<=1.2 && P.Height<=1.3);
    }
    std::cout<<"added "<<Added.size()<<", blocks touched "<<Blocks.size()<<", new "<<Fresh
             <<", static bytes "<<sizeof(NorthGrass)<<", added payload bytes "<<Fresh*1536<<'\n';
    return Added;
}

void Export(const Field& F,const char* File)
{
    // Four SoilPreview views plus road-level bend and a moved spruce.
    constexpr std::pair<double,double> Eyes[]={
        {-1602.4032,-1235.6768},{-1602.73,-1235.97},{-1560.,-1263.5},
        {-1587.,-1206.},{-1592.2155,-1230.3405},{-1566.4,-1238.7}};
    std::set<int> Blocks;
    for(auto [X,Y]:Eyes)
        for(int Id:F.Visible(X,Y)) Blocks.insert(Id);
    std::ofstream Out(File);
    Out<<std::setprecision(15)<<'[';
    int N=0;
    for(int Id:Blocks)
        for(const auto& P:F.Emit(Id))
        {
            if(std::none_of(std::begin(Eyes),std::end(Eyes),[&](auto Q){
                return std::hypot(P.X-Q.first,P.Y-Q.second)<=CullRadius(P.Type);})) continue;
            if(N++) Out<<",\n";
            Out<<'['<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.Yaw<<','<<P.Width<<','<<P.Height<<','<<P.Type<<']';
        }
    Out<<"]\n";
    Out.close();
    Check(Out.good());
    std::cout<<File<<" instances "<<N<<'\n';
}

void Scan(const Field& Old,const Field& New,const Grid& Delta,std::ostream& Log)
{
    struct Pool
    {
        Stream Window;
        std::map<int,std::vector<Plant>> Active;
        int Count=0;
        void Visit(const Field& FieldData,double X,double Y)
        {
            Window.Update(FieldData,X,Y,[this](int Slot,int Type){
                const auto& P=Active.at(Slot);
                Check(P.at(0).Type==Type);
                Count-=int(P.size());
                Active.erase(Slot);
            },[this](int Slot,int Type,const std::vector<Plant>& P){
                Check(P.at(0).Type==Type && Active.emplace(Slot,P).second);
                Count+=int(P.size());
            });
            Check(Window.Slots()<=Stream::MaxSlots);
        }
    };
    Pool Base,Patched;
    Log<<"x_m,y_m,old_instances,new_instances,delta_active_slots,loaded_extra,in_range_extra,in_range_triangles\n";
    int WorstSlots=0,WorstRendered=0,WorstTris=0,Loaded=0;
    const auto Visit=[&](double X,double Y)
    {
        Base.Visit(Old,X,Y);
        Patched.Visit(New,X,Y);
        std::set<Key> Installed;
        for(const auto& [K,Batch]:Patched.Active)
        {
            (void)K;
            for(const auto& P:Batch)
            {
                if(P.X>=-1560. || P.X<-1619. || P.Y<-1283. || P.Y>=-1165.) continue;
                const auto It=Delta.find(Cell(P));
                if(It==Delta.end()) continue;
                Check(Same(It->second,P) && Installed.insert(It->first).second);
            }
        }
        const int Instances=Patched.Count-Base.Count;
        Check(Instances==int(Installed.size()));
        int InRange=0,Tris=0;
        for(const auto& [K,P]:Delta)
            if(std::hypot(P.X-X,P.Y-Y)<=CullRadius(P.Type))
            {
                Check(Installed.count(K)==1);
                ++InRange;
                Tris+=P.Type<2 ? 196 : 198;
            }
        const int Slots=int(Patched.Active.size())-int(Base.Active.size());
        Loaded=std::max(Loaded,Instances);
        WorstSlots=std::max(WorstSlots,Slots);
        WorstRendered=std::max(WorstRendered,InRange);
        WorstTris=std::max(WorstTris,Tris);
        Log<<X<<','<<Y<<','<<Base.Count<<','<<Patched.Count<<','<<Slots<<','<<Instances<<','<<InRange<<','<<Tris<<'\n';
    };
    const auto& R=PosadkaNorthRoad::Road;
    for(int Dir:{1,-1})
    {
        for(int K=-90;K<=160;K+=5)
        {
            const auto P=R.At(Dir==1 ? K : 70-K);
            Visit(P.X,P.Y);
        }
        Visit(0.,0.);
    }
    std::cout<<"peak loaded "<<Loaded<<", additional active batches "<<WorstSlots
             <<", in range "<<WorstRendered<<", upper triangles "<<WorstTris<<'\n';
}
}

int main(int Argc,char** Argv)
{
    if(Argc!=3 && Argc!=5) return 2;
    Atomic();
    std::ifstream In(Argv[1],std::ios::binary|std::ios::ate);
    Check(In.good());
    Bytes Data(static_cast<size_t>(In.tellg()));
    In.seekg(0);
    Check(bool(In.read(reinterpret_cast<char*>(Data.data()),std::streamsize(Data.size()))));
    Field Before,After;
    Check(Before.Load(Data.data(),Data.size()));
    Check(After.Load(Data.data(),Data.size(),NorthGrass));
    const auto Delta=Inspect(Before,After);
    Check(After.Load(Data.data(),Data.size(),NorthGrass));
    const auto Again=Inspect(Before,After);
    for(const auto& [K,P]:Delta) Check(Same(P,Again.at(K)));
    if(Argc==5) { Export(Before,Argv[3]); Export(After,Argv[4]); }
    std::ofstream Log(Argv[2]);
    Scan(Before,After,Delta,Log);
    Log.close();
    Check(Log.good());
}
