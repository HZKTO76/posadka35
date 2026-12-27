// Автономная проверка облёта «Сарая». Вход из tools/test/unreal-rail.mjs, выход JSON для кадров.
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaPartCursor.h"
#include "../Source/Posadka35/PosadkaPartsTour.h"
#include <iomanip>
#include <iterator>

namespace
{
using namespace PosadkaOrbit;
using PosadkaRail::Stops;
constexpr int Fps=60;
constexpr int Count=int(std::size(Stops));
static_assert(Count==PosadkaRail::Count);

PosadkaStyle::Catalog Catalog()
{
    // В общей фикстуре есть отдельные планы осей, но нет option.view у деталей кузова.
    int N;
    std::cin>>N;
    assert(std::cin && N>0 && N<5000);
    struct Row { std::string Id; int Index; View Plan; };
    std::vector<Row> Views(N);
    for (auto& [Id,Index,V]:Views)
    {
        std::cin>>Id>>Index>>V.Yaw>>V.Pitch>>V.Dist>>V.T.X>>V.T.Y>>V.T.Z>>V.Duration;
        assert(std::cin && V.Dist>0);
    }
    std::string Line;
    std::getline(std::cin,Line);
    PosadkaStickers::Editor Editor;
    auto C=PosadkaFixture::Read(Editor);
    for (const auto& [Id,Index,V]:Views)
    {
        const int S=C.SectionOf(Id);
        assert(S>=0 && Index>=0 && Index<int(C.Slots[S].Options.size()));
        C.Slots[S].Options[Index].Pose=V;
    }
    return C;
}

struct Node
{
    Vec Point;
    View Plan,Detail,Inspect;
};
using Nodes=std::array<Node,Count>;
Nodes Build(PosadkaStyle::Catalog& C)
{
    Nodes Result{};
    const auto Anchors=C.Points();
    for (int I=0;I<Count;++I)
    {
        auto& N=Result[I];
        if (!I)
        {
            N.Plan=N.Detail=PosadkaRail::Plan(I);
            continue;
        }
        PosadkaRail::Cursor Cursor;
        const bool Focused=Cursor.Focus(C,I,false);
        assert(Focused);
        N.Plan=Cursor.ViewFor(C);
        const int S=Cursor.Section,Axle=Cursor.Axle;
        const auto P=std::find_if(Anchors.begin(),Anchors.end(),[&](const PosadkaPins::Anchor& A)
        {
            return A.Section==S && A.Axle==Axle;
        });
        assert(S>=0 && P!=Anchors.end());
        N.Point=P->Point;
        C.Target=Axle==1?PosadkaStyle::Axle::Rear:PosadkaStyle::Axle::Front;
        C.Focus(S);
        N.Detail=C.View();
        N.Inspect=C.Detail();
        assert(N.Detail.Dist>0 && C.Index==0);
    }
    return Result;
}

void Check(const Shot& S,bool Zoom=false)
{
    const Vec E=S.Eye;
    assert(std::isfinite(S.Fov+S.Target.Length()+E.Length()) && S.Fov>(Zoom?18.:50.) && S.Fov<120);
    assert(E.Z>=12-1e-6 && E.Z<=445.001 && std::abs(E.X)<=760.001 && std::abs(E.Y)<=760.001);
    assert(std::abs(E.X)>=254.999 || std::abs(E.Y)>=115.999 || E.Z>=205.999);
    assert((E-S.Target).Length()>41.9);
}
void Vector(Vec V)
{
    std::cout<<V.X<<','<<V.Y<<','<<V.Z;
}
void Write(const Shot& S,bool Zoom=false)
{
    Check(S,Zoom);
    std::cout<<'[';
    Vector(S.Eye);
    std::cout<<',';
    Vector(S.Target);
    std::cout<<','<<S.Fov<<']';
}
Camera Settle(View P,bool Detail)
{
    Camera Rig;
    Rig.ShowCard(Detail);
    Rig.Look(P);
    Rig.Tick(2);
    assert(!Rig.Flying());
    return Rig;
}

void CheckMarkers(PosadkaStyle::Catalog C)
{
    for (int I=1;I<Count;++I)
    for (bool Flip:{false,true})
    {
        PosadkaRail::Cursor Cursor;
        assert(Cursor.Focus(C,I,Flip));
        const auto& Slot=C.Slots[Cursor.Section];
        C.Target=Cursor.Axle==1?PosadkaStyle::Axle::Rear:PosadkaStyle::Axle::Front;
        C.Focus(Cursor.Section);
        for (int K=0;K<int(Slot.Options.size());++K)
        {
            // Проверяем не только штатные крепления: выхлоп может выйти на борт,
            // у удлинителя другая кромка, у зеркала — иная точка на крыле.
            C.Pick(K);
            C.Installed=C.Draft;
            const auto A=C.Points();
            const auto Frame=Settle(Cursor.ViewFor(C),false).Tick(0);
            Check(Frame);
            for (double Width:{1280.,1920.})
            {
                const double Height=Width*9/16;
                const auto Marks=PosadkaPins::Project(A,Frame,Width,Height,Cursor.Section,Cursor.Axle);
                assert(!Marks.empty());
                const auto& Active=Marks.front();
                if (Active.Section!=Cursor.Section || Active.Axle!=Cursor.Axle)
                    std::cerr<<Stops[I].Id<<" option "<<K<<" flip "<<Flip<<" at "<<Width<<'\n';
                assert(Active.Section==Cursor.Section && Active.Axle==Cursor.Axle);
                assert(Active.X>=23 && Active.X<=Width-23 && Active.Y>=30 && Active.Y<=Height-96);
                for (int J=0;J<int(Marks.size());++J)
                {
                    const auto& M=Marks[J];
                    assert(PosadkaPins::Pick(Marks,M.X,M.Y)==J);
                    for (int L=0;L<J;++L)
                        assert(std::hypot(M.X-Marks[L].X,M.Y-Marks[L].Y)>=43.-1e-8);
                }
            }
        }
        C.Factory(C.Installed);
    }
}

void CheckInspection(PosadkaStyle::Catalog C)
{
    using A=PosadkaStyle::Action;
    const auto Saved=C.Installed;
    int Covered=0;
    for (int I=0; I<int(C.Slots.size()); ++I)
    {
        C.Focus(I);
        PosadkaStyle::Card Panel{1280,720,C.Current().Wheel()?475.f:120.f,673};
        const bool Supported=C.Detail().Dist>0;
        assert((Panel.Pick(C).Command==A::Magnify)==Supported);
        C.Do(A::Magnify);
        assert(C.Magnified==Supported);
        if (!Supported) continue;
        ++Covered;
        Panel.X=120;
        assert(Panel.Pick(C).Command==A::Magnify);
        for (int K=0; K<int(C.Current().Options.size()); ++K)
        {
            C.Pick(K);
            const auto Chosen=C.Draft;
            const auto V=C.View();
            assert(V.Dist>0 && V.Lens>0 && C.Magnified);
            for (bool Flip:{false,true})
            {
                auto Normal=C.NormalView(),Zoom=V;
                if (Flip) { Normal.Yaw=-Normal.Yaw; Zoom.Yaw=-Zoom.Yaw; }
                auto Rig=Settle(Normal,true);
                Rig.ShowCard(false);
                Rig.Look(Zoom);
                auto Prev=Rig.Tick(0);
                for (int F=0; F<Fps*2; ++F)
                {
                    const auto S=Rig.Tick(1./Fps);
                    Check(S,true);
                    assert(std::abs(S.Fov-Prev.Fov)<2.8);
                    Prev=S;
                }
                assert(!Rig.Flying() && Rig.Tick(0).Fov<50);
                Rig.ShowCard(true);
                Rig.Look(Normal);
                Rig.Tick(.16);
                const auto Before=Rig.Tick(0);
                Rig.ShowCard(false);
                Rig.Look(Zoom);
                assert(std::abs(Before.Fov-Rig.Tick(0).Fov)<1.e-6);
                Rig.Tick(2.);
                assert(std::abs(Prev.Fov-Rig.Tick(0).Fov)<1.e-6);
            }
            C.Do(A::Magnify);
            assert(!C.Magnified && C.View().Lens==0 && C.Draft==Chosen && C.Installed==Saved);
            C.Do(A::Magnify);
        }
        C.Do(A::List);
        assert(C.Listing && !C.Magnified);
        C.Do(A::Close);
        assert(!C.Magnified && C.Installed==Saved);
    }
    assert(Covered>=16);
}

void CheckInterruptions(const Nodes& N)
{
    for (int I=0;I<Count;++I)
    for (int J:Stops[I].Next)
    {
        assert(J>=0 && J<Count && J!=I);
        // Прерываем перелёт и возвращаемся на исходную точку либо сразу открываем карточку.
        for (bool Open:{false,true})
        {
            Camera Rig=Settle(N[I].Plan,false);
            Rig.Look(N[J].Plan);
            for (int K=0;K<Fps/4;++K) Check(Rig.Tick(1./Fps));
            const auto Before=Rig.Tick(0);
            const View Aim=Open?N[J].Detail:N[I].Plan;
            Rig.ShowCard(Open);
            Rig.Look(Aim);
            const auto After=Rig.Tick(0);
            assert((After.Eye-Before.Eye).Length()<1e-6 && (After.Target-Before.Target).Length()<1e-6);
            for (int K=0;K<2*Fps;++K) Check(Rig.Tick(1./Fps));
            const auto End=Rig.Tick(0),Goal=Settle(Aim,Open).Tick(0);
            assert(!Rig.Flying() && (End.Eye-Goal.Eye).Length()<1e-6 && (End.Target-Goal.Target).Length()<1e-6);
        }
    }
}

void Path(Camera Rig,View P,bool ChangeCard=false,bool Show=false)
{
    std::cout<<'[';
    const auto First=Rig.Tick(0.);
    Rig.ShowCard(Show);
    Rig.Look(P);
    Write(First,Rig.Pose().Lens>0);
    int Frames=0;
    do
    {
        std::cout<<',';
        Write(Rig.Tick(1./Fps),P.Lens>0);
        ++Frames;
        assert(Frames<=2*Fps);
    } while (Rig.Flying() || (ChangeCard && Frames<2*Fps/5));
    const auto End=Rig.Tick(0),Goal=Settle(P,Show).Tick(0);
    assert((End.Eye-Goal.Eye).Length()<1e-6 && (End.Target-Goal.Target).Length()<1e-6);
    std::cout<<']';
}
}

int main()
{
    auto C=Catalog();
    const auto N=Build(C);
    CheckMarkers(C);
    CheckInspection(C);
    CheckInterruptions(N);
    std::cout<<std::setprecision(12)<<"{\"fps\":"<<Fps<<",\"nodes\":[";
    for (int I=0;I<Count;++I)
    {
        const auto& Stop=Stops[I];
        if (I) std::cout<<',';
        std::cout<<"{\"id\":"<<std::quoted(Stop.Id)<<",\"label\":"<<std::quoted(Stop.Label)<<",\"point\":[";
        Vector(N[I].Point);
        std::cout<<"],\"neighbors\":[";
        for (int J=0;J<4;++J) std::cout<<(J?",":"")<<Stop.Next[J];
        std::cout<<"],\"pose\":";
        Write(Settle(N[I].Plan,false).Tick(0));
        std::cout<<",\"detail\":";
        Write(Settle(N[I].Detail,I!=0).Tick(0));
        if (N[I].Inspect.Dist>0)
        {
            std::cout<<",\"inspect\":";
            Write(Settle(N[I].Inspect,false).Tick(0),true);
        }
        std::cout<<'}';
    }
    std::cout<<"],\"tour\":[";
    // Автономный просмотрщик входит в карточку сразу. Сворачиваем
    // последовательные входы/возвраты и убираем только время этих переходов.
    using Act=PosadkaStyle::Action;
    Act Previous=Act::None;
    double Last=0,Skipped=0;
    for (const auto& E:PosadkaRail::PartsTour::Script)
    {
        const bool Nested=(E.Action==Act::Open || E.Action==Act::Close) && E.Action==Previous;
        if (Nested) Skipped+=E.At-Last;
        Last=E.At;
        Previous=E.Action;
        if (Nested) continue;
        if (&E!=PosadkaRail::PartsTour::Script) std::cout<<',';
        const char* Buttons[]={"left","right","up","down"};
        const char* Name=E.Arrow>=0 ? Buttons[E.Arrow] : E.Action==Act::TogglePins ? "toggle" :
            E.Action==Act::Open ? "open" : E.Action==Act::NextOption ? "next" : "close";
        std::cout<<'['<<E.At-Skipped<<','<<std::quoted(Name)<<']';
    }
    std::cout<<"],\"paths\":{";
    bool FirstPath=true;
    auto Emit=[&](const std::string& Name,Camera From,View To,bool Card=false,bool Show=false)
    {
        if (!FirstPath) std::cout<<',';
        FirstPath=false;
        std::cout<<std::quoted(Name)<<':';
        Path(From,To,Card,Show);
    };
    for (int I=0;I<Count;++I)
    {
        const auto From=Settle(N[I].Plan,false);
        const auto Prefix=std::to_string(I)+"-";
        for (int J=0;J<Count;++J)
            if (I!=J) Emit(Prefix+std::to_string(J),From,N[J].Plan);
        if (!I) continue;
        if (N[I].Inspect.Dist>0)
            Emit(Prefix+"inspect",Settle(N[I].Detail,true),N[I].Inspect,true,false);
        Emit(Prefix+"in",From,N[I].Detail,true,true);
        Emit(Prefix+"out",Settle(N[I].Detail,true),N[I].Plan,true,false);
    }
    std::cout<<"},\"sides\":{";
    FirstPath=true;
    // В малярной камеру сдвигает колонка со шкалами. Вход и выход
    // считаем из каждого ракурса, включая оба борта редактора надписей.
    C.Close();
    const auto Painting=[](int Side){return Side==2 || Side>=4;};
    const auto EditorView=[&](int Side)
    {
        return Painting(Side) ? C.PaintView(Side==2 ? 0 : Side-3) : StickerView(Side);
    };
    for (int Side=1;Side<=7;++Side)
    {
        const auto SideName="s"+std::to_string(Side);
        const auto SideView=EditorView(Side);
        const auto From=Settle(SideView,Painting(Side));
        for (int I=0;I<Count;++I)
        {
            const auto Id=std::to_string(I);
            Emit(Id+"-"+SideName,Settle(N[I].Plan,false),SideView,Painting(Side),Painting(Side));
            Emit(SideName+"-"+Id,From,N[I].Plan,Painting(Side),false);
        }
        for (int To=1;To<=7;++To)
            if (Side!=To) Emit(SideName+"-s"+std::to_string(To),From,EditorView(To),Painting(Side)!=Painting(To),Painting(To));
    }
    // У зеркал есть крепление на крыле, а выпуск встречается и перед
    // задней аркой. Берём фактический ракурс каждого варианта из каталога.
    std::cout<<"},\"variants\":{";
    FirstPath=true;
    for (int I:{PosadkaRail::Mirror,PosadkaRail::Exhaust})
    {
        C.Focus(C.SectionOf(Stops[I].Id));
        const int Size=int(C.Current().Options.size());
        for (int J=0; J<Size; ++J)
        {
            C.Pick(J);
            const auto V=C.View(), Z=C.Detail();
            const auto Prefix=std::to_string(I)+"-"+std::to_string(J)+"-";
            Emit(Prefix+"in",Settle(N[I].Plan,false),V,true,true);
            Emit(Prefix+"out",Settle(V,true),N[I].Plan,true,false);
            if (Z.Dist>0) Emit(Prefix+"inspect",Settle(V,true),Z,true,false);
            for (int K=0; K<Size; ++K)
            {
                C.Pick(K);
                auto To=C.View();
                if (I==PosadkaRail::Exhaust) To.Duration=0;
                Emit(Prefix+std::to_string(K),Settle(V,true),To,false,true);
                if (Z.Dist>0) Emit(Prefix+std::to_string(K)+"-macro",Settle(Z,false),C.Detail());
            }
        }
    }
    std::cout<<"}}\n";
}
