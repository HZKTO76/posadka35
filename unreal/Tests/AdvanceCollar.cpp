// №52. AdvanceCollar DATA UTUG [--measure]. Видимый прорыв шеи через
// сорочку слева от бабочки. Геометрия P35H, камера 305, растр 696×290.
#include "StarletCast.h"
#include "AdvanceReview.h"

namespace
{
using namespace PosadkaAdvance;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Cross;

struct Collar
{
    enum Surface {Other,Shirt,Skin};
    struct Pixel {float InverseDepth;Surface Layer;};
    static constexpr int Width=70,Height=42;
    Pixel Pixels[Height][Width]{};
    int Left=0;
    static constexpr int Top=158;

    void Draw(Vec A,Vec B,Vec C,Surface Layer)
    {
        const int X0=std::max(Left,int(std::min({A.X,B.X,C.X})));
        const int X1=std::min(Left+Width-1,int(std::max({A.X,B.X,C.X})));
        const int Y0=std::max(Top,int(std::min({A.Y,B.Y,C.Y})));
        const int Y1=std::min(Top+Height-1,int(std::max({A.Y,B.Y,C.Y})));
        if (X0>X1 || Y0>Y1) return;
        const Vec U=B+A*(-1),V=C+A*(-1);
        const float Den=U.X*V.Y-U.Y*V.X;
        if (std::abs(Den)<1.e-7f) return;
        for (int Y=Y0;Y<=Y1;++Y) for (int X=X0;X<=X1;++X)
        {
            const float S=((X-A.X)*V.Y-(Y-A.Y)*V.X)/Den;
            const float T=(U.X*(Y-A.Y)-U.Y*(X-A.X))/Den;
            if (S<0.f || T<0.f || S+T>1.f) continue;
            auto& P=Pixels[Y-Top][X-Left];
            const float Z=A.Z+S*U.Z+T*V.Z;
            if (Z>P.InverseDepth) P={Z,Layer};
        }
    }

    int Count(const Take& V,const StarletReview::Cast& R,bool Reference=false)
    {
        StarletReview::Bones B{};
        const auto Closed=Pose(V,true,R.Gait,R.Pilot,B.data());
        const auto C=Camera(V);
        assert(C.Cut==305);
        const Vec Eye{float(C.Eye.X),float(C.Eye.Y)-Where(true).Y,float(C.Eye.Z)};
        const Vec Aim{float(C.Target.X),float(C.Target.Y)-Where(true).Y,float(C.Target.Z)};
        const Vec Axis=(Aim+Eye*(-1)).Unit();
        const Vec Right=Cross({0,0,1},Axis).Unit(),Down=Cross(Right,Axis).Unit();
        const float Scale=348.f/std::tan(float(C.Fov)*.00872664626f);
        for (const auto L:{PosadkaRig::Body,PosadkaRig::Face})
        {
            const auto& Mesh=R.Pilot.Parts[L];
            std::vector<Vec> P(Mesh.Rest.size());
            PosadkaRig::Skin(Mesh,B.data(),Closed,[&](size_t I,Vec Point,Vec,Vec)
            {
                const Vec D=Point+Eye*(-1);
                const float Z=D.Dot(Axis);
                assert(Z>0.f);
                P[I]={348.f+Scale*D.Dot(Right)/Z,145.f+Scale*D.Dot(Down)/Z,1.f/Z};
            });
            if (L==PosadkaRig::Body)
            {
                // Та же пуговица, что в PosadkaRig::Skin. Следуем за ней,
                // оставляя открытый вырез сорочки за правой границей.
                assert(P.size()==16782);
                Left=int(P[4327].X)-83;
                assert(Left>=0 && Left+Width<=696);
            }
            for (size_t I=0;I<Mesh.Index.size();I+=3)
            {
                const auto* Id=Mesh.Index.data()+I;
                const Surface Layer=L==PosadkaRig::Face ? Skin:
                    Id[0]>=3564 && Id[0]<5658 ? Shirt:Other;
                Draw(P[Id[0]],P[Id[1]],P[Id[2]],Layer);
            }
        }
        // Нормальная граница воротника заканчивается кожей. Артефакт
        // даёт в одной строке переход ткань → кожа → снова ткань.
        int Total=0,ClothPixels=0,SkinPixels=0;
        for (const auto& Row:Pixels)
        {
            bool Fabric=false;
            int Run=0;
            for (const auto& P:Row)
            {
                ClothPixels+=P.Layer==Shirt;
                SkinPixels+=P.Layer==Skin;
                if (Fabric && P.Layer==Skin) {++Run;continue;}
                Fabric=P.Layer==Shirt;
                if (Fabric) Total+=Run;
                Run=0;
            }
        }
        if (Reference) assert(ClothPixels>100 && SkinPixels>100);
        return Total;
    }
};

void Check(const StarletReview::Cast& R,int Hz,int Pick,bool Measure)
{
    auto N=AdvanceReview::Start(Pick);
    int Shots=0,Visible=0,Peak=0,Total=0,Still=-1;
    for (int Tick=0;Tick<AdvanceReview::Length*120;Tick+=120/Hz)
    {
        // Дополнительно проверяем точный момент сравнения t18.85.jpg.
        // На 30 Гц он между кадрами, а в эфирной ветке в это время другой план.
        if (Tick==2262 && Pick!=3) Still=Collar{}.Count(N.Fund,R,true);
        if (Tick%12==0 && Camera(N.Fund).Cut==305)
        {
            const int Count=Collar{}.Count(N.Fund,R);
            ++Shots;
            Visible+=Count>3;
            Peak=std::max(Peak,Count);
            Total+=Count;
        }
        AdvanceReview::Next(N,Pick,Tick,Hz);
    }
    assert(N.Fund.Ready() && N.Fund.Pick==Pick && Shots>0);
    assert((Still>=0)==(Pick!=3 && Hz!=30));
    std::printf("%d,%d,%d,%d,%d,%d,",Hz,Pick,Shots,Visible,Peak,Total);
    if (Still>=0) std::printf("%d",Still);
    std::puts("");
    if (!Measure) assert(!Visible && Still<=3);
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,pick,closeups_10hz,frames_over_3px,peak_px,total_px,still_18_85_px");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) Check(R,Hz,Pick,argc==4);
}
