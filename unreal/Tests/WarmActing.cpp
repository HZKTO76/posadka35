// №37. Мимика и кости P35H на 30/60/120 Гц, расстояния между треугольниками в миллиметрах.
#define P35_HALT_PAPER_LIBRARY
#include "HaltPaperHands.cpp"
#include "PosadkaWarmStage.h"
#include "PosadkaWarmParcel.h"

namespace
{
namespace W=PosadkaWarm;
using P=W::Phase;
using PosadkaReunion::Gesture::Get;
using Model=PosadkaRig::Model;

struct SkinPart
{
    Tree T;
    std::vector<size_t> Index;
    explicit SkinPart(const PosadkaRig::Section& S,bool Face)
    {
        std::vector<int> Key(S.Rest.size(),-1);
        for (size_t I=0;I<S.Index.size();I+=3)
        {
            bool Add=false;
            for (int J=0;J<3;++J)
            {
                const auto& V=S.Rest[S.Index[I+J]];
                const int Bone=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
                Add|=Face ? V.P.Z>.04f && V.P.Y<1.70f:(Bone==11 || Bone==12 || Bone==22 || Bone==24);
            }
            if (!Add) continue;
            std::array<int,3> Tri{};
            for (int J=0;J<3;++J)
            {
                const int K=S.Index[I+J];
                if (Key[K]<0) {Key[K]=int(Index.size());Index.push_back(K);}
                Tri[J]=Key[K];
            }
            T.Faces.push_back(Tri);
        }
        assert(!T.Faces.empty());
        T.Points.resize(Index.size());
    }
    void Pose(const PosadkaRig::Section& S,const float* B)
    {
        for (size_t I=0;I<Index.size();++I)
        {
            const auto& V=S.Rest[Index[I]];
            T.Points[I]=PosadkaRig::Bone(B,V).Point(V.P)*100.f;
        }
        T.Refit();
    }
};
struct Contact
{
    PosadkaRig::Section Expression;
    PosadkaFace::Patch Morph;
    SkinPart Mask,Hand;
    explicit Contact(const Model& Rig):Expression(Rig.Parts[PosadkaRig::Face]),Mask(Expression,true),Hand(Rig.Parts[PosadkaRig::Body],false)
    {
        Morph.Prepare(Expression,false);
    }
    float GapMM(const Model& Rig,const PosadkaFace::Cue& F,const float* B)
    {
        Morph.Apply(Expression,F.Smile,F.Tension,F.Jaw,F.Round,F.Downturn);
        Mask.Pose(Expression,B);
        Hand.Pose(Rig.Parts[PosadkaRig::Body],B);
        Gap D;
        Hand.T.Compare(Mask.T,D);
        return 10.f*std::sqrt(D.D);
    }
};
struct ParcelTest
{
    Tree Keys;
    SkinPart Right;
    float Desk=1.e3f;
    explicit ParcelTest(const Model& M):Right(M.Parts[PosadkaRig::Body],false)
    {
        const auto Part=W::Parcel::Bouquet();
        for (const auto& V:Part.Vertices)
            Keys.Points.push_back({V.Position[0],V.Position[1]-47.f,V.Position[2]+103.02f});
        for (size_t I=0;I<Part.Indices.size();I+=3)
            Keys.Faces.push_back({int(Part.Indices[I]),int(Part.Indices[I+1]),int(Part.Indices[I+2])});
        Keys.Refit();
    }
    float GapMM(const Model& M,const float* B)
    {
        Right.Pose(M.Parts[PosadkaRig::Body],B);
        const auto At=W::Where(true);
        const float A=At.Yaw*std::numbers::pi_v<float>/180.f,C=std::cos(A),S=std::sin(A);
        for (auto& V:Right.T.Points)
        {
            V={At.X+S*V.X+C*V.Z,At.Y-C*V.X+S*V.Z,At.Z+V.Y};
            Desk=std::min(Desk,std::max({std::abs(V.X)-23.f,std::abs(V.Y)-78.f,V.Z-103.f,94.f-V.Z}));
        }
        Right.T.Refit();
        Gap D;
        Right.T.Compare(Keys,D);
        return 10.f*std::sqrt(D.D);
    }
};
float Length(Vec V){return std::sqrt(V.Size2());}
void Run(const PosadkaGait::Library& G,const Model& M,Contact& Chin,ParcelTest& Parcel,bool Friend,int Hz)
{
    W::Take V;
    V.Clock=6.61;

    std::array<Vec,3> Prev[2]{};
    int I=0;
    for (P Scene:{P::Greeting,P::Unbox,P::Ponder,P::Vow,P::Call,P::Squint,P::Edit,P::TakeOne})
    {
        V.Cut(Scene);
        const double Span=Scene==P::Edit ? 2.:W::Take::Duration(Scene);
        float Near=1.e5f,Far=0,Raise=0,Smile=0,Jaw=0,Speed=0,Wrist=0;
        int Frames=0,Hits=0;
        bool Lifted=false,Teeth=false;
        for (;V.T<Span-1.e-6;V.T+=1./Hz,V.Clock+=1./Hz,++I,++Frames)
        {
            const auto F=W::Face(V,Friend);
            float B[27*12]{};
            const auto Blink=W::Pose(V,Friend,G,M,B);
            for (const auto X:B) assert(std::isfinite(X));
            assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f && F.Jaw>=0.f && F.Jaw<=1.f);
            const bool Talking=V.Speaker()==(Friend ? W::Voice::Utug:W::Voice::Tsarev);
            if (!Talking && Scene!=P::Squint) assert(!F.Jaw && !F.Round);
            if (Scene==P::Squint && !Friend)
                Teeth|=F.Squint>.38f && F.Squint<.42f && F.Jaw>.4f && F.Tension>.88f && F.Round<-.68f && F.Glance<-.82f;
            Smile=std::max(Smile,F.Smile);Jaw=std::max(Jaw,F.Jaw);
            for (int Side:{0,1})
            {
                const float S=Side ? 1.f:-1.f;
                const int Joint=Side ? 5:9;
                const auto A=Get(B,Joint).Point({S*.1803f,1.383f,-.005f});
                const auto E=Get(B,Joint+1).Point({S*.1803f,1.093f,-.005f});
                const auto R=Get(B,Joint+2).Point({S*.1803f,.838f,-.005f});
                const auto K=Get(B,Joint+2).Point({S*.1783f,.723f,-.0027f});
                const auto Tip=Get(B,Side ? 21:22).Point({S*.1673f,.665f,-.0081f});
                Lifted|=R.Y>1.42f && Tip.Y>1.58f;
                const auto Angle=std::acos(std::clamp((R-E).Unit().Dot((K-R).Unit()),-1.f,1.f))*180.f/std::numbers::pi_v<float>;
                assert(std::abs(Length(E-A)-.29f)<.0001f && std::abs(Length(R-E)-.255f)<.0001f);
                const std::array<Vec,3> Now{E,R,Tip};
                if (I) for (int J=0;J<3;++J) Speed=std::max(Speed,Hz*Length(Now[J]-Prev[Side][J]));
                Prev[Side]=Now;
                Wrist=std::max(Wrist,Angle);Raise=std::max(Raise,R.Y);
            }
            if (Friend && Scene==P::Call)
            {
                const float D=Parcel.GapMM(M,B);
                if (D<=0.f) ++Hits;
                Near=std::min(Near,D);
                if (V.T>=1.86 && V.T<=2.02) Far=std::max(Far,D);
            }
            if (!Friend && Scene==P::Ponder)
            {
                const float D=Chin.GapMM(M,F,B);
                if (D<=0.f) ++Hits;
                Near=std::min(Near,D);
                if (V.T>=1. && V.T<=2.78) Far=std::max(Far,D);
            }
        }
        std::printf("%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n",Hz,int(Scene),int(Friend),Frames,Speed,Wrist,Raise,Smile,Jaw,Near>9999 ? -1.f:Near,Far,Hits);
        std::fflush(stdout);
        if (Scene==P::Greeting && !Friend) assert(Lifted && Smile>.7f && Jaw>.55f);
        if (Scene==P::Squint && !Friend) assert(Teeth);
        if (Scene==P::Call && Friend) assert(!Hits && Parcel.Desk>.1f && Far<13.f && Jaw>.4f && Smile>.5f);
        if (Scene==P::Edit) assert(!Jaw && !Smile);
        if (Scene==P::Unbox) assert(Jaw>.45f && Smile>.4f);
        if (Scene==P::Ponder && !Friend) assert(!Hits && Near>.1f && Far<2.5f);
        assert(Speed<3.6f && Wrist<60.f);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaGait::Library G;
    Model T,U;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(T,std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(U,std::filesystem::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaOral::Fit(T,false) && PosadkaOral::Fit(U,true));
    assert(!PosadkaUtug::IsWitness(T) && PosadkaUtug::IsWitness(U));
    Contact C(T);
    ParcelTest Q(U);
    std::puts("hz,phase,utug,frames,peak_m_s,wrist_deg,raise_m,smile,jaw,nearest_mm,held_max_mm,hits");
    for (int Hz:{30,60,120})
    {
        Run(G,T,C,Q,false,Hz);Run(G,U,C,Q,true,Hz);
    }
}
