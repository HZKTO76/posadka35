// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Werror -pedantic Tests/ClipFlight.cpp -o ClipFlight
// ./ClipFlight Content/PosadkaData/runtime Saved/Rails/fleet [вариант] > ClipFlight.csv
// Один и тот же удар через BumperTrials. Стена и земля из DebrisFixture.
// Внутренние шаги кузова и обломков задаёт игровой PosadkaPanelClock.
// Сравниваем состояние каждого фрагмента на общих отсчётах с запуском 120 Гц.
#include "../Source/Posadka35/PosadkaClipMesh.h"
#include "BumperTrials.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include <iomanip>

namespace
{
using namespace DebrisFixture;
constexpr int Hatch2114=3;
using State=std::vector<Clip>;
using Track=std::vector<State>;

bool Equal(const Clip& A,const Clip& B)
{
    const auto Same=[](Vec U,Vec V){return U.X==V.X && U.Y==V.Y && U.Z==V.Z;};
    return A.Source==B.Source && A.Pin==B.Pin && A.Steel==B.Steel && A.Rest==B.Rest &&
           A.Length==B.Length && A.Width==B.Width && A.Thickness==B.Thickness &&
           A.Hits==B.Hits && A.Age==B.Age && Same(A.Position,B.Position) &&
           Same(A.Velocity,B.Velocity) && Same(A.Along,B.Along) && Same(A.Across,B.Across) && Same(A.Spin,B.Spin);
}

struct Stats
{
    int LampA=0,LampB=0,Grille=0,Steel=0,Hits=0,Rebound=0,Rest=0,Lost=0;
    double TopSpeed=0.,Last=0.,Through=0.,WallEdge=0.,Below=0.,Edge=0.;
    int MeshSamples=0;
    bool Valid=true;

    // Габариты отрисованного скола со скосами и изгибом стали. Высота
    // центра не гарантирует, что длинная сторона не прошла под асфальт.
    void Measure(const Clip& P)
    {
        if (!(P.Length>0. && P.Width>0. && P.Thickness>0.)) { Valid=false; return; }
        const double Before=std::max(Edge,WallEdge);
        ++MeshSamples;
        int Faces=0;
        ClipMesh(P,[&](Vec A,Vec B,Vec C,int)
        {
            ++Faces;
            for (Vec V:{A,B,C})
            {
                Valid&=std::isfinite(V.Squared());
                Edge=std::max(Edge,-V.Y);
                if (std::abs(V.X)<4. && V.Y<=2.5) WallEdge=std::max(WallEdge,V.Z-Wall);
            }
        });
        Valid&=Faces>0;
        if (std::max(Edge,WallEdge)>std::max(.001,Before))
            std::cerr<<"clip source "<<P.Source<<" pin "<<P.Pin<<" age "<<P.Age<<" hits "<<P.Hits
                     <<" rest "<<P.Rest<<" Y "<<P.Position.Y<<" Z "<<P.Position.Z
                     <<" below_mm "<<1000.*Edge<<" wall_mm "<<1000.*WallEdge<<'\n';
    }

    // Между кадрами 120 Гц сохраняем решатель неизменным. Уже летящие
    // осколки на независимой копии проходят три промежуточных подшага
    // 480 Гц. Четвёртый подшаг и новые сколы берём из рабочего Rack.
    void BetweenFrames(ClipFlight Copy,const Map& World)
    {
        for (int I=1;I<4 && Copy.Active();++I)
        {
            Copy.Step(1./480.,&World);
            for (const auto& Piece:Copy.Parts()) if (!Piece.Rest) Measure(Piece);
        }
    }

    void Observe(const State& Now,const State& Prev,const Rack& Panels)
    {
        Valid&=Now.size()<=ClipFlight::Capacity && Now.size()>=Prev.size();
        int Pins[3][4]{};
        for (std::size_t I=0;I<Now.size();++I)
        {
            const auto& P=Now[I];
            if (P.Source<3 || P.Source>5 || P.Pin<0 || P.Pin>3)
                throw std::runtime_error("unknown fragment source");
            Valid&=(Panels.Broken(P.Source)&(1<<P.Pin))!=0 && ++Pins[P.Source-3][P.Pin]<=2;
            if (I<Prev.size())
            {
                const auto& Q=Prev[I];
                Valid&=P.Hits>=Q.Hits && (!Q.Rest || Equal(Q,P));
                // Счётчик контактов включает и укладку на землю. Смена
                // знака вертикальной скорости отмечает настоящий отскок.
                if (P.Hits>Q.Hits && Q.Velocity.Y<0. && P.Velocity.Y>0.) ++Rebound;
            }
            Valid&=std::isfinite(P.Position.Squared()+P.Velocity.Squared()+P.Spin.Squared()+P.Age)
                && std::abs(P.Along.Squared()-1.)<1.e-8 && std::abs(P.Across.Squared()-1.)<1.e-8
                && std::abs(P.Across.Dot(P.Along))<1.e-8;
            TopSpeed=std::max(TopSpeed,Norm(P.Velocity));
            Below=std::max(Below,-P.Position.Y);
            if (std::abs(P.Position.X)<4. && P.Position.Y<=2.5)
                Through=std::max(Through,P.Position.Z-Wall);
            if (I>=Prev.size() || !Prev[I].Rest) Measure(P);
        }
    }

    void Finish(const State& Now)
    {
        for (const auto& P:Now)
        {
            LampA+=P.Source==3;
            LampB+=P.Source==4;
            Grille+=P.Source==5;
            Steel+=P.Steel;
            Hits+=P.Hits;
            Rest+=P.Rest;
            Lost+=P.Length<=0.;
            Last=std::max(Last,P.Age);
            Valid&=P.Rest && P.Hits>0 && P.Velocity.Squared()==0. && P.Spin.Squared()==0.
                 && P.Position.Y>=0. && P.Position.Y-P.Thickness*.5<.002;
        }
    }
};

bool Run(Bodies& Car,const Map& World,int Id,double Speed,int Side)
{
    Track Reference;
    Stats S;
    const State Empty;
    bool Clean=true,Same30=true,Same60=true,Repeat=true;
    const int ProfileId=Profile(Id,PosadkaLineup::Cars[Id].Base);
    const auto Repair=[&]()
    {
        const auto& Fragments=Car.Panels().Fragments;
        const auto Version=Fragments.Revision();
        Car.Repair();
        Clean&=Fragments.Revision()!=Version && Fragments.Parts().empty() && !Fragments.Active()
            && !Car.Panels().Active() && !Car.Shell().Active();
        for (int K=3;K<=5;++K) Clean&=!Car.Panels().Broken(K);
    };
    for (int FPS:{120,30,60,120})
    {
        const bool First=Reference.empty();
        BumperTrials::Hit(Car,ProfileId,Side,Speed,false);
        const auto& Pieces=Car.Panels().Fragments;
        double Clock=0.;
        bool Match=true;
        for (int Time=120/FPS;Time<=600;Time+=120/FPS)
        {
            if (First && Pieces.Active()) S.BetweenFrames(Pieces,World);
            Advance(Clock,1./FPS,Car.Shell(),Car.Panels(),{},{},World);
            const auto& Now=Pieces.Parts();
            if (First)
            {
                S.Observe(Now,Reference.empty() ? Empty : Reference.back(),Car.Panels());
                Reference.push_back(Now);
            }
            else
            {
                const auto& FrameAt=Reference.at(Time-1);
                Match&=std::equal(FrameAt.begin(),FrameAt.end(),Now.begin(),Now.end(),Equal);
            }
            if (First ? (Time>=120 && !(Time%4) && !Pieces.Active() && !Car.Shell().Active()) :
                        Time==int(Reference.size())) break;
        }
        if (First) S.Finish(Pieces.Parts());
        else if (FPS==30) Same30=Match;
        else if (FPS==60) Same60=Match;
        else Repeat=Match;
        Repair();
    }
    const int Count=S.LampA+S.LampB+S.Grille;
    // Дополнительный ремонт в полёте. После очистки обломки и старые
    // значения Broken не должны вернуться на следующем кадре.
    if (Count)
    {
        BumperTrials::Hit(Car,ProfileId,Side,Speed,false);
        double Clock=0.;
        Advance(Clock,.1,Car.Shell(),Car.Panels(),{},{},World);
        const auto& Fragments=Car.Panels().Fragments;
        Clean&=Fragments.Active() && !Fragments.Parts().empty();
        Repair();
        Advance(Clock,.1,Car.Shell(),Car.Panels(),{},{},World);
        Clean&=Fragments.Parts().empty() && !Fragments.Active();
    }
    const bool Sources=Speed<=3. ? !Count : S.Rebound>0 && S.Grille>0 && (Side<0 ? S.LampA>S.LampB :
                       Side>0 ? S.LampB>S.LampA : S.LampA>0 && S.LampB>0 && S.Steel>0);
    const bool Ok=S.Valid && Sources && Same30 && Same60 && Repeat && Clean && !S.Lost &&
                  S.Through<1.e-8 && S.Below<1.e-8 && S.WallEdge<=.001 && S.Edge<=.001;
    std::cout<<Id<<','<<PosadkaLineup::Cars[Id].Spec.Type<<','<<Speed<<','<<Side<<','<<Count<<','
             <<S.LampA<<','<<S.LampB<<','<<S.Grille<<','<<S.Steel<<','<<S.Hits<<','<<S.Rebound<<','
             <<S.Rest<<','<<S.Lost<<','<<S.TopSpeed<<','<<S.Last<<','<<S.Through*1000.<<','<<S.Below*1000.
             <<','<<S.Edge*1000.<<','<<S.WallEdge*1000.<<','<<S.MeshSamples<<','<<Same30<<','<<Same60<<','<<Repeat<<','<<Clean<<','<<Ok<<'\n'<<std::flush;
    if (!Ok) std::cerr<<"failed variant "<<Id<<" speed "<<Speed<<" side "<<Side<<'\n';
    return Ok;
}

bool Model(int Id,const fs::path& Data,const fs::path& Fleet)
{
    const auto& Entry=PosadkaLineup::Cars[Id];
    Bodies Car;
    if (!Car.Load(Entry.Base,Read(Data/(std::string(Bodies::File(Entry.Base))+".soft"))) ||
        !Car.Select(Entry.Base,Id)) throw std::runtime_error("car");
    const auto World=FromPanels(Fleet/std::to_string(Id),Bodies::File(Entry.Source));
    bool Good=Run(Car,World,Id,Trial.Speed,0);
    if (Id==Hatch2114)
        for (double Speed:{3.,13.,Trial.Speed,25.})
            for (int Side:{0,-1,1})
                if (Side || Speed!=Trial.Speed) Good&=Run(Car,World,Id,Speed,Side);
    return Good;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3 && argc!=4) return 2;
    const int First=argc==4 ? std::stoi(argv[3]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(8)<<"variant,car,m_s,side,clips,lamp3,lamp4,grille,steel,contacts,rebound_y,"
        "rest,lost,peak_m_s,last_age_s,wall_center_mm,below_center_mm,below_mesh_mm,wall_mesh_mm,mesh_samples,match30,match60,repeat120,repair,ok\n";
    bool Good=true;
    for (int I=First;I<(argc==4 ? First+1 : PosadkaLineup::Count);++I)
        Good&=Model(I,argv[1],argv[2]);
    return Good && std::cout.flush() ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
