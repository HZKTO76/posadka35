// C++20. Eyelids Content/PosadkaData/runtime/hero.rig [--fit|--lids] > Eyelids.csv
// Pose the actual eye assembly with the head fixed. All distances in mm.
#include "../Source/Posadka35/PosadkaRig.h"
#include "../Source/Posadka35/PosadkaLids.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>
using namespace PosadkaRig;

static void Check(bool OK,const char* Message)
{
    if(!OK) throw std::runtime_error(Message);
}

static Vec operator-(Vec A,Vec B) {return A+B*(-1.f);}
static Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}
using Mesh=std::vector<Vec>;
static Mesh Pose(const Section& S,const float* Bones,float Closed)
{
    Mesh Points(S.Rest.size());
    Skin(S,Bones,Closed,[&](size_t I,Vec P,Vec N,Vec T)
    {
        Check(P.Valid(240) && std::abs(N.Size2()-1.f)<1.e-4f &&
              std::abs(T.Size2()-1.f)<1.e-4f && std::abs(T.Dot(N))<.001f,"basis");
        Points[I]=Vec{-P.Y,P.Z,P.X}*10.f;
    });
    return Points;
}

struct Triangle
{
    Vec A,B,C;
    Vec Area() const {return Cross(B-A,C-A);}
    float Distance2(Vec P) const
    {
        const Vec N=Area();
        const auto Inside=[&](Vec U,Vec V){return Cross(V-U,P-U).Dot(N)>=0.f;};
        if(N.Size2()>0 && Inside(A,B) && Inside(B,C) && Inside(C,A))
        {
            const float D=(P-A).Dot(N);
            return D*D/N.Size2();
        }
        const auto Edge=[&](Vec U,Vec V)
        {
            const Vec D=V-U;
            const float T=(P-U).Dot(D)/std::max(D.Size2(),1.e-12f);
            return (P-U-D*std::clamp(T,0.f,1.f)).Size2();
        };
        return std::min({Edge(A,B),Edge(B,C),Edge(C,A)});
    }
};

// Rasterize a 40 mm square. Build with -DEYELID_SAMPLES_PER_MM=20
// for the additional 0.05 mm check instead of the default 0.1 mm pass.
// Only front faces write depth. No hair, glasses, lighting or skin material.
struct Projection
{
#ifdef EYELID_SAMPLES_PER_MM
    static constexpr int Samples=EYELID_SAMPLES_PER_MM;
#else
    static constexpr int Samples=10;
#endif
    static_assert(Samples==10 || Samples==20);
    static constexpr int N=40*Samples;
    static constexpr float PitchMM=1.f/Samples;
    static constexpr float PixelArea=1.f/(Samples*Samples);
    std::vector<float> Depth=std::vector<float>(N*N,-1.e6f);
    std::vector<Triangle> Surface;
    int Zeros=0,Turned=0;
    Projection(const Section& S,const Mesh& Points,Vec Center,int Yaw=0,int Pitch=0)
    {
        constexpr float Degree=.01745329252f;
        const float CosYaw=std::cos(Yaw*Degree),SinYaw=std::sin(Yaw*Degree);
        const float CosPitch=std::cos(Pitch*Degree),SinPitch=std::sin(Pitch*Degree);
        const auto Project=[&](Vec P)->Vec
        {
            const float Z=SinYaw*P.X+CosYaw*P.Z;
            return {CosYaw*P.X-SinYaw*P.Z,CosPitch*P.Y-SinPitch*Z,CosPitch*Z+SinPitch*P.Y};
        };
        for(size_t I=0;I<S.Index.size();I+=3)
        {
            const auto A=S.Index[I],B=S.Index[I+1],C=S.Index[I+2];
            const Triangle T{Points[A]-Center,Points[B]-Center,Points[C]-Center};
            // Only local triangles enter shape statistics. Rasterize the
            // complete mesh to avoid discarding occluders near the nose.
            if((T.A+T.B+T.C).Size2()<=3*3*30*30)
            {
                const Triangle Rest{S.Rest[A].P,S.Rest[B].P,S.Rest[C].P};
                if(!T.Area().Size2()) ++Zeros;
                if(T.Area().Dot(Rest.Area())<0) ++Turned;
                Surface.push_back(T);
            }
            const Triangle Image{Project(T.A),Project(T.B),Project(T.C)};
            const auto [P,Q,R]=Image;
            const Vec Area=Image.Area();
            if(Area.Z<=1.e-9f) continue;
            const auto Pixel=[](float V){return std::clamp(int((V+20)*Samples),0,N-1);};
            const int X0=Pixel(std::min({P.X,Q.X,R.X})),X1=Pixel(std::max({P.X,Q.X,R.X}));
            const int Y0=Pixel(std::min({P.Y,Q.Y,R.Y})),Y1=Pixel(std::max({P.Y,Q.Y,R.Y}));
            for(int Y=Y0;Y<=Y1;++Y)
            for(int X=X0;X<=X1;++X)
            {
                const Vec D=Vec{(X+.5f)*PitchMM-20,(Y+.5f)*PitchMM-20,0}-P;
                const float U=Cross(D,R-P).Z/Area.Z,V=Cross(Q-P,D).Z/Area.Z;
                if(U<0 || V<0 || U+V>1.f) continue;
                float& Z=Depth[Y*N+X];
                Z=std::max(Z,P.Z+U*(Q.Z-P.Z)+V*(R.Z-P.Z));
            }
        }
    }
    struct Result {int Pixels,Peak;};
    Result Visible(const Projection& SkinDepth) const
    {
        Result Out{};
        for(int X=0;X<N;++X)
        {
            int Height=0;
            for(int Y=0;Y<N;++Y)
            {
                const int I=Y*N+X;
                if(Depth[I]>SkinDepth.Depth[I]) ++Height;
            }
            Out.Pixels+=Height;
            Out.Peak=std::max(Out.Peak,Height);
        }
        return Out;
    }
    float Gap(Vec Root) const
    {
        float D2=1.e6f;
        for(const auto& T:Surface)
        {
            // Distance to the triangle's bounding box is a lower bound.
            if(std::max({T.A.X,T.B.X,T.C.X})<Root.X-2 ||
               std::min({T.A.X,T.B.X,T.C.X})>Root.X+2) continue;
            D2=std::min(D2,T.Distance2(Root));
        }
        return std::sqrt(D2);
    }
};

int main(int Argc,char** Argv)
{
    const bool Fit=Argc==3 && std::string_view(Argv[2])=="--fit";
    const bool Lids=Argc==3 && std::string_view(Argv[2])=="--lids";
    Check(Argc==2 || Fit || Lids,"usage: Eyelids hero.rig [--fit|--lids]");
    std::ifstream Input(Argv[1],std::ios::binary);
    const std::vector<uint8_t> Raw(std::istreambuf_iterator<char>(Input),{});
    Model M;
    Check(M.Load(Raw.data(),Raw.size()),"load");
    if(Fit) Check(PosadkaPortrait::Fit(M),"fit");
    if(Lids) Check(PosadkaLids::Fit(M),"lids");
    const bool Patched=Lids || Fit;
    if(Patched) Check(!PosadkaLids::Fit(M),"repeated correction");
    Check(M.Parts[Eyes].Index.size()==3*(Fit ? 9744u : 9856u),"eye topology");
    Check(M.Parts[Lashes].Rest.size()==420*6,"lash strip count");
    std::cout<<std::fixed<<std::setprecision(4)
             <<"fit,lids,eye,closed,time_s,steer,yaw_deg,pitch_deg,step_mm,visible_mm2,peak_mm,root_count,root_p95_mm,root_max_mm,"
               "flat_eye,flat_face,flat_lashes,turned_face,turned_lashes\n";
    int Previous[2][5]{};
    for(int Step=0;Step<=8;++Step)
    {
        const float Closed=float(Step)/8;
        const auto FacePose=Pose(M.Parts[Face],nullptr,Closed);
        const auto LashPose=Pose(M.Parts[Lashes],nullptr,Closed);
        for(int Eye=0;Eye<2;++Eye)
        {
            const Vec Center=M.Centers[Eye]*1000.f;
            const Projection F(M.Parts[Face],FacePose,Center),L(M.Parts[Lashes],LashPose,Center);
            std::vector<float> Gaps;
            for(size_t I=0;I<LashPose.size();I+=6)
            {
                const Vec Root=(LashPose[I]+LashPose[I+1])*.5f-Center;
                if(Root.Valid(26)) Gaps.push_back(F.Gap(Root));
            }
            Check(Gaps.size()==(Eye==0 ? 209u : 211u),"lash count");
            std::sort(Gaps.begin(),Gaps.end());
            Check(Gaps.back()<(Patched ? .001f : .85f),"detached lash");
            Check(F.Zeros==0 && L.Zeros==0,"collapsed lid or lash");
            struct View {float Time,Steer;};
            constexpr View Views[]={{0,2},{1.5f,-1},{5,1},{7.23f,0},{13.5f,0}};
            for(int I=0;I<5;++I)
            {
                const auto [Time,Steer]=Views[I];
                float Bones[27*12]{};
                M.Gaze(Bones,Time,Steer,true);
                const Mesh EyePose=Pose(M.Parts[Eyes],Bones,0);
                const Projection E(M.Parts[Eyes],EyePose,Center);
                Check(E.Zeros==(Fit ? 0 : 56),"collapsed eye surface");
                const auto Report=[&](Projection::Result V,int Yaw,int Pitch)
                {
                    std::cout<<Fit<<','<<Lids<<','<<Eye<<','<<Closed<<','<<Time<<','<<Steer
                             <<','<<Yaw<<','<<Pitch<<','<<Projection::PitchMM<<','<<V.Pixels*Projection::PixelArea
                             <<','<<V.Peak*Projection::PitchMM
                             <<','<<Gaps.size()<<','<<Gaps[Gaps.size()*95/100]<<','<<Gaps.back()<<','<<E.Zeros
                             <<','<<F.Zeros<<','<<L.Zeros<<','<<F.Turned<<','<<L.Turned<<'\n';
                    if(Step==8) Check(V.Pixels*Projection::PixelArea<=(Patched ? 0.f : 2.6f),"visible globe at full blink");
                };
                const auto V=E.Visible(F);
                if(!Step) Check(V.Pixels*Projection::PixelArea>110 && V.Pixels*Projection::PixelArea<150,"open aperture");
                else Check(V.Pixels<Previous[Eye][I],"non-monotonic blink");
                Previous[Eye][I]=V.Pixels;
                Report(V,0,0);
                if(Step==8 && I==0)
                {
                    for(int Pitch=-15;Pitch<=15;Pitch+=5)
                    for(int Yaw=-35;Yaw<=35;Yaw+=5)
                    {
                        if(!Yaw && !Pitch) continue;
                        const Projection SkinDepth(M.Parts[Face],FacePose,Center,Yaw,Pitch);
                        const Projection Globe(M.Parts[Eyes],EyePose,Center,Yaw,Pitch);
                        Report(Globe.Visible(SkinDepth),Yaw,Pitch);
                    }
                }
            }
        }
    }
}
