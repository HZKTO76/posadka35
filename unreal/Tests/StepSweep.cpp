// Бордюр после отмены жеста. Как в StepEdge, но в обоих направлениях
// и с разной высотой, положением кромки и стороной промаха луча.
// Из unreal/ после подготовки P35G и обоих P35H.
// c++ -std=c++20 -O3 -pipe -UNDEBUG -I Source/Posadka35 Tests/StepSweep.cpp -o /tmp/StepSweep
// /tmp/StepSweep <PosadkaData> <UtugData> > StepSweep.csv
// /tmp/StepSweep <PosadkaData> <UtugData> --diagonal > StepDiagonal.csv
#define P35_PIVOT_PATHS_LIBRARY
#include "PivotPaths.cpp"

namespace
{
// Мировая X в метрах от начала поворота соответствует Z в P35.
// Уступ высотой Height в точке Shift, за ним уклон Grade в сторону Side.
// Plane — единая плоскость с уклоном вдоль мировой X без перепада.
enum Case {Edge,Plane,Gone,Lost,Miss};

struct Profile
{
    Case Kind;
    int Side;  // +1 — высокая сторона справа от Shift по X, -1 — слева
    float Shift,Height,Grade;
    int LostRay=0;
    bool Removed=false;

    float Across(float X) const {return (X-Shift)*Side;}
    bool OnTop(float X) const {return Kind!=Plane && !Removed && Across(X)>0.f;}
    float At(float X) const
    {
        if (Kind==Plane) return X*Grade;
        return OnTop(X) ? Height+Grade*Across(X):0.f;
    }
    float Rate(float X) const {return Kind==Plane ? Grade:OnTop(X) ? Grade*Side:0.f;}
    // Независимо проверяем высоту пробы в см UE и знак нормали
    // по перепаду на 2 мм там, где обе точки на одной площадке.
    Floor Trace(float X,float Angle) const
    {
        const Floor F{At(X),Rotate(Vec{0,1,-Rate(X)}.Unit(),-Angle)};
        const Vec Normal=Rotate(F.Normal,Angle);
        const float H=.001f;
        if (OnTop(X+H)==OnTop(X-H))
        {
            const float G=(At(X+H)-At(X-H))/(2.f*H);
            assert(std::abs(Normal.X)<2.e-6f && std::abs(Normal.Z/Normal.Y+G)<2.e-5f);
        }
        const double U=100.*X,EdgeX=100.*Shift;
        const bool Upper=!Removed && (Side>0 ? U>EdgeX:U<EdgeX);
        const double World=80.+(Kind==Plane ? U*Grade:Upper ? 100.*Height+std::abs(U-EdgeX)*Grade:0.);
        assert(std::abs(World-80.-100.*F.Height)<.00002);
        return F;
    }
};

// Вход в Feet для одинаковых героя, частоты и направления зависит
// только от движения капсулы и клипа. Результат IK заново считаем
// на каждой поверхности, включая разминку перед первым кадром.
struct Pose
{
    int Tick;
    State S;
    Bones B;
    float Angle,Shift;
};
using Track=std::vector<Pose>;

Track Make(const Model& M,const Library& G,int Hz,int Spin)
{
    Track Path;
    State S;
    Root R{344.,-209.,82.,90.};
    const float Dt=1.f/Hz;
    const int N=Hz/5;
    float Time=0;
    for (int I=-Hz/3-N;I<=2*N;++I)
    {
        Time+=Dt;
        if (I>0)
        {
            R.Y-=std::min(Walk,1350.*I/Hz)/Hz;
            if (I<=N) R.Yaw+=Spin*420./Hz;
        }
        S.Advance(R,Dt,false,0);
        Bones B{};
        PosadkaGait::UpperBody Motion;
        S.Act(Motion);
        G.Sample(Time,S.Phase,S.Move*S.Amplitude,S.Run,S.Air,0,2,B.data(),&Motion);
        PosadkaFooting::Align(M,B.data(),S.Run,S.Air,2);
        Path.push_back({I,S,B,float(R.Yaw*Rad),float(-209.-R.Y)*.01f});
    }
    return Path;
}

struct Result
{
    float Deep=0,High=0,Slip=0,Knee=0,DeepNormal=0;
    int Contacts=0,Unsupported=0,PeakAt=0,PeakLeg=0;
    int TopMisses=0;
};

struct Frame
{
    Vec Knee[2]{};
    int N[2]{};
    float Low=999;
};

void Run(const Model& M,const Track& Path,bool Friend,int Hz,int Spin,Profile Road,int Degrees,
         [[maybe_unused]] const Model& Full)
{
    // Поворачиваем кромку вокруг исходной позиции на Degrees по Yaw UE.
    // По умолчанию кромка идёт вдоль Y, поперечная ось совпадает с X UE.
    // При повороте шкала высоты задаётся по нормали в плане. Для скорости
    // оставляем сами вершины в мировых координатах.
    const float Angle=float(Degrees*Rad);
    const Vec Axis=Rotate({0,0,1},Angle);
    const auto Project=[&](Vec P){return Degrees ? P.Dot(Axis):P.Z;};
    Feet Ground;
    const auto& Mesh=M.Parts[Body].Rest;
    std::vector<Vec> Previous(Mesh.size());
    const int N=Hz/5;
    Profile Before=Road;
    Result Stats[3];
    Frame Last;
    int Misses=0;
    for (const auto& F:Path)
    {
        const int I=F.Tick;
        Bones B=F.B;
        const auto World=[&](Vec P){return Vec{F.Shift,0,0}+Rotate(P,F.Angle);};
        // Gone убирает ступень сразу. На 100 мс в Lost поверхность
        // исчезает вместе с одним лучом, а в Miss теряется только луч.
        // Геометрия опоры для измерений известна даже при промахе.
        const int LostAt=Hz/10;
        Road.Removed=(Road.Kind==Gone && I>0) || (Road.Kind==Lost && I>=LostAt);
        int Rays=0;
        Result& T=Stats[I<=0 ? 0:I<=N ? 1:2];
        Ground.Apply(F.S,B.data(),M,2,[&](Vec A)
        {
            ++Rays;
            const float X=Project(World(A));
            const auto Hit=Road.Trace(X,F.Angle-Angle);
            // В мире производная вдоль самой кромки равна нулю.
            const Vec Normal=Rotate(Hit.Normal,F.Angle);
            assert(std::abs(Normal.X*Axis.Z-Normal.Z*Axis.X)<2.e-6f);
            if (I==LostAt && Rays==Road.LostRay)
            {
                T.TopMisses+=Road.OnTop(X);
                ++Misses;
                return Floor{0,{0,1,0},false};
            }
            return Hit;
        });
        assert(Rays==(F.S.Cut ? 0:2));
#ifndef P35_BEFORE_CURB
        // Замораживаем клип и капсулу в момент поиска грани и на входе
        // в окно измерений. Повтор позы с нулевым Dt не должен менять
        // уже достигнутое положение подошвы и колена.
        if (Degrees && (I==Path.front().Tick+5 || I==-N))
        {
            State Pause=F.S;
            Pause.Advance(F.S.At,0.f,false,0);
            Feet Held=Ground;
            Bones Still=F.B;
            int Hits=0;
            Held.Apply(Pause,Still.data(),M,2,[&](Vec A)
            {
                ++Hits;
                return Road.Trace(Project(World(A)),F.Angle-Angle);
            });
            assert(Hits==2);
            for (const auto& V:Mesh)
            {
                const Vec P=Bone(B.data(),V).Point(V.P),Q=Bone(Still.data(),V).Point(V.P);
                assert((P+Q*(-1.f)).Size2()<.0001f*.0001f);
            }
        }
#endif
        // На косой грани нужен и последний участок стойки перед стартом.
        const int Start=Degrees ? -N-1:0;
        if (I<Start) continue;
        assert(!F.S.Cut);
        const bool Active=I>Start;
        Frame Now;
        bool Loaded[2]{};
        for (size_t J=0;J<Mesh.size();++J)
        {
            const auto& V=Mesh[J];
            const int K=V.P.X<0;
            const Vec P=World(Bone(B.data(),V).Point(V.P));
            assert(P.Valid(3.f));
            if (V.P.Y>.125f)
            {
                Now.Knee[K]=Now.Knee[K]+P;
                ++Now.N[K];
                continue;
            }
            const float X=Project(P);
            const float Gap=P.Y+.02f-Road.At(X);
            if (Active && -100.f*Gap>T.Deep)
            {
                T.Deep=-100.f*Gap;
                T.PeakAt=I; T.PeakLeg=K;
            }
            // По нормали к местной плоскости, без вертикальной стенки уступа.
            if (Active && Gap<0)
                T.DeepNormal=std::max(T.DeepNormal,-100.f*Gap/std::hypot(1.f,Road.Rate(X)));
            Now.Low=std::min(Now.Low,Gap);
            // Одна вершина не дальше 8 мм от той же площадки два кадра подряд.
            const Vec Old=Previous[J];
            const float OldX=Project(Old);
            if (Active && Road.OnTop(X)==Before.OnTop(OldX) && std::abs(Gap)<=.008f &&
                std::abs(Old.Y+.02f-Before.At(OldX))<=.008f)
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
            if (!Active) continue;
            T.Knee=std::max(T.Knee,100.f*Hz*std::sqrt((Now.Knee[K]+Last.Knee[K]*(-1.f)).Size2()));
            T.Contacts+=Loaded[K];
        }
        assert(Now.Low<1.f);
#ifdef P35_DIAGONAL_VIEW
#include "FaceStage/CurbView.inl"
#endif
        if (Active)
        {
            T.Unsupported+=!Loaded[0] && !Loaded[1];
            T.High=std::max(T.High,100.f*Now.Low);
        }
        Last=Now;
        Before=Road;
    }
    assert(Misses==int(Road.LostRay!=0));
    const char* Names[]={"edge","plane","gone","lost","miss"};
    for (int J=Degrees ? -1:0;J<=1;++J)
    {
        const auto& T=Stats[J+1];
#ifndef P35_BEFORE_CURB
        // Контроль обоих окон во всех 720 проходах мимо целого уступа.
        // При пропуске луча и на склоне действуют отдельные пределы StepEdge.
        if (Degrees)
        {
            assert(T.Contacts>0 && T.High<2.5f);
            if (J<0)
            {
                assert(T.Unsupported==0 && T.Deep<.05f && T.High<.35f);
                assert(T.Slip<2.5f && T.Knee<70.f);
            }
            else
            {
                assert(T.Deep<1.f && T.Slip<625.f && T.Knee<825.f);
            }
        }
        else if (Road.Kind==Edge)
        {
            assert(T.Deep<1.f && T.High<1.5f && T.Contacts>0);
            assert(T.Slip<625.f && T.Knee<825.f);
        }
        if (Road.Kind==Miss)
        {
            assert(T.Deep<(J ? .20f:5.45f) && T.High<.75f);
            assert(T.Knee<520 && T.Slip<475);
        }
        if (Road.Kind==Lost) assert(T.Deep<.01f && T.High<(J ? .45f:6.25f));
#endif
        std::printf("%d,%d,%d,%s,%d,%.2f,%.2f,%.1f,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d",
            int(Friend),Hz,Spin,Names[Road.Kind],Road.Side,100*Road.Height,100*Road.Shift,100*Road.Grade,
            Road.LostRay,J*200,T.Contacts,T.Unsupported,T.Slip,T.Knee,T.Deep,T.High,T.DeepNormal,T.PeakAt,T.PeakLeg,T.TopMisses);
        if (Degrees) std::printf(",%d",Degrees);
        std::putchar('\n');
    }
}
}

int main(int argc,char** argv)
{
    const bool Diagonal=argc==4 && std::string_view(argv[3])=="--diagonal";
    if (argc!=3 && !Diagonal) return 2;
    Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    int Routes=0;
    std::printf("utug,hz,spin,path,side,height_cm,shift_cm,grade_pct,miss_ray,from_ms,contacts,"
              "unsupported,slip_cm_s,knee_cm_s,deep_cm,high_cm,normal_cm,deep_tick,deep_leg,miss_above%s\n",
                Diagonal ? ",angle_deg":"");
    for (bool Friend:{false,true})
    {
        Model Rig,M;
        Load(Rig,std::filesystem::path(argv[1+int(Friend)])/"runtime"/(Friend ? "utug.rig":"hero.rig"));
        // Все вершины подошв для Align и Feet и оба среза ткани у коленей
        // в исходном порядке. Остальные вершины в этих расчётах не участвуют.
        for (const auto& V:Rig.Parts[Body].Rest)
            if (V.P.Y<=.125f || std::abs(V.P.Y-.50f)<.01f) M.Parts[Body].Rest.push_back(V);
        for (int Hz:{30,60,120}) for (int Spin:{-1,1})
        {
            const auto Path=Make(M,G,Hz,Spin);
            const auto Test=[&](Profile P,int Degrees=0)
            {
                Run(M,Path,Friend,Hz,Spin,P,Degrees,Rig);
                ++Routes;
            };
            if (Diagonal)
            {
                for (int Side:{-1,1}) for (int Degrees:{-45,-30,-15,15,30,45})
                    for (float Shift:{-.03f,0.f,.03f}) for (float Grade:{0.f,.125f}) Test({Edge,Side,Shift,.0675f,Grade},Degrees);
                continue;
            }
            for (int Side:{-1,1})
            {
                for (float H:{.04f,.0675f,.09f})
                for (float X:{-.045f,-.03f,-.015f,0.f,.015f,.03f,.045f})
                {
                    Test({Edge,Side,X,H,.125f});
                    if (X==0 || std::abs(X)==.03f) Test({Edge,Side,X,H,0.f});
                }
                Test({Gone,Side,0,.0675f,.125f});
                for (int LostRay:{1,2})
                {
                    Test({Miss,Side,0,.0675f,.125f,LostRay});
                    Test({Lost,Side,0,.0675f,.125f,LostRay});
                }
            }
            for (float Grade:{-.4f,-.125f,0.f,.125f,.4f}) Test({Plane,1,0,0,Grade});
        }
    }
    assert(Routes==(Diagonal ? 864:900));
}
