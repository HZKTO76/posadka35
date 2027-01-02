// c++ -std=c++20 -O1 -pipe -s -UNDEBUG -I Source/Posadka35 Tests/StepCut.cpp -o /tmp/StepCut
// /tmp/StepCut <PosadkaData> <UtugData>
#define P35_PIVOT_PATHS_LIBRARY
#include "PivotPaths.cpp"

namespace
{
enum class Road { Edge, Flat, Miss, SkipLower };
float Height(float X){return X>0 ? .0675f+.125f*X:0.f;} // профиль StepEdge, м

struct Pose
{
    Bones B{};
    float Gap=2.f;
};

struct Test
{
    const Model& M;
    const Library& G;
    int Hz;
    State S;
    Feet Ground;
    Root R{344.,-209.,82.,90.};
    float Time=0;

    // В паузе вызовов нет. Как в Walker::Tick, первый такт после неё
    // получает только свой Dt и фактическое смещение капсулы.
    Pose Tick(Road Surface,float Gap=2.f)
    {
        R.Z=80.+Gap;
        Time+=1.f/Hz;
        S.Advance(R,1.f/Hz,false,0);
        Pose P{{},Gap};
        PosadkaGait::UpperBody Motion;
        S.Act(Motion);
        G.Sample(Time,S.Phase,S.Move*S.Amplitude,S.Run,S.Air,0,2,P.B.data(),&Motion);
        PosadkaFooting::Align(M,P.B.data(),S.Run,S.Air,Gap);
        const auto Raw=P.B;
        const float Yaw=float(R.Yaw*Rad);
        int Rays=0,Missed=0;
        Ground.Apply(S,P.B.data(),M,Gap,[&](Vec A)
        {
            ++Rays;
            const float X=float(R.X-344.)*.01f+Rotate(A,Yaw).Z;
            if (Surface==Road::Miss || (Surface==Road::SkipLower && X<=0))
            {
                ++Missed;
                return Floor{0,{0,1,0},false};
            }
            if (Surface==Road::Flat || X<=0) return Floor{};
            // Как в GroundAt, Hit.Z - R.Z + Gap. При изменении зазора
            // на ту же величину поднялась капсула, дорога осталась на месте.
            return Floor{Height(X),Rotate(Vec{0,1,-.125f}.Unit(),-Yaw)};
        });
        assert(Rays==(S.Cut ? 0:2));
        assert(Missed==(Surface==Road::SkipLower ? 1:Surface==Road::Miss ? Rays:0));
        if (S.Cut) assert(P.B==Raw);
        return P;
    }
};

// На одной и той же капсуле по X/Y и курсу сравниваем мировые точки
// подошв обеих сеток и колени. Зазор до пола у двух проходов может отличаться.
Vec Point(const Pose& P,const Vertex& V)
{
    const Vec A=Bone(P.B.data(),V).Point(V.P)+Vec{0,.01f*P.Gap,0};
    assert(A.Valid(3.f));
    return A;
}

float Difference(const Model& M,const Pose& A,const Pose& B)
{
    float Max=0;
    for (const auto& V:M.Parts[Body].Rest)
    {
        if (V.P.Y>.125f && std::abs(V.P.Y-.50f)>=.01f) continue;
        Max=std::max(Max,(Point(A,V)+Point(B,V)*(-1)).Size2());
    }
    return 1000.f*std::sqrt(Max);
}

struct Clearance
{
    float Lower,Higher; // два минимальных зазора, по одному на ботинок, мм
    float Worst() const {return std::max(std::abs(Lower),std::abs(Higher));}
};

Clearance SupportAt(const Model& M,const Pose& P,Road Surface)
{
    // Стойка при Yaw=90. Левая нога на возвышении. При промахах
    // сравниваем с резервной плоскостью, а не с неизвестным полом.
    float Low[2]{1,1};
    for (const auto& V:M.Parts[Body].Rest) if (V.P.Y<=.125f)
    {
        const Vec A=Point(P,V);
        const int I=V.P.X<0;
        Low[I]=std::min(Low[I],A.Y-(Surface==Road::Edge ? Height(A.X):0.f));
    }
    return {1000.f*std::min(Low[0],Low[1]),1000.f*std::max(Low[0],Low[1])};
}

void Run(const Model& M,const Library& G,int Hz,const char* Name)
{
    Test Base{M,G,Hz,{},{}};
    for (int I=0;I<Hz/2;++I) Base.Tick(Road::Edge);
    Test Control=Base;
    // Последний промах на ровной нижней площадке отменяет запоминание
    // края. Высота и нормаль совпадают с реальной пробой на ней.
    const Pose Rest=Base.Tick(Road::Edge),Without=Control.Tick(Road::SkipLower);
    assert(Rest.B==Without.B);
    assert(SupportAt(M,Rest,Road::Edge).Worst()<5.f);
    const Test NoEdge=Control;

    Test Turn=Base,Changed=Base;
    float Active=0,GapError=0;
    for (int I=1;I<=Hz/5;++I)
    {
        for (auto* T:{&Turn,&Control,&Changed})
        {
            T->R.Y-=std::min(Walk,1350.*I/Hz)/Hz;
            T->R.Yaw+=420./Hz;
        }
        const Pose P=Turn.Tick(Road::Edge);
        Active=std::max(Active,Difference(M,P,Control.Tick(Road::Edge)));
        const float Gap=I<=Hz/10 ? 3.5f:1.f;
        GapError=std::max(GapError,Difference(M,P,Changed.Tick(Road::Edge,Gap)));
    }
    // Проверяем, что на контрольном повороте край действительно работал.
    assert(Active>1.f && GapError<.5f);
    // После разворота переносим на метр. На склейке нет лучей и IK,
    // со следующего кадра поза должна совпадать с новой парой ног.
    Test Warp=Turn,Fresh{M,G,Hz,{},{}};
    Warp.R.X-=100.;
    Fresh.R=Warp.R;
    Fresh.Time=Warp.Time;
    for (int I=0;I<=Hz/5;++I)
    {
        const Pose P=Warp.Tick(Road::Flat),Q=Fresh.Tick(Road::Flat);
        assert(Warp.S.Cut==(I==0) && P.B==Q.B);
    }
    // Кадр невидимого героя. Advance вызывается, опоры сброшены,
    // поза не запрашивается. На открытии камеры фаза продолжается.
    Test Hidden=Turn;
    Hidden.S.Advance(Hidden.R,1.f/Hz,false,0);
    Hidden.Time+=1.f/Hz;
    Hidden.Ground.Reset();
    Test Visible=Hidden;
    Visible.Ground=Feet{};
    for (int I=0;I<=Hz/5;++I)
    {
        const Pose P=Hidden.Tick(Road::Flat),Q=Visible.Tick(Road::Flat);
        assert(!Hidden.S.Cut && P.B==Q.B);
    }

    // Отдельно сравниваем со сбросом ВСЕЙ опоры (Cold) и со сбросом
    // только оценки края в последней неподвижной позе (Neutral).
    for (int Shift:{0,5}) for (Road Surface:{Road::Edge,Road::Flat,Road::Miss})
    {
        Test Resume=Base,Cold=Base,Neutral=NoEdge;
        Cold.Ground=Feet{};
        Resume.R.Y-=Shift;
        Neutral.R=Cold.R=Resume.R;
        float First=0,Last=0,Error=0,Release=0;
        Clearance Start{};
        for (int I=0;I<=Hz;++I)
        {
            const Pose P=Resume.Tick(Surface),Q=Cold.Tick(Surface);
            assert(!Resume.S.Cut && !Cold.S.Cut);
            const Pose N=Neutral.Tick(Surface);
            if (Surface!=Road::Edge) assert(P.B==N.B);
            if (I==Hz/5) Release=SupportAt(M,P,Surface).Worst();
            if (!I)
            {
                assert(Resume.S.Distance==float(Shift));
                First=Difference(M,P,Q);
                Start=SupportAt(M,P,Surface);
            }
            if (I==Hz)
            {
                Last=Difference(M,P,Q);
                Error=SupportAt(M,P,Surface).Worst();
            }
        }
        // В первый такт остаётся сглаженная высота подошвы. При сдвиге
        // в 5 см за один такт State начинает шаг, после него обе стопы
        // должны вернуться на опору, независимо от частоты.
        const bool Edge=Surface==Road::Edge;
        assert(std::abs(Start.Lower)<4.f);
        assert(Last<.01f && Error<(Edge ? 5.f:2.f));
        assert(Start.Worst()<(Edge ? (Shift ? 20.f:5.f):75.f));
        assert(Release<(Shift ? 22.f:5.f));
        const char* Case=Surface==Road::Edge ? "edge":Surface==Road::Flat ? "gone":"miss";
        std::printf("%s,%d,%d,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
            Name,Hz,Shift,Case,Active,GapError,First,Last,Start.Lower,Start.Higher,Release,Error);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    std::puts("actor,hz,shift_cm,pause,edge_effect_mm,gap_delta_mm,cold_first_mm,cold_1s_mm,"
              "lower_first_mm,higher_first_mm,worst_200ms_mm,worst_1s_mm");
    for (int I:{0,1})
    {
        Model M;
        Load(M,std::filesystem::path(argv[1+I])/"runtime"/(I ? "utug.rig":"hero.rig"));
        for (int Hz:{30,60,120}) Run(M,G,Hz,I ? "Utug":"Tsarev");
    }
}
