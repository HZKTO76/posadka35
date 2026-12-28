// Standalone diagnosis on stock routes. No map edit, UE sweeps or perception.
// C++20 -O3 -I Source/Posadka35 -I Source/PosadkaBake/Private TrafficCorners.cpp -o /tmp/corners
// /tmp/corners Content/PosadkaData 60 [path apex_m trace.csv] > totals.csv
// A separate -I directory before Source/Posadka35 selects a candidate Pursuit header.
// MI63 and MI75 coverage in XY, not height or guaranteed road legality.
// Map © OpenStreetMap contributors, ODbL 1.0.
#include "PosadkaPursuit.h"
#include "PosadkaLineup.h"
#include "P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace
{
using namespace PosadkaTraffic;
using Path=std::filesystem::path;
constexpr double Tau=6.283185307179586;
struct XY { double X,Y; };

std::vector<std::uint8_t> Read(const Path& File)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    const auto Size=In.tellg();
    if(!In || Size<=0 || Size>128*1024*1024) throw std::runtime_error(File.string());
    std::vector<std::uint8_t> Data(static_cast<std::size_t>(Size));
    if(!In.seekg(0).read(reinterpret_cast<char*>(Data.data()),Size)) throw std::runtime_error(File.string());
    return Data;
}

struct Paving
{
    struct Triangle { XY A,B,C; double Det; unsigned Material; };
    std::unordered_map<int,std::vector<Triangle>> Grid;
    static int Cell(double X) { return int(std::floor(X/5.)); }
    static int Key(int I,int J) { return I*10000+J; }

    explicit Paving(const Path& Root)
    {
        std::ifstream In(Root/"runtime/world.json");
        const std::string World(std::istreambuf_iterator<char>(In),{});
        constexpr auto Center=R"("center":[)";
        std::size_t At=0;
        int Count=0;
        while((At=World.find(R"("mesh":"city_)",At))!=std::string::npos)
        {
            const auto Start=World.rfind(Center,At);
            if(Start==std::string::npos) throw std::runtime_error("tile missing");
            std::istringstream Input(World.substr(Start+std::strlen(Center),64));
            double X,Y;
            char Comma;
            if(!(Input>>X>>Comma>>Y) || Comma!=',') throw std::runtime_error("tile center");
            At+=8;
            const auto Name=World.substr(At,World.find('"',At)-At);
            const auto Data=Read(Root/"meshes"/(Name+".p35"));
            std::vector<PosadkaBake::FSection> Sections;
            if(const auto Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
            ++Count;
            for(const auto& S:Sections) if(S.Material==63 || S.Material==75)
            {
                const auto PointAt=[&](unsigned I) {
                    const auto V=S.Vertex(S.IndexAt(I));
                    return XY{(X+V.Position[0])*.01,(Y+V.Position[1])*.01};
                };
                for(unsigned I=0;I<S.NumIndices;I+=3)
                {
                    const auto A=PointAt(I),B=PointAt(I+1),C=PointAt(I+2);
                    const double D=(B.X-A.X)*(C.Y-A.Y)-(C.X-A.X)*(B.Y-A.Y);
                    if(std::abs(D)<1.e-9) continue;
                    for(int U=Cell(std::min({A.X,B.X,C.X}));U<=Cell(std::max({A.X,B.X,C.X}));++U)
                    for(int V=Cell(std::min({A.Y,B.Y,C.Y}));V<=Cell(std::max({A.Y,B.Y,C.Y}));++V)
                        Grid[Key(U,V)].push_back({A,B,C,D,S.Material});
                }
            }
        }
        if(Count!=221 || Grid.empty()) throw std::runtime_error("review world.json tile layout");
    }

    int Surface(XY P) const
    {
        const auto It=Grid.find(Key(Cell(P.X),Cell(P.Y)));
        if(It==Grid.end()) return 0;
        int Result=0;
        for(const auto& [A,B,C,D,MI]:It->second)
        {
            const double U=((P.X-A.X)*(C.Y-A.Y)-(P.Y-A.Y)*(C.X-A.X))/D;
            const double V=((P.Y-A.Y)*(B.X-A.X)-(P.X-A.X)*(B.Y-A.Y))/D;
            if(U>=-1.e-7 && V>=-1.e-7 && U+V<=1.+1.e-7)
            {
                if(MI==63) return 63;
                Result=75;
            }
        }
        return Result;
    }

    // Minimum contiguous surfaced width within 8 m either side, step 2 cm.
    double Width(const Route& R,double S) const
    {
        const auto P=R.At(S);
        if(!Surface({P.X,P.Y})) return 0.;
        const double H=R.Bearing(S),U=-std::sin(H),V=std::cos(H);
        double W=0.;
        for(double Sign:{-1.,1.}) for(int J=1;J<=400;++J)
        {
            const double Side=.02*Sign*J;
            if(!Surface({P.X+Side*U,P.Y+Side*V})) break;
            W+=.02;
        }
        return W;
    }
};

// Nearest point of a directed traffic.bin polyline. Distances are relative
// to the chosen apex, including at the wrap on routes 8 and 9.
struct Projection
{
    double At=0.,Gap=1.e9,Side=0.,U=0.,V=0.;
};
struct Strip
{
    struct Segment { Point A; double L,U,V; };
    std::vector<Segment> Segments;
    Strip(const Route& R,double Origin,double Range)
    {
        for(std::size_t K=1;K<R.Path.size();++K)
        {
            auto A=R.Path[K-1];
            const auto B=R.Path[K];
            const double L=B.S-A.S;
            A.S-=Origin;
            if(R.Loop) A.S=std::remainder(A.S+.5*L,R.Length)-.5*L;
            if(A.S<=Range && A.S+L>=-Range)
                Segments.push_back({A,L,(B.X-A.X)/L,(B.Y-A.Y)/L});
        }
    }
    Projection Nearest(XY P) const
    {
        Projection Best;
        for(const auto& [A,L,U,V]:Segments)
        {
            const double X=P.X-A.X,Y=P.Y-A.Y;
            const double D=std::clamp(X*U+Y*V,0.,L);
            const double Error=Sq(X-D*U,Y-D*V);
            if(Error<Best.Gap) Best={A.S+D,Error,Y*U-X*V,U,V};
        }
        Best.Gap=std::sqrt(Best.Gap);
        return Best;
    }
};

struct Bend { int Index; double S,Radius; };
std::vector<Bend> Select(const Flow& F)
{
    std::vector<Bend> Result;
    for(int I=0;I<int(F.Roads.size());++I)
    {
        const auto& R=F.Roads[I];
        std::vector<Bend> Candidates;
        for(double S=R.Loop ? 0. : 70.;S<R.Length-(R.Loop ? 0. : 45.);S+=.5)
        {
            const double Yaw=std::remainder(R.Bearing(S+3.)-R.Bearing(S-3.),Tau);
            if(std::abs(Yaw)>=6./18.) Candidates.push_back({I,S,6./Yaw});
        }
        std::stable_sort(Candidates.begin(),Candidates.end(),[](const auto& A,const auto& B){
            return std::abs(A.Radius)<std::abs(B.Radius); });
        std::vector<Bend> Peaks;
        for(auto B:Candidates)
        {
            if(std::none_of(Peaks.begin(),Peaks.end(),[&](auto A){
                return std::abs(R.Loop ? std::remainder(B.S-A.S,R.Length) : B.S-A.S)<=20.; }))
                Peaks.push_back(B);
        }
        for(auto B:Peaks) if(std::abs(B.Radius)>=6.) Result.push_back(B);
    }
    return Result;
}

struct Site
{
    Bend Curve;
    Strip Lane,Opposite;
    double MinWidth=16.,Spacing;
    Site(const Flow& F,const Paving& Map,Bend B):
        Curve(B),Lane(F.Roads[B.Index],B.S,100.),
        Opposite(F.Roads[B.Index^1],Reverse(F,B),50.)
    {
        const auto& R=F.Roads[B.Index];
        for(double S=-10.;S<=10.;S+=.5) MinWidth=std::min(MinWidth,Map.Width(R,B.S+S));
        const auto P=R.At(B.S);
        Spacing=Opposite.Nearest({P.X,P.Y}).Gap;
    }
    static double Reverse(const Flow& F,Bend B)
    {
        const auto P=F.Roads[B.Index].At(B.S);
        const auto Other=Strip(F.Roads[B.Index^1],0.,1.e6).Nearest({P.X,P.Y});
        if(Other.Gap>15.) throw std::runtime_error("check route pairing");
        return Other.At;
    }
};

#include "CornerGap.inl"

struct Stats
{
    double Gap=1.e6;
    int Samples=0,OffBody=0,OffWheel=0,OffCenter=0,CrossBody=0,CrossCenter=0,Contact=0,Soil=0;
    double FirstSpeed=-1.,ApexSpeed=-1.,Closest=100.,Peak=0.,Error=0.,Cut=0.,Out=0.,MaxAccel=0.;
    double MaxLeft=0.,MaxRight=0.,WorstAt=0.,WorstX=0.,WorstY=0.,MaxAlign=0.;
    int LastBody=0,LastWheel=0,LastCross=0;
    void Measure(const Site& SiteAt,const Paving& Map,const Pose& Car,int Model,Projection P)
    {
        const auto& B=SiteAt.Curve;
        const double C=std::cos(Car.Heading),S=std::sin(Car.Heading);
        const auto Local=[&](double X,double Y){return XY{Car.X+C*X-S*Y,Car.Y+S*X+C*Y};};
        const auto Oncoming=[&](XY Position,Projection Own){
            const auto Other=SiteAt.Opposite.Nearest(Position);
            // Conservative proxy for a centreline crossing. Count a point
            // closer to the opposite lane only while the lanes are opposed.
            return Own.Side<0. && Other.Gap<Own.Gap && Other.Gap<3. &&
                   Own.U*Other.U+Own.V*Other.V<-.65;
        };
        ++Samples;
        if(FirstSpeed<0.) FirstSpeed=Car.Speed;
        if(std::abs(P.At)<Closest) {Closest=std::abs(P.At); ApexSpeed=Car.Speed;}
        if(P.Gap>Error) {Error=P.Gap; WorstAt=P.At; WorstX=Car.X; WorstY=Car.Y;}
        MaxAlign=std::max(MaxAlign,std::abs(std::remainder(Car.Heading-std::atan2(P.V,P.U),Tau)));
        const double Into=std::copysign(1.,B.Radius)*P.Side;
        Cut=std::max(Cut,Into);
        Out=std::max(Out,-Into);
        Peak=std::max(Peak,Car.Speed);
        const int Center=Map.Surface({Car.X,Car.Y});
        OffCenter+=!Center;
        Soil+=Center==75;
        CrossCenter+=Oncoming({Car.X,Car.Y},P);
        LastBody=LastWheel=LastCross=0;
        const auto Box=Body(Car);
        for(double X:{-Box.HalfLength,0.,Box.HalfLength}) for(double Y:{-Box.HalfWidth,Box.HalfWidth})
        {
            const auto Q=Local(X,Y);
            const auto Own=SiteAt.Lane.Nearest(Q);
            MaxLeft=std::max(MaxLeft,-Own.Side);
            MaxRight=std::max(MaxRight,Own.Side);
            LastBody|=!Map.Surface(Q);
            LastCross|=Oncoming(Q,Own);
        }
        for(int I=0;I<4;++I)
        {
            // Nominal hubs, without suspension. Non-custom 2110 / Sport use
            // runtime/world.json "dps_wheel_*" positions in metres.
            const auto Hub=PosadkaLineup::Hub(I,Model);
            const auto Q=PosadkaLineup::CustomHubs(Model) ? Local(.01*Hub.X,.01*Hub.Y) :
                Local(I<2 ? 1.305 : -1.185,(I%2 ? 1. : -1.)*(I<2 ? .7277691927 : .7303615553));
            LastWheel|=!Map.Surface(Q);
        }
        OffBody+=LastBody;
        OffWheel+=LastWheel;
        CrossBody+=LastCross;
    }
};

void Run(Flow& F,const Site& At,const Encounter& Pair,const Paving& Map,int Hz,int Wet,int Unit,int Entry,bool Close,std::ostream* Trace)
{
    const auto& [Index,S,Radius]=At.Curve;
    const auto& R=F.Roads[Index];
    const bool Civil=Unit<0;
    using PosadkaPursuit::Chase;
    const int Model=Civil ? 4 : Chase::Model(Unit);
    F.Slots.fill({});
    F.Seconds=F.Remaining=0.;
    F.Counter=0;
    Chase C;
    C.SetStars(Unit+1);
    auto& A=F.Slots[0];
    auto& B=C.Units[std::max(Unit,0)];
    const double Start=S-(Entry==8 ? 28. : 70.);
    Pose& Car=Civil ? A.Car : B.Car;
    if(Civil) { A.Path=Index; A.S=R.Wrap(Start); A.Next=R.Near(Start); }
    else { B.Path=Index; B.S=R.Wrap(Start); }
    Car=R.Sample(Start,Model==18 ? 1 : Model==19 ? 6 : Model);
    Car.Speed=Entry;
    Stats T;
    const char* Status="timeout";
    int TrackChange=0;
    for(int K=1;K<=30*Hz;++K)
    {
        // Far: stationary visible marker 44 m past the apex. Near: moving
        // stimulus 24 m ahead initially, independent of the tested vehicle.
        const double Goal=Close ? Start+24.+Entry*(double(K)/Hz) : S+44.;
        auto Q=R.Sample(Goal,3);
        Q.Speed=Close && (R.Loop || Goal<R.Length) ? Entry : 0.;
        const auto Player=Body(Q);
        const double Old=Car.Heading;
        if(Civil) F.Advance(1./Hz,Player,nullptr,Wet);
        else C.Advance(1./Hz,F,Player,nullptr,false,Wet);
        if(!(Civil ? A.Active() : B.Active())) { Status="retired"; break; }
        if(!Civil && B.Path!=Index) { Status="route"; break; }
        if(!Civil && C.InSight && C.Ahead.Path!=Index) ++TrackChange;
        if((K*60)%Hz) continue;
        const auto P=At.Lane.Nearest({Car.X,Car.Y});
        if(P.At>=12.) { Status="ok"; break; }
        if(P.At< -12.) continue;
        T.Measure(At,Map,Car,Model,P);
        T.Gap=std::min(T.Gap,Pair.Gap(Car));
        T.Contact+=Touch(Car,Player);
        T.MaxAccel=std::max(T.MaxAccel,std::abs(std::remainder(Car.Heading-Old,Tau))*Car.Speed*std::min(Hz,60));
        if(Trace && K%(Hz/10)==0)
            *Trace<<Model<<','<<Wet<<','<<Entry<<','<<Close<<','<<double(K)/Hz<<','<<P.At<<','
                  <<Car.X<<','<<Car.Y<<','<<Car.Heading<<','<<Car.Speed<<','<<P.Side<<','
                  <<T.LastCross<<','<<T.LastBody<<','<<T.LastWheel<<'\n';
    }
    std::cout<<Hz<<','<<Index<<','<<S<<','<<Radius<<','<<At.Spacing<<','<<At.MinWidth<<','
        <<Model<<','<<Wet<<','<<Entry<<','<<Close<<','<<Status<<','<<TrackChange<<','<<T.Contact<<','
        <<T.Samples<<','<<T.FirstSpeed<<','<<T.ApexSpeed<<','<<T.Peak<<','<<T.MaxAccel<<','
        <<T.Error<<','<<T.Cut<<','<<T.Out<<','<<T.MaxLeft<<','<<T.MaxRight<<','<<T.MaxAlign*360./Tau<<','
        <<T.CrossCenter<<','<<T.CrossBody<<','<<T.OffCenter<<','<<T.OffWheel<<','<<T.OffBody<<','
        <<T.Soil<<','<<T.WorstAt<<','<<T.WorstX<<','<<T.WorstY<<','<<T.Gap<<'\n';
}
}

int main(int Argc,char** Argv)
{
    if(Argc!=3 && Argc!=6) return 1;
    const Path Root=Argv[1];
    const int Hz=std::stoi(Argv[2]);
    if(Hz!=30 && Hz!=60 && Hz!=120) return 1;
    const auto Data=Read(Root/"runtime/traffic.bin");
    Flow F;
    if(!F.Load(Data.data(),Data.size()) || F.Roads.size()!=10) return 1;
    F.Sites.clear();
    const Paving Map(Root);
    std::ofstream Trace;
    if(Argc==6)
    {
        Trace.open(Argv[5]);
        Trace<<std::setprecision(9)<<"model,wet,start_ms,near,t_s,station_delta_m,x_m,y_m,yaw_rad,speed_ms,side_m,opposing,body_off,wheel_off\n";
    }
    std::cout<<std::setprecision(8)<<"hz,path,station_m,radius_m,lane_gap_m,min_paved_m,model,wet,start_ms,near,status,target_changed,contacts,"
        "samples,entry_ms,apex_ms,peak_ms,yaw_v_ms2,max_error_m,cut_m,push_m,left_m,right_m,angle_deg,"
        "opp_center,opp_body,off_center,off_wheel,off_body,dirt_center,worst_delta_m,x_m,y_m,gap_m\n";
    const auto Sites=Select(F);
    int Count=0;
    for(auto B:Sites)
    {
        if(Argc==6 && (B.Index!=std::stoi(Argv[3]) || std::abs(B.S-std::stod(Argv[4]))>1.)) continue;
        const Site At(F,Map,B);
        const Encounter Pair(F,B);
        for(int Wet:{0,1}) for(int Unit:{-1,0,2,4}) for(int Entry:{8,18}) for(bool Close:{false,true})
            Run(F,At,Pair,Map,Hz,Wet,Unit,Entry,Close,Argc==6 ? &Trace : nullptr);
        ++Count;
    }
    std::cerr<<"sites "<<Count<<", runs "<<Count*32<<'\n';
    return Count && std::cout && (Argc==3 || Trace) ? 0 : 1;
}
