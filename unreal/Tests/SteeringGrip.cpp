// SteeringGrip DATA UTUG [subdivisions [wardrobe slot]] [--transfer|--rapid] > grip.csv
// Compare the unmodified P35G steering pose against the driver component's
// post-skinning correction. Distances use the rotating P35M, including ridges.
#include "PosadkaCabin.h"
#include "PosadkaGait.h"
#include "PosadkaRig.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include "PosadkaLineup.h"
#include "PosadkaTransfer.h"
#include <optional>
#include "PosadkaWardrobe.h"
#include <set>
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace {
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaRig::Vertex;
constexpr auto Torp=PosadkaFleet::Cabin(3), Base=PosadkaFleet::Cabin(0);
constexpr float Radius=18.2f;
constexpr int Around=64, Width=12;
constexpr int GroupCount=12;
constexpr const char* Names[]={"thumb","index","middle","ring","little","palm"};
void Require(bool Ok,const char* What) { if (!Ok) throw std::runtime_error(What); }
std::vector<uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}
Vec operator-(Vec A,Vec B) { return A+B*(-1.f); }
Vec Cross(Vec A,Vec B) { return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X}; }
Vec Local(float X,float Y,float Z)
{
    const float C=std::cos(.42f),S=std::sin(.42f);
    return {C*X+S*Z,Y,C*Z-S*X};
}
Vec AxisOffset(Vec Q)
{
    const float R=std::hypot(Q.Y,Q.Z);
    return {Q.X,Q.Y*(1-Radius/R),Q.Z*(1-Radius/R)};
}
struct Bounds
{
    Vec Lo{999,999,999},Hi{-999,-999,-999};
    void Add(Vec P)
    {
        Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
        Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
    }
    float Distance2(Vec P) const
    {
        return Vec{std::max({0.f,Lo.X-P.X,P.X-Hi.X}),std::max({0.f,Lo.Y-P.Y,P.Y-Hi.Y}),
                   std::max({0.f,Lo.Z-P.Z,P.Z-Hi.Z})}.Size2();
    }
};
struct Triangle
{
    Bounds Box;
    Vec A,B,C,N;
    static Vec Edge(Vec P,Vec U,Vec V)
    {
        const auto D=V-U;
        return U+D*std::clamp((P-U).Dot(D)/D.Size2(),0.f,1.f);
    }
    Vec Nearest(Vec P) const
    {
        const Vec AB=B-A,AC=C-A,AP=P-A;
        const Vec D=Cross(AB,AC);
        const float X=Cross(AP,AC).Dot(D),Y=Cross(AB,AP).Dot(D);
        if (X>=0 && Y>=0 && X+Y<=D.Size2()) return P-N*N.Dot(AP);
        Vec R=Edge(P,A,B);
        for (Vec Q:{Edge(P,B,C),Edge(P,C,A)}) if ((P-Q).Size2()<(P-R).Size2()) R=Q;
        return R;
    }
};
struct Rim
{
    struct Sector { Bounds Box; std::array<Triangle,Width*2> Faces; };
    std::array<Sector,Around> Sectors;
    explicit Rim(const fs::path& Data)
    {
        const auto Bytes=Read(Data/"meshes/saray_steering.p35");
        std::vector<PosadkaBake::FSection> Mesh;
        Require(!PosadkaBake::Parse(Bytes,Mesh) && Mesh.size()==1 &&
            Mesh[0].NumVertices==PosadkaFleet::SteeringVertices &&
            Mesh[0].NumIndices==PosadkaFleet::SteeringVertices,"saray_steering topology");
        const auto& M=Mesh[0];
        const auto Point=[&](uint32_t I)
        {
            const auto V=M.Vertex(M.IndexAt(I));
            return Local(V.Position[0]-Base.Pivot.X,V.Position[1]-Base.Pivot.Y,V.Position[2]-Base.Pivot.Z);
        };
        // First 64 x 12 quads form the closed hoop. Derive mean-line radius
        // independently from opposite axial (90/270 degree) profile samples.
        float Min=100.f,Max=0.f,MajorMin=100.f,MajorMax=0.f;
        int I=0;
        for (auto& S:Sectors)
        {
            for (auto& F:S.Faces)
            {
                F.A=Point(I++); F.B=Point(I++); F.C=Point(I++);
                for (auto P:{F.A,F.B,F.C})
                {
                    S.Box.Add(P); F.Box.Add(P);
                    const float D=std::sqrt(AxisOffset(P).Size2());
                    Min=std::min(Min,D);Max=std::max(Max,D);
                    if (std::abs(P.X)>1.42f && std::abs(std::hypot(P.Y,P.Z)-Radius)<.03f)
                    {
                        MajorMin=std::min(MajorMin,std::hypot(P.Y,P.Z));
                        MajorMax=std::max(MajorMax,std::hypot(P.Y,P.Z));
                    }
                }
                F.N=Cross(F.B-F.A,F.C-F.A).Unit();
                const float Out=F.N.Dot(AxisOffset((F.A+F.B+F.C)*(1.f/3.f)));
                Require(std::abs(Out)>.5f,"rim normal");
                if (Out<0) F.N=F.N*(-1.f);
            }
        }
        Require(Min>1.4f && Max<2.f && MajorMin>18.19f && MajorMax<18.21f && MajorMax>=MajorMin,"unexpected hoop");
        std::fprintf(stderr,"Torp pivot-driver (%.1f,%.1f,%.1f) cm; hoop %d triangles; axial sections %.4f..%.4f mm; tube %.4f..%.4f mm\n",
            Torp.Pivot.X-Torp.Driver.X,Torp.Pivot.Y-Torp.Driver.Y,Torp.Pivot.Z-Torp.Driver.Z,I/3,
            10*MajorMin,10*MajorMax,10*Min,10*Max);
    }
    float SignedMM(Vec P) const
    {
        float Best=1.e12f,Sign=1.f;
        // Start close to the projected angle. AABB pruning still tests every
        // sector with a potential closest point regardless of the start index.
        const int First=int(std::round(-std::atan2(P.Y,P.Z)*(Around/6.28318530718f)))+Around;
        for (int K=0;K<Around;++K)
        {
            const auto& S=Sectors[(First+K)%Around];
            if (S.Box.Distance2(P)>=Best) continue;
            for (const auto& F:S.Faces)
            {
                if (F.Box.Distance2(P)>=Best) continue;
                const Vec D=P-F.Nearest(P);
                const float Dist=D.Size2();
                if (Dist<Best) {Best=Dist;Sign=F.N.Dot(D)<0.f ? -1.f:1.f;}
            }
        }
        return 10*Sign*std::sqrt(Best);
    }
};
// Same dominant joint, reach cut and bind-space finger boundaries as PhoneContact.
// The unassigned lower palm is an extra, separate penetration control.
int Digit(const Vertex& V)
{
    const int K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
    const int Offset=V.P.X>0.f ? 0:6;
    if (K==23 || K==24) return Offset;
    if (K!=7 && K!=8 && K!=11 && K!=12 && K!=21 && K!=22) return -1;
    if (V.P.Y>.736f) return Offset+5;
    const float Z=100*V.P.Z,D=73-100*V.P.Y;
    return Offset+(Z>2.45f+.12f*D ? 1:Z>.25f-.16f*D ? 2:Z>-2.425f-.27f*D ? 3:4);
}
constexpr auto TorpCar=PosadkaLineup::Layout(PosadkaLineup::Torp);
constexpr auto LanosCar=PosadkaLineup::Layout(PosadkaLineup::Lanos);
constexpr bool Fits(const PosadkaFleet::Layout& C)
{
    return C.Pivot.X-C.Driver.X==40. && C.Pivot.Y-C.Driver.Y==0. && C.Pivot.Z-C.Driver.Z==63.;
}
static_assert(Fits(TorpCar) && Fits(LanosCar) && !PosadkaLineup::Samara(PosadkaLineup::Torp)
              && !PosadkaLineup::Samara(PosadkaLineup::Lanos));
struct Face
{
    Vec P[3];
    Bounds Box;
    int Group,ID;
    Face(Vec A,Vec B,Vec C,int G,int I):P{A,B,C},Group(G),ID(I) {for (Vec V:P) Box.Add(V);}
    bool Meets(const Bounds& B) const
    {
        return Box.Lo.X<=B.Hi.X && Box.Lo.Y<=B.Hi.Y && Box.Lo.Z<=B.Hi.Z &&
               Box.Hi.X>=B.Lo.X && Box.Hi.Y>=B.Lo.Y && Box.Hi.Z>=B.Lo.Z;
    }
    // Proper intersection, excluding tangent and coplanar contacts, per FingerContact.
    bool PiercedBy(const Face& T) const
    {
        const Vec U=P[1]-P[0],V=P[2]-P[0],N=Cross(U,V);
        for (int I=0;I<3;++I)
        {
            const Vec X=T.P[I]-P[0],Y=T.P[(I+1)%3]-P[0];
            const float S=X.Dot(N),D=Y.Dot(N);
            if (S*D>=0.f) continue;
            const Vec H=X+(Y-X)*(S/(S-D));
            const float L=Cross(H,V).Dot(N),M=Cross(U,H).Dot(N);
            if (L>0 && M>0 && L+M<N.Size2()) return true;
        }
        return false;
    }
    bool Cuts(const Face& B) const {return PiercedBy(B) || B.PiercedBy(*this);}
};
struct Count
{
    int Ring=0,Spokes=0,Hub=0;
    void AddWheel(int Group)
    {
        if (Group==0) ++Ring;
        else if (Group==4) ++Hub;
        else ++Spokes;
    }
};
struct Wheel
{
    struct Node { Bounds Box; int Begin,End,L=-1,R=-1; };
    std::vector<Face> Faces;
    std::vector<Node> Tree;
    // PassengerClearance-style AABB tree; retain surface type and index.
    int Split(int Begin,int End)
    {
        const int I=int(Tree.size());
        Node A{{},Begin,End};
        for (int J=Begin;J<End;++J) for (auto P:Faces[J].P) A.Box.Add(P);
        Tree.push_back(A);
        if (End-Begin>8)
        {
            const Vec D=A.Box.Hi-A.Box.Lo;
            const auto Key=[&](const Face& T)
            {
                const Vec M=T.P[0]+T.P[1]+T.P[2];
                return D.Z>std::max(D.X,D.Y) ? M.Z : D.Y>D.X ? M.Y : M.X;
            };
            const int Mid=(Begin+End)/2;
            std::nth_element(Faces.begin()+Begin,Faces.begin()+Mid,Faces.begin()+End,
                [&](const Face& L,const Face& R){return Key(L)<Key(R);});
            const int L=Split(Begin,Mid),R=Split(Mid,End);
            Tree[I].L=L; Tree[I].R=R;
        }
        return I;
    }
    explicit Wheel(const fs::path& Data)
    {
        auto Bytes=Read(Data/"meshes/saray_steering.p35");
        std::vector<PosadkaBake::FSection> Mesh;
        Require(!PosadkaBake::Parse(Bytes,Mesh) && Mesh.size()==1 && Mesh[0].NumIndices==9360,"wheel layout");
        const auto& M=Mesh.front();
        const auto Point=[&](int I)
        {
            const auto V=M.Vertex(M.IndexAt(I));
            return Local(V.Position[0]-Base.Pivot.X,V.Position[1]-Base.Pivot.Y,V.Position[2]-Base.Pivot.Z);
        };
        // Original wheel: 64x12 quads, three 208-triangle spokes, centre.
        for (int I=0;I<9360;I+=3)
        {
            const int Group=I<4608 ? 0 : I<6480 ? 1+(I-4608)/624:4;
            const Vec A=Point(I),B=Point(I+1),C=Point(I+2);
            for (Vec V:{A,B,C})
            {
                if (!Group) Require(AxisOffset(V).Size2()<4.f,"rim order");
                if (Group==1) Require(V.Y>3.f,"right spoke order");
                if (Group==2) Require(V.Y< -3.f,"left spoke order");
                if (Group==3) Require(V.Z< -3.f,"bottom spoke order");
                if (Group==4) Require(std::hypot(V.Y,V.Z)<5.61f,"hub order");
            }
            Faces.emplace_back(A,B,C,Group,I/3);
        }
        Split(0,int(Faces.size()));
    }
    void Test(const Face& F,Count& H,int I=0) const
    {
        const auto& N=Tree[I];
        if (!F.Meets(N.Box)) return;
        if (N.L>=0){Test(F,H,N.L);Test(F,H,N.R);return;}
        for (int J=N.Begin;J<N.End;++J)
            if (F.Meets(Faces[J].Box) && F.Cuts(Faces[J])) H.AddWheel(Faces[J].Group);
    }
};
struct BodyID {int ID,Group;};
void Run(const fs::path& Root,const char* Actor,const PosadkaGait::Library& Motion,const Wheel& W,const Rim& Hoop,int Parts,
         const fs::path& Wardrobe,int Slot,bool Transfer,bool Rapid)
{
    PosadkaRig::Model Model;
    auto Bytes=Read(Root/"runtime"/(std::string(Actor)+".rig"));
    Require(Model.Load(Bytes.data(),Bytes.size()),"rig");
    auto& Body=Model.Parts[PosadkaRig::Body];
    if (Slot)
    {
        const auto Name=std::string(Actor)+"_"+std::to_string(Slot)+".wear";
        const auto Wear=Read(Wardrobe/"runtime/wardrobe"/Name);
        Require(PosadkaWardrobe::Read(Body,std::string_view(Actor)=="utug",Slot,Wear.data(),Wear.size()),"suit");
    }
    std::vector<BodyID> Faces;
    std::vector<Vec> Positions(Body.Rest.size());
    int Triangles[GroupCount]{};
    for (int I=0;I<int(Body.Index.size());I+=3)
    {
        const auto At=[&](int J){return Digit(Body.Rest[Body.Index[I+J]]);};
        const int A=At(0),B=At(1),C=At(2);
        // PhoneContact uses majority group. At a mixed web retain the
        // triangle with the palm, without assigning an arbitrary digit.
        int K=A==B || A==C ? A:B==C ? B:-1;
        if (K<0)
        {
            const int M=std::max({A,B,C});
            if (M<0) continue;
            K=M<6 ? 5:11;
        }
        Faces.push_back({I/3,K}); ++Triangles[K];
    }
    for (int J:Triangles) Require(J>20,"missing digit");
    std::vector<Face> Active; Active.reserve(Faces.size());
    int Violations=0;
    PosadkaTransfer::Feed Feed;
    for (int Step=-36*Parts;Step<=36*Parts;++Step)
    {
        const float Key=float(Step)/Parts;
        const float Input=std::clamp(Key/32.f,-1.f,1.f);
        // Контрруление, остановка на упоре и возврат. Один отсчёт на шаг физики.
        const float Actual=Rapid ? .74f*std::clamp(1.3f*std::sin(.174532925f*Key),-1.f,1.f)
                                 :Input*(.62f+.03f*std::max(0.f,std::abs(Key)-32));
        const float Steer=Rapid ? std::clamp(Actual/.62f,-1.f,1.f):Input;
        const float C=std::cos(3.2f*Actual),S=std::sin(3.2f*Actual);
        float Bones[324]{};
        Motion.Sample(0,0,0,0,0,0,Steer,Bones);
        const PosadkaSteeringGrip::Grip G(Bones,3.2f*Actual);
        std::optional<PosadkaTransfer::Pose> Change;
        if (Transfer)
        {
            const bool Utug=std::string_view(Actor)=="utug";
            if (Rapid) Feed.Step(3.2f*Actual,Utug);
            const auto Target=Rapid ? Feed.Current:PosadkaTransfer::Frame(3.2f*Actual,Utug);
            Change.emplace(Bones,Utug,3.2f*Actual,0.f,0.f,Target);
        }
        std::set<std::pair<int,int>> Seam[2];
        for (int Pass=0;Pass<=1;++Pass)
        {
            float Distance[GroupCount];
            std::fill_n(Distance,GroupCount,1.e6f);
            PosadkaRig::Skin(Body,Bones,0,[&](size_t I,Vec P,Vec Normal,Vec Tangent)
            {
                const auto& V=Body.Rest[I];
                const Vec Rest=P;
                if (Pass && Change) Change->Apply(V,P,&Normal,&Tangent);
                else if (Pass) G.Apply(V,P,&Normal,&Tangent);
                Require(P.Valid(300.f) && std::abs(Normal.Size2()-1.f)<.0001f &&
                    std::abs(Tangent.Size2()-1.f)<.0001f && std::abs(Normal.Dot(Tangent))<.0001f,
                    "invalid steering basis");
                if (V.P.Y>=.79f && (P-Rest).Size2()>0.f)
                {
                    bool Sleeve=false;
                    for (int J=0;J<4;++J) Sleeve|=(V.Joint[J]==5 || V.Joint[J]==6) && V.Weight[J];
                    Require(Transfer && Sleeve && V.P.Y>.86f && V.P.Y<1.32f && P.X==Rest.X && P.Z==Rest.Z,"moved wrist");
                }
                const Vec Q=Local(P.X-40.f,P.Y,P.Z-63.f);
                Positions[I]={Q.X,C*Q.Y-S*Q.Z,S*Q.Y+C*Q.Z};
                const int K=Digit(V);
                if (K>=0) Distance[K]=std::min(Distance[K],Hoop.SignedMM(Positions[I]));
            });
            Count Hits{};
            int Crossings=0;
            Active.clear();
            for (const auto& [I,K]:Faces)
            {
                const auto At=[&](int J){return Positions[Body.Index[3*I+J]];};
                Active.emplace_back(At(0),At(1),At(2),K,I);
                W.Test(Active.back(),Hits);
            }
            std::sort(Active.begin(),Active.end(),[](const Face& A,const Face& B){return A.Box.Lo.Z<B.Box.Lo.Z;});
            for (int I=0;I<int(Active.size());++I)
            {
                const auto& A=Active[I];
                for (int J=I+1;J<int(Active.size());++J)
                {
                    const auto& B=Active[J];
                    if (B.Box.Lo.Z>A.Box.Hi.Z) break;
                    if (!A.Meets(B.Box)) continue;
                    bool Adjacent=false;
                    for (auto U:A.P) for (auto V:B.P) Adjacent|=(U-V).Size2()<1.e-10f;
                    if (Adjacent || !A.Cuts(B)) continue;
                    if (A.Group%6==5 && B.Group%6==5) Seam[Pass].insert(std::minmax(A.ID,B.ID));
                    else ++Crossings;
                }
            }
            float Closest=100.f,Farthest=-100.f;
            for (int I=0;I<GroupCount;++I) if (I%6!=5)
            {
                Closest=std::min(Closest,Distance[I]);
                Farthest=std::max(Farthest,Distance[I]);
            }
            std::printf("%s,%.6f,%d,%d,%d,%d,%d,%zu,%.5f,%.5f",Actor,Actual,Pass,Hits.Ring,
                Hits.Spokes,Hits.Hub,Crossings,Seam[Pass].size(),Closest,Farthest);
            for (float D:Distance) std::printf(",%.5f",D);
            std::puts("");
            if (Pass && (Hits.Ring || Hits.Spokes || Hits.Hub || Crossings ||
                         Closest<0.f || Farthest>4.f || Seam[0]!=Seam[1]))
            {
                if (++Violations<=5) std::fprintf(stderr,"%s steer %.6f rim %d spokes %d hub %d fingers %d seam %d min %.3f max %.3f\n",
                    Actor,Actual,Hits.Ring,Hits.Spokes,Hits.Hub,Crossings,int(Seam[0]!=Seam[1]),Closest,Farthest);
            }
        }
    }
    Require(!Violations,"steering clearance");
}
}

int main(int argc,char** argv)
try
{
    const bool Rapid=argc>=4 && std::string_view(argv[argc-1])=="--rapid";
    const bool Transfer=Rapid || (argc>=4 && std::string_view(argv[argc-1])=="--transfer");
    if (Transfer) --argc;
    Require(argc==3 || argc==4 || argc==6,"SteeringGrip DATA UTUG [subdivisions [wardrobe slot]] [--transfer|--rapid]");
    const fs::path Wardrobe=argc==6 ? argv[4]:"";
    const int Slot=argc==6 ? std::stoi(argv[5]):0;
    Require(argc!=6 || (Slot>0 && Slot<PosadkaWardrobe::Count),"invalid slot");
    const int Parts=argc>=4 ? std::stoi(argv[3]):1;
    Require(Parts>=1 && Parts<=32,"subdivisions out of range");
    const Wheel W(argv[1]);
    const Rim Hoop(argv[1]);
    PosadkaGait::Library Motion;
    const auto Bytes=Read(fs::path(argv[1])/"runtime/hero.gait");
    Require(Motion.Load(Bytes.data(),Bytes.size()),"gait");
    std::printf("actor,steer_rad,after,ring,spokes,hub,finger_pairs,seam_pairs,min_mm,max_mm");
    for (const char* Side:{"left","right"}) for (auto Name:Names) std::printf(",%s_%s_mm",Side,Name);
    std::puts("");
    Run(argv[1],"hero",Motion,W,Hoop,Parts,Wardrobe,Slot,Transfer,Rapid);
    Run(argv[2],"utug",Motion,W,Hoop,Parts,Wardrobe,Slot,Transfer,Rapid);
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"SteeringGrip: %s\n",E.what());
    return 1;
}
