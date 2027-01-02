// №79. До подъёма, на отходе за врачом и после Tab. Из unreal/
// c++ -std=c++20 -O2 -UNDEBUG -I Source/Posadka35 Tests/HaltCradle.cpp -o /tmp/cradle
// /tmp/cradle <PosadkaData> <UtugData> > cradle.csv
// Для сравнения добавить -I <каталог с PosadkaHaltStage.h и PosadkaHaltPaper.h> первым
// и -DP35_CRADLE_BASELINE. Для проверки двух касаний добавить аргумент --taps.
// Для отвода руки --withdraw, в каталог сравнения положить и PosadkaHaltExit.h.
// --withdraw проверяет отвод перед первым шагом. Hz=0 означает переменный
// интервал, start_dv_m_s сравнивает скорости за 1 мс до и после старта.
#define P35_HALT_PAPER_LIBRARY
#include "HaltPaperHands.cpp"
#include <string_view>

namespace
{
using Model=PosadkaRig::Model;
using Gait=PosadkaGait::Library;

// Треугольники от локтя до ногтей в мировых см. Включаем переход
// рукава в кисть. С собственной одеждой сравниваем саму кисть.
struct Sleeve
{
    const Model& Rig;
    bool Friend;
    Tree Arm,Local,Hand,Other;
    std::vector<int> Points;
    Vec Prior{};
    float Angle=0,Speed=0;

    Sleeve(const Model& M,bool U):Rig(M),Friend(U)
    {
        const auto& Body=M.Parts[PosadkaRig::Body];
        std::vector<int> Key(Body.Rest.size(),-1);
        const auto Group=[&](int I)
        {
            const auto& V=Body.Rest[I];
            const int K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            if (K==(U ? 6:10)) return 1;
            if (K==7 || K==8 || K==21 || K==23) return U ? 2:3;
            if (K==11 || K==12 || K==22 || K==24) return U ? 3:2;
            return K<=3 ? 3:0;
        };
        for (size_t J=0;J<Body.Index.size();J+=3)
        {
            std::array<int,3> F{int(Body.Index[J]),int(Body.Index[J+1]),int(Body.Index[J+2])};
            const int A=Group(F[0]),B=Group(F[1]),C=Group(F[2]);
            const int Lo=std::min({A,B,C}),Hi=std::max({A,B,C});
            if (!Lo || (Hi==3 && Lo!=3)) continue;
            for (auto& I:F)
            {
                if (Key[I]<0) {Key[I]=int(Points.size());Points.push_back(I);}
                I=Key[I];
            }
            if (Lo==3) Other.Faces.push_back(F);
            else
            {
                Arm.Faces.push_back(F);
                if (Lo==2) Hand.Faces.push_back(F);
            }
        }
        Arm.Points.resize(Points.size());
        Local=Arm;
    }

    std::array<Vec,3> Pose(const H::Take& V,const Gait& G,int Hz)
    {
        using PosadkaReunion::Gesture::Get;
        float B[27*12]{};
        H::Pose(V,Friend,G,Rig,B);
        const int K=Friend ? 5:9;
        const float S=Friend ? 1.f:-1.f;
        const auto Elbow=Get(B,K+1).Point({S*.1803f,1.093f,-.005f});
        const auto Wrist=Get(B,K+2).Point({S*.1803f,.838f,-.005f});
        const auto Aim=Get(B,K+2).Point({S*.1803f,.723f,-.005f});
        const float Cos=(Aim-Wrist).Unit().Dot((Wrist-Elbow).Unit());
        Angle=std::max(Angle,std::acos(std::clamp(Cos,-1.f,1.f))*180.f/std::numbers::pi_v<float>);
        const auto Tip=Get(B,Friend ? 21:22).Point({S*.1673f,.665f,-.0081f});
        if (Prior.Size2()>0.f) Speed=std::max(Speed,Hz*std::sqrt((Tip-Prior).Size2()));
        Prior=Tip;
        const auto At=H::Where(V,Friend);
        const float A=At.Yaw*std::numbers::pi_v<float>/180.f,C=std::cos(A),D=std::sin(A);
        for (size_t I=0;I<Points.size();++I)
        {
            const auto& U=Rig.Parts[PosadkaRig::Body].Rest[Points[I]];
            const auto P=PosadkaRig::Bone(B,U).Point(U.P).UE(100);
            Arm.Points[I]={At.X+C*P.X-D*P.Y,At.Y+D*P.X+C*P.Y,At.Z+P.Z};
        }
        Hand.Points=Other.Points=Arm.Points;
        Hand.Refit();Other.Refit();Arm.Refit();
        return {Elbow,Wrist,Tip};
    }

    // Переводим руку в локальные координаты Антона. Тогда для каждого
    // угла подъёма не требуется собирать дерево реквизита заново.
    const Tree& Relative(const H::Take& V,int Part)
    {
        assert(H::Turn(V,Part)==-90.);
        const auto P=H::Place(V,Part);
        const Vec At{float(P.X),float(P.Y),float(P.Z)};
        const double A=H::Pitch(V,Part)*std::numbers::pi/180.,C=std::cos(A),S=std::sin(A);
        for (size_t J=0;J<Points.size();++J)
        {
            const Vec D=Arm.Points[J]-At;
            Local.Points[J]={float(-C*D.Y+S*D.Z),D.X,float(S*D.Y+C*D.Z)};
        }
        Local.Refit();
        return Local;
    }
};

struct Props
{
    Tree Coat,Fingers;
    Props()
    {
        Coat.Prop({},H::Jacket,true);
        Fingers.Prop({},H::Knuckle,true);
        Coat.Refit();Fingers.Refit();
    }
};

void Check(const Gait& G,const Props& Set,Sleeve& T,Sleeve& U,H::Take V,
           int Hz,const char* Name,int Frames,int Answer=0)
{
    T.Speed=T.Angle=U.Speed=U.Angle=0;
    T.Prior=U.Prior={};
    // Порог поиска в 1 см, в CSV значение 10 означает не менее 10 мм.
    Row R[7];
    for (auto& Pair:R) Pair.Best.D=1.f;
    [[maybe_unused]] const bool Leaving=V.Now==H::Phase::Source && V.Pick==1;
    [[maybe_unused]] const bool Returning=V.Now==H::Phase::Listen && V.Pick==1;
    for (int I=0;I<Frames;++I)
    {
        T.Pose(V,G,Hz);U.Pose(V,G,Hz);
        R[0].Check(T.Relative(V,H::Jacket),Set.Coat,V.Clock);
        R[1].Check(U.Relative(V,H::Jacket),Set.Coat,V.Clock);
        R[2].Check(T.Relative(V,H::Knuckle),Set.Fingers,V.Clock);
        R[3].Check(U.Relative(V,H::Knuckle),Set.Fingers,V.Clock);
        R[4].Check(T.Arm,U.Arm,V.Clock);
        R[5].Check(T.Hand,T.Other,V.Clock);
        R[6].Check(U.Hand,U.Other,V.Clock);
#ifndef P35_CRADLE_BASELINE
        if (V.Now==H::Phase::Entry && V.T+1.e-6>=2.85 && V.T+1.e-6<3.)
        {
            // До склейки на лицо обе кисти уже на опорах.
            Gap Shoulder,Palm;
            T.Relative(V,H::Jacket).Compare(Set.Coat,Shoulder);
            U.Relative(V,H::Knuckle).Compare(Set.Fingers,Palm);
            assert(H::Camera(V).Cut==715 && Shoulder.D<.12f*.12f && Palm.D<.25f*.25f);
        }
#endif
        V.Advance(1./Hz,I ? 0:Answer,false);
    }
    std::printf("%d,%s,%d,%.3f,%.3f",Hz,Name,Frames,std::max(T.Angle,U.Angle),std::max(T.Speed,U.Speed));
    [[maybe_unused]] int Hits=0;
    for (const auto& Pair:R)
    {
        Hits+=Pair.Hits;
        std::printf(",%.4f,%d",10.f*std::sqrt(Pair.Best.D),Pair.Hits);
    }
    std::puts("");
    std::fflush(stdout);
#ifndef P35_CRADLE_BASELINE
    assert(!Hits && T.Angle<70 && U.Angle<70);
    assert(std::max(T.Speed,U.Speed)<(Leaving ? 3.f:1.38f));
    if (!Returning) assert(R[0].Best.D<.12f*.12f);
    assert(R[3].Best.D<.25f*.25f);
#endif
}

void Run(const Gait& G,const Props& Set,Sleeve& T,Sleeve& U,int Hz)
{
    H::Take V;
    V.Cut(H::Phase::Entry);
    Check(G,Set,T,U,V,Hz,"entry",16*Hz/5+1);
    // Оба исхода подъёма, все три ответа. На стыке с передачей берём
    // последнюю позу Listen и первые 4 с After до отвода обеих кистей.
    constexpr const char* Cuts[]={"cut_1","torn_1","cut_2","torn_2","cut_3","torn_3"};
    for (int Plan=1;Plan<=6;++Plan)
    {
        const int Choice=(Plan+1)/2;
        const bool Hit=Plan%2;
        V={};V.Cut(H::Phase::Entry);
        if (Choice==3) {V.Called=true;V.Pick=3;}
        int Transitions=0;
        for (int I=0;I<45*Hz && !V.Ready();++I)
        {
            if (Plan==6 && V.Now==H::Phase::Lift && V.T==0)
                Check(G,Set,T,U,V,Hz,"lift_miss",18*Hz/5);
            if (Plan==5 && V.Now==H::Phase::Lift && V.Caught && V.T-V.Hit<1.1/Hz)
                Check(G,Set,T,U,V,Hz,"lift_hit",24*Hz/10);
            if (Plan==5 && V.Now==H::Phase::Listen && V.T==0)
                Check(G,Set,T,U,V,Hz,"listen",18*Hz/5);
            if (Plan==1 && V.Now==H::Phase::Source && std::abs(V.T-3.)<.0001)
                Check(G,Set,T,U,V,Hz,"leave",11*Hz/10+1);
            if (V.Now==H::Phase::Listen && V.T+1./Hz+1.e-6>=V.Pause())
            {
                ++Transitions;
                Check(G,Set,T,U,V,Hz,Cuts[Plan-1],4*Hz+2);
            }
            V.Advance(1./Hz,I+1==14*Hz && Choice!=3 ? Choice:0,Hit && I==102*Hz/10);
        }
        assert(Transitions==1 && V.Ready() && V.Pick==Choice && V.Caught==Hit);
        if (!Hit || V.Called) continue;
        V.Advance(1./Hz,0,false,true);
        assert(V.Now==H::Phase::Choice);
        Check(G,Set,T,U,V,Hz,Choice==1 ? "review_1":"review_2",2*Hz+1);
        Check(G,Set,T,U,V,Hz,Choice==1 ? "retry_2":"retry_1",2*Hz+1,3-Choice);
    }
}

// Компонент движется с первым шагом. Считаем по настоящему приращению
// времени в обоих пространствах, без вычитания скорости корня из результата.
using PathSample=std::array<Vec,6>;
PathSample Sample(const H::Take& V,const Gait& G,Sleeve& T)
{
    const auto Local=T.Pose(V,G,0);
    const auto At=H::Where(V,false);
    const float A=At.Yaw*std::numbers::pi_v<float>/180.f,C=std::cos(A),S=std::sin(A);
    PathSample P;
    for (int K=0;K<3;++K)
    {
        const auto Q=Local[K].UE(1);
        P[K]=Local[K];
        P[K+3]={At.X*.01f+C*Q.X-S*Q.Y,At.Y*.01f+S*Q.X+C*Q.Y,At.Z*.01f+Q.Z};
    }
    return P;
}

float Length(Vec D){return std::sqrt(D.Size2());}
struct Track
{
    float Speed=0,Distance=0,Accel=0,Delta=0;
    double At=0;
    Vec Last{},Velocity{};
    void Add(Vec P,int I,double Time,float Dt,float Before)
    {
        assert(P.Valid(5.f));
        if (I)
        {
            const Vec V=(P-Last)*(1.f/Dt);
            Distance+=Length(P-Last);
            if (Length(V)>Speed) {Speed=Length(V);At=Time;}
            if (I>1)
            {
                // Скорости относятся к серединам соседних интервалов.
                const float Change=Length(V-Velocity);
                Delta=std::max(Delta,Change);
                Accel=std::max(Accel,2.f*Change/(Dt+Before));
            }
            Velocity=V;
        }
        Last=P;
    }
};

void Withdraw(const Gait& G,const Props& Set,Sleeve& T,Sleeve& U,int Hz,bool Caught)
{
    constexpr double Cycle[]={1./30.,1./91.,1./120.,1./53.,1./60.,1./77.};
    int Next=0;
    const auto Step=[&](){return Hz ? 1./Hz:Cycle[Next++%std::size(Cycle)];};
    H::Take V;
    V.Cut(H::Phase::Entry);
    while (V.Clock<16. && V.Now!=H::Phase::Source)
    {
        const double Dt=Step();
        V.Advance(Dt,V.Now==H::Phase::Choice && V.Clock+Dt>=14.-1.e-6 ? 1:0,
                  Caught && V.Now==H::Phase::Lift && V.T>=1.20-1.e-6);
    }
    assert(V.Now==H::Phase::Source && V.Pick==1 && V.Caught==Caught);
    // Даже при выпадении кадра на первом шаге отдельно измеряем разность
    // односторонних скоростей на 1 мс по обе стороны от начала пути.
    H::Take Start=V;
    Start.Advance((H::Exit::OutMs-1)*.001,0,false);
    const auto Left=Sample(Start,G,T);
    Start.Advance(.001,0,false);
    const auto Centre=Sample(Start,G,T);
    Start.Advance(.001,0,false);
    const auto Right=Sample(Start,G,T);

    while (V.T<2.8-1.e-6) V.Advance(Step(),0,false);
    Track Paths[6];
    Row R[6];
    for (auto& Pair:R) Pair.Best.D=1.f;
    int Frames=0;
    double Dt=0,Before=0;
    T.Angle=0.f;
    while (V.T<=4.2+1.e-6)
    {
        assert(V.Now==H::Phase::Source);
        const auto P=Sample(V,G,T);
        for (int K=0;K<6;++K) Paths[K].Add(P[K],Frames,V.T,float(Dt),float(Before));
        U.Pose(V,G,0);
        R[0].Check(T.Relative(V,H::Jacket),Set.Coat,V.T);
        R[1].Check(T.Relative(V,H::Knuckle),Set.Fingers,V.T);
        R[2].Check(T.Arm,U.Arm,V.T);
        R[3].Check(T.Hand,T.Other,V.T);
        R[4].Check(U.Hand,U.Other,V.T);
        // Запястье может идти свободно, пока правый рукав пересекает торс.
        R[5].Check(T.Arm,T.Other,V.T);
        ++Frames;
        Before=Dt;
        Dt=Step();
        V.Advance(Dt,0,false);
    }
    assert(Frames>38);
    constexpr const char* Name[]={"elbow","wrist","tip"};
    for (int K=0;K<6;++K)
    {
        const auto& P=Paths[K];
        const float Jump=1000.f*Length((Right[K]-Centre[K])-(Centre[K]-Left[K]));
        std::printf("%d,%d,%d,%s,%s,%.6f,%.5f,%.6f,%.6f,%.4f,%.6f,%.3f",Hz,int(Caught),Frames,
            K<3 ? "actor":"world",Name[K%3],P.Speed,P.At,P.Distance,P.Delta,P.Accel,Jump,T.Angle);
        for (const auto& Pair:R)
            std::printf(",%.4f,%d",10.f*std::sqrt(Pair.Best.D),Pair.Hits);
        std::puts("");
#ifndef P35_CRADLE_BASELINE
        assert(P.Speed<2.1f && P.Distance>.1f && P.Distance<1.25f);
        assert(P.Accel<18.f && Jump<.02f);
#endif
    }
    std::fflush(stdout);
#ifndef P35_CRADLE_BASELINE
    for (const auto& Pair:R) assert(!Pair.Hits);
    assert(R[0].Best.D<.12f*.12f && T.Angle<70.f);
#endif
}

// Вариант со звонком. Проверяем каждый удар отдельно, в том числе
// между соседними отсчётами типичных частот, и со сменой длительности кадра.
void Taps(const Gait& G,const Props& Set,Sleeve& U,bool Caught,bool Vary)
{
    H::Take V;
    V.Cut(H::Phase::Entry);
    V.Called=true;
    V.Pick=3;
    constexpr double Cycle[]={1./30.,1./91.,1./120.,1./53.,1./60.,1./77.};
    int I=0;
    const auto Next=[&](){return Cycle[I++%std::size(Cycle)];};
    for (int J=0;J<30*120 && V.Now!=H::Phase::Listen;++J)
    {
        const bool E=Caught && V.Now==H::Phase::Lift && V.T>=1.20;
        V.Advance(Vary ? Next():1./60.,0,E);
    }
    assert(V.Now==H::Phase::Listen && V.Caught==Caught);
    if (!Vary) V.Advance(.96,0,false);
    Row Touches[2];
    int Samples[2]{};
    U.Prior={};
    while (V.Now==H::Phase::Listen && V.T<1.68-1.e-6)
    {
        if (V.T>=.96-1.e-6)
        {
            const int K=V.T>=1.29;
            // Здесь измеряем только расстояния между сетками.
            U.Pose(V,G,0);
            auto& R=Touches[K];
            R.Check(U.Relative(V,H::Knuckle),Set.Fingers,V.T);
            ++Samples[K];
        }
        V.Advance(Vary ? Next():.001,0,false);
    }
    for (int K:{0,1})
    {
        const auto& R=Touches[K];
        const float GapMm=10.f*std::sqrt(R.Best.D);
        std::printf("%s,%d,%d,%d,%.5f,%d\n",Vary ? "variable":"1ms",int(Caught),K+1,Samples[K],GapMm,R.Hits);
#ifndef P35_CRADLE_BASELINE
        assert(Samples[K]>0 && !R.Hits && GapMm>.15f && GapMm<1.2f);
#endif
    }
}
}
int main(int argc,char** argv)
{
    const bool TapMode=argc==4 && std::string_view(argv[3])=="--taps";
    const bool LeaveMode=argc==4 && std::string_view(argv[3])=="--withdraw";
    if (argc!=3 && !TapMode && !LeaveMode) return 2;
    Gait G;Model M[2];
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(M[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(M[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    Sleeve T(M[0],false),U(M[1],true);
    const Props Set;
    if (LeaveMode)
    {
        std::puts("hz,caught,frames,space,joint,speed_m_s,peak_s,length_m,max_dv_m_s,accel_m_s2,start_dv_m_s,wrist_deg,"
                  "coat_mm,coat_hits,fingers_mm,fingers_hits,arms_mm,arms_hits,t_self_mm,t_self_hits,u_self_mm,u_self_hits,"
                  "t_sleeve_mm,t_sleeve_hits");
        for (int Hz:{30,60,120,0}) for (bool Hit:{false,true}) Withdraw(G,Set,T,U,Hz,Hit);
        return 0;
    }
    if (TapMode)
    {
        std::puts("dt,caught,tap,samples,min_mm,hits");
        for (bool Hit:{false,true}) for (bool Vary:{false,true}) Taps(G,Set,U,Hit,Vary);
        return 0;
    }
    std::puts("hz,path,frames,wrist_deg,tip_m_s,t_coat_mm,t_coat_hits,u_coat_mm,u_coat_hits,"
              "t_fingers_mm,t_fingers_hits,u_fingers_mm,u_fingers_hits,arms_mm,arms_hits,t_self_mm,t_self_hits,u_self_mm,u_self_hits");
    for (int Hz:{30,60,120}) Run(G,Set,T,U,Hz);
}
