// Из unreal/ с подготовленными P35H/P35G.
// c++ -std=c++20 -O2 -UNDEBUG -I Source/Posadka35 Tests/StepEdge.cpp -o /tmp/step
// /tmp/step <PosadkaData> <UtugData> > edge.csv
// Для сравнения с feba4d3 поставить -I <каталог с прежним PosadkaPlant.h>
// до -I Source/Posadka35 и добавить -DP35_BEFORE_CURB.
#define P35_PIVOT_PATHS_LIBRARY
#include "PivotPaths.cpp"

namespace
{
enum Path
{
    Turn,Stop,Reverse,Mirror,OtherSide,Plus3,Minus3,Down,Up,Forward,Flat,Slope,End,LostEdge,Miss,Count
};
// Лимиты регрессии в сантиметрах. Измеряем пересечение с любой подошвой
// и отрыв обеих. Первые 200 мс и следующие 200 мс учитываются раздельно.
// Обратный разворот, вторую сторону ступени и смещение кромки
// проверяем отдельно. На промахе одного луча поверхность не достраиваем.
struct Limits
{
    const char* Name;
    float Deep[2],High[2];
};
constexpr Limits Cases[]={
    {"turn",      {.05f,.45f}, {.65f,.75f}},
    {"stop",      {.10f,.10f}, {.65f,.25f}},
    {"reverse",   {.05f,.10f}, {.05f,.4f}},
    {"mirror",    {.05f,.35f}, {.35f,.7f}},
    {"other_side",{.05f,.10f},{.35f,.45f}},
    {"edge+3",    {.05f,.55f}, {.10f,.75f}},
    {"edge-3",    {.05f,.25f},{.05f,.75f}},
    {"down",      {.05f,.2f},  {1.3f,.25f}},
    {"up",        {.05f,1.7f}, {1.35f,.05f}},
    {"forward",   {.05f,.05f}, {.75f,.05f}},
    {"flat",      {.01f,.01f}, {.01f,.01f}},
    {"slope",     {2.55f,2.75f},{1.f,.2f}},
    {"gone",      {.01f,.01f}, {.01f,.05f}},
    {"lost_edge", {.05f,.01f}, {.5f,.15f}},
    {"miss",      {5.45f,.20f},{.65f,.75f}}
};
static_assert(std::size(Cases)==Count);

// Метры вдоль мировой X от исходной позиции. Профиль из FaceStage/Ground.inl.
// Нормаль нужна только лучам. Контроль геометрии видит всю поверхность.
struct Profile
{
    Path Kind;
    bool Gone=false;
    float Side() const {return Kind==Mirror || Kind==OtherSide ? -1.f:1.f;}
    float Across(float X) const {return X*Side()+(Kind==Plus3 ? -.03f:Kind==Minus3 ? .03f:0.f);}
    bool Upper(float X) const {return Kind!=Flat && Kind!=Slope && !Gone && Across(X)>0;}
    float Height(float X) const
    {
        if (Kind==Slope) return .40f*X;
        return Upper(X) ? .0675f+.125f*Across(X):0;
    }
    Floor Trace(float X,float Yaw) const
    {
        const float Grade=Kind==Slope ? .40f:Upper(X) ? .125f*Side():0;
        return {Height(X),Rotate(Vec{0,1,-Grade}.Unit(),-Yaw)};
    }
};

struct Result
{
    float Deep=0,High=0,Knee=0,Slip=0;
    int Contacts=0,Unsupported=0;
};

struct Frame
{
    Vec Knee[2]{};
    int N[2]{};
    float Low=999;
};

bool Run(const Model& M,const Library& G,bool Friend,int Hz,Path Kind)
{
    State S;
    Feet Ground;
    Root R{344.,-209.,82.,90.};
    const auto& Mesh=M.Parts[Body].Rest;
    std::vector<Vec> Previous(Mesh.size());
    const float Dt=1.f/Hz;
    const int N=Hz/5;
    Profile Road{Kind},Before=Road;
    Result Stats[3];
    Frame Last;
    int Misses=0;
    float Time=0;
    // Как в MomentFeet (Beat 2), без мимики и рук. После первых 200 мс
    // продолжаем путь ещё 200 мс, включая затухание поправки бордюра.
    // При резком стопе на 2/15 с отдельно проверяем стойку от 400 мс
    // до двух секунд, когда клип уже успел вернуться к покою.
    const int Final=Kind==Stop ? 2*Hz:2*N;
    for (int I=-Hz/3-N;I<=Final;++I)
    {
        Time+=Dt;
        if (I>0 && (Kind!=Stop || I<=2*Hz/15))
        {
            const double Step=std::min(Walk,1350.*I/Hz)/Hz;
            if (Kind==Down || Kind==Up) R.X+=Kind==Down ? -Step:Step;
            else R.Y+=Kind==Forward ? Step:-Step;
            if (I<=N) R.Yaw+=(Kind==Reverse || Kind==Mirror ? -420.:420.)/Hz;
        }
        S.Advance(R,Dt,false,0);
        Bones B{};
        PosadkaGait::UpperBody Motion;
        S.Act(Motion);
        G.Sample(Time,S.Phase,S.Move*S.Amplitude,S.Run,S.Air,0,2,B.data(),&Motion);
        PosadkaFooting::Align(M,B.data(),S.Run,S.Air,2);
        const float Yaw=R.Yaw*Rad;
        const Vec Shift{float(-209.-R.Y)*.01f,0,float(R.X-344.)*.01f};
        const auto World=[&](Vec P){return Shift+Rotate(P,Yaw);};
        // При исчезновении сразу обе пробы видят ровный пол. Во втором
        // случае бордюр кончается позже и один луч на один кадр промахивается.
        const int LostAt=Hz/10;
        Road.Gone=(Kind==End && I>0) || (Kind==LostEdge && I>=LostAt);
        int Rays=0;
        Ground.Apply(S,B.data(),M,2,[&](Vec A)
        {
            ++Rays;
            if ((Kind==LostEdge || Kind==Miss) && I==LostAt && Rays==1)
            {
                ++Misses;
                return Floor{0,{0,1,0},false};
            }
            return Road.Trace(World(A).Z,Yaw);
        });
        assert(Rays==(S.Cut ? 0:2));
        if (I<0) continue;
        assert(!S.Cut);
        Frame Now;
        Result& T=Stats[I>2*N ? 2:I>N];
        bool Loaded[2]{};
        for (size_t J=0;J<Mesh.size();++J)
        {
            const auto& V=Mesh[J];
            if (V.P.Y>.125f && std::abs(V.P.Y-.50f)>=.01f) continue;
            const int K=V.P.X<0;
            const Vec P=World(Bone(B.data(),V).Point(V.P));
            assert(P.Valid(3.f));
            if (V.P.Y>.125f)
            {
                Now.Knee[K]=Now.Knee[K]+P;
                ++Now.N[K];
                continue;
            }
            const float Gap=P.Y+.02f-Road.Height(P.Z);
            Now.Low=std::min(Now.Low,Gap);
            // Одна и та же вершина в полосе 8 мм над той же ступенью.
            const Vec Old=Previous[J];
            if (I && Road.Upper(P.Z)==Before.Upper(Old.Z) && std::abs(Gap)<=.008f &&
                std::abs(Old.Y+.02f-Before.Height(Old.Z))<=.008f)
            {
                T.Slip=std::max(T.Slip,100.f*Hz*std::hypot(P.X-Old.X,P.Z-Old.Z));
                Loaded[K]=true;
            }
            Previous[J]=P;
        }
        for (int K:{0,1})
        {
            assert(Now.N[K]);
            Now.Knee[K]=Now.Knee[K]*(1.f/Now.N[K]);
            if (!I) continue;
            const Vec Delta=Now.Knee[K]+Last.Knee[K]*(-1.f);
            T.Knee=std::max(T.Knee,100.f*Hz*std::sqrt(Delta.Size2()));
            T.Contacts+=Loaded[K];
        }
        assert(Now.Low<1.f);
#ifdef P35_EDGE_VIEW
#include "FaceStage/CurbView.inl"
#endif
        if (I)
        {
            T.Unsupported+=!Loaded[0] && !Loaded[1];
#ifndef P35_BEFORE_CURB
            // После торможения проверяем каждую сторону. Общий минимум
            // мог удерживать таз на высоте пятки и вывешивать вторую ногу.
            if (Kind==Stop && I>=Hz) assert(Loaded[0] && Loaded[1]);
#endif
            T.Deep=std::max(T.Deep,-100.f*Now.Low);
            T.High=std::max(T.High,100.f*Now.Low);
        }
        Last=Now;
        Before=Road;
    }
    assert(Misses==int(Kind==LostEdge || Kind==Miss));
    assert(Kind==Stop ? S.Speed==0.f:std::abs(S.Speed-Walk)<.01);
    bool Ok=true;
    const auto& L=Cases[Kind];
    for (int J=0;J<(Kind==Stop ? 3:2);++J)
    {
        const auto& T=Stats[J];
        std::printf("%s,%d,%s,%d,%d,%.4f,%.4f,%.4f,%.4f\n",Friend ? "Utug":"Tsarev",Hz,
            L.Name,200*J,T.Contacts,T.Slip,T.Knee,T.Deep,T.High);
#ifndef P35_BEFORE_CURB
        float Knee=J ? 570.f:490.f;
        if (Kind==Turn) Knee=J ? 515.f:415.f;
        if (Kind==Forward) Knee=J ? 370.f:290.f;
        if (Kind==Stop) Knee=J ? 210.f:390.f;
        float Slip=J ? 660.f:415.f;
        if (Kind==Turn) Slip=J ? 400.f:375.f;
        if (Kind==OtherSide || Kind==Reverse) Slip=J ? 335.f:375.f;
        if (Kind==Mirror) Slip=J ? 390.f:250.f;
        if (Kind==Stop) Slip=J==2 ? 12.f:J ? 110.f:375.f;
        if (T.Deep>L.Deep[J>0] || T.High>L.High[J>0] || T.Knee>Knee || T.Slip>Slip ||
            T.Contacts<(Kind==Turn ? N/2:N/3) || (J==2 && (T.Unsupported || T.Contacts<3*Hz-2)))
        {
            std::fprintf(stderr,"%s %d Hz %s +%d ms contacts=%d unsupported=%d slip=%.2f knee=%.2f deep=%.3f high=%.3f\n",
                Friend ? "Utug":"Tsarev",Hz,L.Name,200*J,T.Contacts,T.Unsupported,T.Slip,T.Knee,T.Deep,T.High);
            Ok=false;
        }
#endif
    }
    return Ok;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    std::puts("actor,hz,path,from_ms,contacts,slip_cm_s,knee_cm_s,deep_cm,high_cm");
    bool Passed=true;
    for (bool Friend:{false,true})
    {
        Model M;
        Load(M,std::filesystem::path(argv[1+int(Friend)])/"runtime"/(Friend ? "utug.rig":"hero.rig"));
        for (int Hz:{30,60,120}) for (int K=0;K<Count;++K) Passed&=Run(M,G,Friend,Hz,Path(K));
    }
    return Passed ? 0:1;
}
