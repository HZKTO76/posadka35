// №88. Запуск RotorRig <PosadkaData> <UtugBake> [план]. CSV направляется в stdout.
// Проверяется реальный P35H обоих героев с игровым P35G. Мировые координаты приведены в см UE.
#include "../Source/Posadka35/PosadkaRotorStage.h"
#include "../Source/Posadka35/PosadkaRoccoDog.h"
#include "RotorReview.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaRotor;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
Point Minus(Point A,Point B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point World(const PosadkaFirst::Mark& M,Vec V)
{
    const auto P=V.UE(100);
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
double Angle(Vec A,Vec B){return std::acos(std::clamp(double(A.Unit().Dot(B.Unit())),-1.,1.))*180./Pi;}
double Length(Point A){return std::hypot(A.X,A.Y,A.Z);}

// Контрольные поверхности кресла, панели и тяги заданы в сантиметрах
// по PosadkaRotorCraft.h. Контакт обивки сиденья допускает сжатие.
struct PartPose {Point At{};double Yaw=0.,Pitch=0.;};
struct Track
{
    Span Dog,Elbow,Wrist,Knee,Palm[2],Grip[2],Sole,Seat,Top,Rear,Panel,Pedal,Stem,Talk,Look,Stress,HandSpeed,HeadSpeed;
    Point Hand[2]{},Head{};
    int Frames=0,Speech=0,Probes=0;
    double Inner=0.;
    void Read(const X::Take& V,bool Friend,const float* B,int Hz)
    {
        const auto M=X::Where(V,Friend);
        const auto F=X::Face(V,Friend);
        const bool Speaks=V.Audible() && V.Say().Actor==(Friend ? X::Voice::Utug:X::Voice::Tsarev);
        if (Speaks) {Talk.Add(F.Jaw);Speech+=F.Jaw>.05f;}
        else assert(!F.Jaw);
        Look.Add(F.Glance);Stress.Add(F.Tension);
        const auto G=World(M,Get(B,4).Rotate({0,0,1}));
        if (Frames) HeadSpeed.Add(.01*Hz*Length(Minus(G,Head)));
        Head=G;
        for (int I:{0,1})
        {
            const float Side=I ? -1.f:1.f;
            const int A=I ? 9:5,L=I ? 17:13;
            const Vec S{.1803f*Side,1.383f,-.005f};
            const auto Q=Get(B,2).Point(S),E=Get(B,A+1).Point({S.X,1.093f,S.Z});
            const auto W=Get(B,A+2).Point({S.X,.838f,S.Z}),H=Get(B,A+2).Point({S.X,.723f,S.Z});
            const auto Upper=E+Q*(-1),Lower=W+E*(-1);
            assert(std::abs(Upper.Size2()-.29f*.29f)<.0001f && std::abs(Lower.Size2()-.255f*.255f)<.0001f);
            Elbow.Add(Angle(Upper,Lower));Wrist.Add(Angle(H+W*(-1),Lower));
            const auto Centre=World(M,(W+H)*.5f);
            if (!Friend) Palm[I].Add(Length(Minus(Centre,I ? X::Craft::Cyclic:X::Craft::Collective)));
            if (Frames) HandSpeed.Add(.01*Hz*Length(Minus(Centre,Hand[I])));
            Hand[I]=Centre;
            const auto Hip=Get(B,0).Point({Side*.095f,.94f,0});
            const auto Joint=Get(B,L+1).Point({Side*.095f,.5f,0});
            const auto Ankle=Get(B,L+2).Point({Side*.095f,.08f,0});
            Knee.Add(Angle(Joint+Hip*(-1),Ankle+Joint*(-1)));
        }
        ++Frames;
    }
    void Skin(const X::Take& V,bool Friend,const float* B,const PosadkaRig::Model& Model)
    {
        const auto M=X::Where(V,Friend);
        Span Fore,Width,Floor,Height,Rest,Across[2],Tips[2],Thumb,Outside;
        for (int J:{PosadkaRig::Body,PosadkaRig::Hair,PosadkaRig::Face})
        for (const auto& U:Model.Parts[J].Rest)
        {
            const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
            Fore.Add(P.X);Width.Add(P.Y);Floor.Add(P.Z);Height.Add(P.Z);
            if (std::abs(P.Y-M.Y)<22 && P.X>-16 && P.X<31 && P.Z>25.) Rest.Add(P.Z);
            if (P.Z>55. && P.Z<130. && std::abs(P.Y-M.Y)<24.5)
            {
                const double Y=std::abs(P.Y-M.Y);
                const bool Headrest=Y<15.5 && P.Z>104.;
                if (P.Z<109.5 || Headrest)
                {
                    const double D=P.X+(Headrest ? 12.22:Y<20.325 && P.Z>59. && P.Z<107. ? 13.3:14.);
                    Rear.Add(D);
                }
            }
            if (P.Z>56.) Panel.Add(57.-P.X);
            if (Friend || J!=PosadkaRig::Body) continue;
            if (P.Z>11. && P.Z<25.) Pedal.Add(65.49-P.X);
            const int K=U.Joint[0];
            // Горизонтальный рычаг слева и вертикальная ручка справа.
            // На каждом замере пясть и кончики пальцев по разные стороны оси.
            if (K==7) Across[0].Add(P.Z-72.);
            if (K==21) Tips[0].Add(P.Z-72.);
            if (K==11) Across[1].Add(P.Y-9.);
            if (K==22) Tips[1].Add(P.Y-9.);
            if (K==23) Thumb.Add(P.Y+28.);
            if (K==21) Outside.Add(P.Y+28.);
            if (K>=13 && K<=20 && P.Z>11.)
            {
                const double T=std::clamp((P.Z-61.)/5.,0.,1.);
                Stem.Add(std::hypot(P.X-43.+10.*T,P.Y-9.*T)-1.93);
            }
            if (P.Z>66. && P.Z<88.7 && (K==11 || K==12 || K==22 || K==24))
            {
                Grip[1].Add(std::hypot(P.X-33.,P.Y-9.)-(P.Z>82 ? 3.66:2.45));
                // Кнопка связи выступает из корпуса ручки. Проверяем оба участка.
                const auto Trigger=[&](double X,double Z,double DX,double DZ)
                {
                    const double T=std::clamp(((P.X-X)*DX+(P.Z-Z)*DZ)/(DX*DX+DZ*DZ),0.,1.);
                    assert(std::hypot(P.X-X-T*DX,P.Y-9.,P.Z-Z-T*DZ)>.58);
                };
                Trigger(35.73,84.,.77,-2.1);
                Trigger(36.5,81.9,-.3,-2.9);
            }
            if (P.X>2. && P.X<X::Craft::Collective.X+9. && (K==7 || K==8 || K==21 || K==23))
                Grip[0].Add(std::hypot(P.Y+28.,P.Z-72.)-(P.X>X::Craft::Collective.X+4. ? 3.79:2.77));
        }
        if (!Friend)
        {
            for (int I:{0,1}) assert(Across[I].Hi>3. && Tips[I].Lo<-.3);
            assert(Thumb.Hi>2. && Outside.Hi<0.);
        }
        Inner=Friend ? Width.Lo:Width.Hi;
        Sole.Add(Floor.Lo);Top.Add(142.43-Height.Hi);Seat.Add(Rest.Lo-44.);
        // Нижняя оценка вдоль оси корпуса. Секции Рокко целиком в своих сферах
        // даже после поворота головы, лап и хвоста.
        if (X::Aboard(V))
        {
            static const auto Radius=[]
            {
                std::array<double,X::Hound::Count> R{};
                for (int I=0;I<X::Hound::Count;++I) for (const auto& U:X::Hound::Build(I).Vertices)
                {
                    const auto [A,Y,Z]=U.Position;
                    R[I]=std::max(R[I],double(std::hypot(A,Y,Z)));
                }
                return R;
            }();
            for (int I=0;I<X::Hound::Count;++I)
                Dog.Add(Fore.Lo-X::Motion<PartPose>(V,X::DogBase+I).At.X-Radius[I]);
        }
        ++Probes;
    }
};
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2],Fast[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    // Align пропускает все вершины выше 12,5 см. На пробах сверяем все 27 матриц с полным P35H.
    for (int J:{0,1})
    {
        Fast[J].Centers[0]=Rig[J].Centers[0];Fast[J].Centers[1]=Rig[J].Centers[1];
        for (const auto& U:Rig[J].Parts[PosadkaRig::Body].Rest)
            if (U.P.Y<=.125f) Fast[J].Parts[PosadkaRig::Body].Rest.push_back(U);
    }
    std::puts("hz,plan,pick,smooth,actor,frames,probes,elbow_min,elbow_max,wrist_max,knee_min,knee_max,"
        "palm_mps,head_rad_s,sole_cm,seat_low_cm,seat_high_cm,roof_cm,back_cm,panel_cm,between_cm,"
        "jaw_max,speech_frames,stress_max,dog_bound_cm,collective_cm,cyclic_cm,left_clear_cm,right_clear_cm,pedal_cm,stem_cm");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=RotorReview::Plans;++Plan)
    {
        if (argc==4 ? Plan!=std::atoi(argv[3]):Plan!=1 && Plan!=6 && Plan!=11) continue;
        auto N=RotorReview::Start(Plan);
        auto& V=N.Rotor;
        Track R[2];
        Span Between;
        for (int I=0;I<RotorReview::Ticks;I+=120/Hz)
        {
            const bool Probe=I%120==0;
            for (int J:{0,1})
            {
                if (J && !X::Aboard(V)) continue;
                float B[27*12]{};
                const auto Closed=X::Pose(V,J,Gait,Fast[J],B);
                assert(Closed>=0.f && Closed<=1.f);
                for (float F:B) assert(std::isfinite(F));
                R[J].Read(V,J,B,Hz);
                if (Probe)
                {
                    float Check[27*12]{};
                    X::Pose(V,J,Gait,Rig[J],Check);
                    assert(std::equal(std::begin(B),std::end(B),Check));
                    R[J].Skin(V,J,Check,Rig[J]);
                }
            }
            if (Probe && X::Aboard(V)) Between.Add(R[1].Inner-R[0].Inner);
            if (I+120/Hz==(RotorReview::Smooth(Plan) ? 4080:4800)) assert(V.Locked());
            RotorReview::Next(N,Plan,I,Hz);
        }
        assert(V.Ready() && V.Smooth==RotorReview::Smooth(Plan) && V.Pick==RotorReview::Choice(Plan));
        for (int J:{0,1})
        {
            const auto& A=R[J];
            std::printf("%d,%d,%d,%d,%s,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%.3f",
                Hz,Plan,V.Pick,V.Smooth,J ? "Utug":"Tsarev",A.Frames,A.Probes,A.Elbow.Lo,A.Elbow.Hi,A.Wrist.Hi,
                A.Knee.Lo,A.Knee.Hi,A.HandSpeed.Hi,A.HeadSpeed.Hi,A.Sole.Lo,A.Seat.Lo,A.Seat.Hi,A.Top.Lo,
                A.Rear.Lo,A.Panel.Lo,Between.Lo,A.Talk.Hi,A.Speech,A.Stress.Hi);
            std::printf(",%.3f",A.Dog.Lo);
            if (J) std::puts(",,,,,,");
            else std::printf(",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",A.Palm[0].Hi,A.Palm[1].Hi,A.Grip[0].Lo,A.Grip[1].Lo,A.Pedal.Lo,A.Stem.Lo);
            std::fflush(stdout);
            assert(A.Wrist.Within(0.,45.) && A.Elbow.Within(5.,135.) && A.Knee.Within(70.,100.));
            assert(A.Rear.Lo>0. && A.Top.Lo>0. && A.Panel.Lo>0. && A.Sole.Within(-.02,.02) && A.Seat.Within(-1.5,1.5));
            assert(A.Talk.Hi>.5 && A.Speech>Hz && A.Stress.Hi>.6 && A.Look.Hi-A.Look.Lo>.5);
            assert(A.HandSpeed.Hi<.25 && A.HeadSpeed.Hi<6. && A.Dog.Lo>0. && Between.Lo>0.);
            if (!J) assert(A.Palm[0].Hi<6. && A.Palm[1].Hi<5. && A.Grip[0].Lo>0. && A.Grip[1].Lo>0. &&
                           A.Stem.Lo>0. && A.Pedal.Lo>0.);
        }
    }
}
