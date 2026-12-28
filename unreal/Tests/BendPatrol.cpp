// Из unreal после check_north.py, без UE, столкновений сцены и подвески.
// g++ -std=c++20 -O3 -I Source/Posadka35 -I Source/PosadkaBake/Private Tests/BendPatrol.cpp -o Saved/BendPatrol
// Saved/BendPatrol Content/PosadkaData Saved/North/After > Saved/BendPatrol.csv
// Для отключения профиля узкой улицы при том же пути указать --before. Обычный запуск требует проезда
// обеих частей улицы, соблюдения лимита у препятствий и удержания в полосе.
// Контроль в плане. Дороги © OpenStreetMap contributors, ODbL 1.0.
#include <PosadkaNorthLanes.h>
#include "PosadkaPursuit.h"
#include "PosadkaLineup.h"
#include "P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

namespace
{
using namespace PosadkaTraffic;
using PosadkaPursuit::Chase;
using PosadkaNorthRoad::XY;
using PosadkaNorthRoad::Nodes;
using Path=std::filesystem::path;

void Check(bool Ok)
{
    if(!Ok) throw std::runtime_error("BendPatrol");
}
std::vector<std::uint8_t> Read(const Path& File)
{
    std::ifstream Input(File,std::ios::binary);
    Check(bool(Input));
    return {std::istreambuf_iterator<char>(Input),{}};
}

struct Surface
{
    struct Tri { XY A,U,V; double Inverse; };
    std::unordered_map<int,std::vector<Tri>> Grid;
    static int Cell(double X) { return int(std::floor(X/4.)); }
    static int Key(int X,int Y) { return X*10000+Y; }
    // Центры city_95 и city_96 из runtime/world.json. Вторая плитка уже с проездом.
    void Tile(const Path& File,XY Center)
    {
        const auto Bytes=Read(File);
        std::vector<PosadkaBake::FSection> Parts;
        Check(!PosadkaBake::Parse(Bytes,Parts));
        for(const auto& S:Parts) if(S.Material==63)
        {
            const auto Vertex=[&](unsigned I)
            {
                const auto P=S.Vertex(S.IndexAt(I));
                return Center+XY{P.Position[0]*.01,P.Position[1]*.01};
            };
            for(unsigned I=0;I<S.NumIndices;I+=3)
            {
                const auto A=Vertex(I),B=Vertex(I+1),C=Vertex(I+2);
                const auto U=B-A,V=C-A;
                const double D=U.X*V.Y-U.Y*V.X;
                if(D>=-1.e-8) continue;
                for(int X=Cell(std::min({A.X,B.X,C.X}));X<=Cell(std::max({A.X,B.X,C.X}));++X)
                    for(int Y=Cell(std::min({A.Y,B.Y,C.Y}));Y<=Cell(std::max({A.Y,B.Y,C.Y}));++Y)
                        Grid[Key(X,Y)].push_back({A,U,V,1./D});
            }
        }
    }
    bool Asphalt(XY P) const
    {
        auto It=Grid.find(Key(Cell(P.X),Cell(P.Y)));
        if(It==Grid.end()) return false;
        for(const auto& T:It->second)
        {
            const auto D=P-T.A;
            const double U=(D.X*T.V.Y-D.Y*T.V.X)*T.Inverse;
            const double V=(D.Y*T.U.X-D.X*T.U.Y)*T.Inverse;
            if(U>=-1.e-7 && V>=-1.e-7 && U+V<=1.+1.e-7) return true;
        }
        return false;
    }
};

// Пересечение оси измеряем по исходной середине улицы, а не по тому,
// какой из экипажей сейчас ближе. Эталонный профиль 229 проходит через
// скругления до возможного локального бокового смещения полосы.
struct Projection { double S=0.,Gap=1.e6,Right=0.; };
Projection Nearest(const Route& R,XY Position,double Start,double End)
{
    Projection Best;
    const auto It=std::lower_bound(R.Path.begin()+1,R.Path.end(),Start,
        [](const PosadkaTraffic::Point& A,double At){return A.S<At;});
    for(auto K=It;K!=R.Path.end() && (K-1)->S<End;++K)
    {
        const auto& A=*(K-1);
        const double L=K->S-A.S,U=(K->X-A.X)/L,V=(K->Y-A.Y)/L;
        const XY D=Position-XY{A.X,A.Y};
        const double S=std::clamp(D.X*U+D.Y*V,0.,L);
        const double Gap=Sq(D.X-U*S,D.Y-V*S);
        if(Gap<Best.Gap) Best={A.S+S,Gap,D.Y*U-D.X*V};
    }
    Best.Gap=std::sqrt(Best.Gap);
    return Best;
}

struct Stats
{
    int Frames=0,OffHub=0,OffBody=0,CrossHub=0,CrossBody=0,Touching=0;
    double Peak=0.,Error=0.,Margin=100.,Worst=0.,Hump=0.,Pit=0.;
    void Measure(const Surface& Map,const Route& R,const Route& Axis,double Along,double Guess,int Sign,
                 const Pose& P,int Model,const Occupant& Player)
    {
        ++Frames;
        Peak=std::max(Peak,P.Speed);
        Touching+=Touch(P,Player);
        const double C=std::cos(P.Heading),S=std::sin(P.Heading);
        const auto Local=[&](double X,double Y){ return XY{P.X+C*X-S*Y,P.Y+S*X+C*Y}; };
        const auto Offset=[&](XY Q){
            return Sign*Nearest(Axis,Q,Guess-14.,Guess+14.).Right;
        };
        Error=std::max(Error,Nearest(R,{P.X,P.Y},Along-9.,Along+9.).Gap);
        bool Off=false,Crossed=false;
        const auto Box=Body(P);
        for(double X:{-Box.HalfLength,0.,Box.HalfLength}) for(double Y:{-Box.HalfWidth,Box.HalfWidth})
        {
            const auto Q=Local(X,Y);
            const double Space=Offset(Q);
            if(Space<Margin) { Margin=Space; Worst=Along; }
            Off|=!Map.Asphalt(Q);
            Crossed|=Space<0.;
        }
        OffBody+=Off;
        CrossBody+=Crossed;
        Off=Crossed=false;
        for(int I=0;I<4;++I)
        {
            const auto H=PosadkaLineup::Hub(I,Model);
            const auto Q=PosadkaLineup::CustomHubs(Model) ? Local(.01*H.X,.01*H.Y) :
                Local(I<2 ? 1.305 : -1.185,(I%2 ? 1. : -1.)*(I<2 ? .7277691927 : .7303615553));
            Off|=!Map.Asphalt(Q);
            Crossed|=Offset(Q)<0.;
        }
        OffHub+=Off;
        CrossHub+=Crossed;
    }
};

bool Run(const Flow& F,const Surface& Map,const Route& Axis,int Id,int Lane,int Wet,int Hz,double Speed,double Join)
{
    Chase C;
    C.SetStars(Id+1);
    const auto& R=F.Roads[Lane];
    const auto Forward=Lane==7;
    const double Begin=Forward ? Join-2. : 6.,End=Forward ? R.Length-7. : Join-2.;
    const double At205=Nearest(R,Nodes[0],0.,R.Length).S;
    const double At206=Nearest(R,Nodes[3],0.,R.Length).S;
    auto& A=C.Units[Id];
    A.Path=Lane; A.S=Begin; A.Car=R.Sample(Begin,Id==2 ? 1 : 6); A.Car.Speed=Speed;
    Stats T[2];
    int Lost=0;
    bool Done=false;
    for(int K=1;K<=Hz*80;++K)
    {
        const double Target=Begin+24.+Speed*K/Hz;
        auto Q=R.Sample(Target,3);
        Q.Speed=Target>=R.Length ? 0. : Speed;
        const auto Player=Body(Q);
        C.Advance(1./Hz,F,Player,nullptr,false,Wet);
        if(A.Path!=Lane || C.Count()!=1) break;
        if(A.S>=End) { Done=true; break; }
        if(K*60%Hz) continue;
        Lost+=!C.InSight;
        if(Forward ? A.S<At205 : A.S>At205) continue;
        const bool Bend=Forward ? A.S<=At206 : A.S>=At206;
        const double Guess=Axis.Length-(Forward ? R.Length-A.S : A.S);
        if(std::hypot(A.Car.X+1510.412755,A.Car.Y+1139.267050)<2.5)
            T[1].Hump=std::max(T[1].Hump,A.Car.Speed);
        if(Forward && std::abs(R.Length-A.S-60.4)<2.)
            T[1].Pit=std::max(T[1].Pit,A.Car.Speed);
        T[Bend ? 0 : 1].Measure(Map,R,Axis,A.S,Guess,Forward ? 1 : -1,A.Car,Chase::Model(Id),Player);
    }
    for(int I=0;I<2;++I)
    {
        const auto& M=T[I];
        std::cout<<Hz<<','<<Wet<<','<<Chase::Model(Id)<<','<<Lane<<','<<Speed<<','<<(I ? 229 : 299)<<','
                 <<Done<<','<<Lost<<','<<M.Frames<<','<<M.Peak<<','<<M.Error<<','<<M.Margin<<','<<M.Worst
                 <<','<<M.OffHub<<','<<M.CrossHub<<','<<M.OffBody<<','<<M.CrossBody<<','<<M.Touching<<','<<M.Hump<<','<<M.Pit<<'\n';
    }
    for(const auto& M:T)
        if(M.Frames==0 || M.OffHub || M.CrossHub || M.OffBody || M.CrossBody || M.Touching) return false;
    return Done && T[1].Hump>0. && T[1].Hump<=4.50001 && (!Forward || (T[1].Pit>0. && T[1].Pit<=7.20001));
}
}

int main(int Argc,char** Argv)
{
    const bool Before=Argc==4 && std::string_view(Argv[3])=="--before";
    if(Argc!=3 && !Before) return 2;
    const Path Root=Argv[1],After=Argv[2];
    const auto Data=Read(Root/"runtime/traffic.bin");
    Flow F;
    Check(F.Load(Data.data(),Data.size()));
    const double Old6=F.Roads[6].Length,Old7=F.Roads[7].Length;
    PosadkaNorthLanes::Extension Center(0.);
    const auto& Points=F.Roads[7].Path;
    Center.Build(Points.back(),Points[Points.size()-2]);
    Route Axis;
    Axis.Path=std::move(Center.Path);
    Axis.Length=Axis.Path.back().S;
    Check(PosadkaNorthLanes::Extend(F));
    F.Sites.clear();
    if(Before)
        for(int Id:{6,7}) F.Roads[Id].Narrow={};
    Surface Map;
    Map.Tile((std::filesystem::exists(After/"city_95.p35") ? After : Root/"meshes")/"city_95.p35",{-1430.,-1170.});
    Map.Tile(After/"city_96.p35",{-1690.,-1170.});
    std::cout<<std::setprecision(9)<<"fps,wet,model,lane,entry_mps,road,finished,lost_frames,samples,peak_mps,"
        "lane_error_m,margin_m,worst_s_m,hub_off,hub_cross,body_off,body_cross,contacts,hump_mps,pit_mps\n";
    int Failed=0;
    for(int Hz:{30,60,120}) for(int Wet:{0,1}) for(int Id:{0,2,4}) for(int Lane:{6,7})
        for(double Speed:{6.,10.,14.}) Failed+=!Run(F,Map,Axis,Id,Lane,Wet,Hz,Speed,Lane==6 ? F.Roads[6].Length-Old6 : Old7);
    std::cerr<<(Before ? "BendPatrol baseline misses " : "BendPatrol failed ")<<Failed<<" / 108\n";
    return std::cout && (Before || !Failed) ? 0 : 1;
}
