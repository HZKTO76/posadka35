// Run from unreal/ with all 24 Coachwork exports in BAKED/{0..23}.
// git show 1a522fe:unreal/Source/Posadka35/PosadkaHoodFace.h | sed 's/namespace PosadkaPanels/namespace PreviousReach/;s/HoodStop Confirmed/PosadkaPanels::HoodStop Confirmed/' > /tmp/OldReach.h
// c++ -std=c++20 -O2 -I/tmp -ISource/Posadka35 Tests/HoodReachAudit.cpp -o /tmp/audit
// /tmp/audit Content/PosadkaData/runtime BAKED > audit.csv
// To audit the optional box sweep use 8623af5 in git show and append --span.
#include "DebrisFixture.h"
#include "OldReach.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <numbers>
#include <string_view>

namespace
{
using namespace DebrisFixture;
struct Road final : Scene
{
    Cloud SkinPoints;
    Cloud Skin(int I) const override { return I==0 ? SkinPoints:Cloud{}; }
    bool Trace(Vec,Vec,Plane&) const override { return false; }
};

struct Clouds { Cloud Full,Sample; };

// One oblique load on the frame, then freeze the open hood at 200 ms.
// Both implementations receive the same rounded SampleSkin cloud.
Clouds Freeze(const fs::path& Runtime,const fs::path& Baked,int Id,int Side)
{
    const auto& E=PosadkaLineup::Cars[Id];
    const int Model=Profile(Id,E.Base);
    const std::string Source=Bodies::File(E.Source),Base=Bodies::File(E.Base);
    Clouds Data;
    Data.Full=Mesh(Baked/std::to_string(Id)/(Source+"_1.p35"));
    Road World;
    World.SkinPoints=SampleSkin(Data.Full);
    auto Car=std::make_unique<Bodies>();
    if (!Car->Load(E.Base,Read(Runtime/(Base+".soft"))) || !Car->Select(E.Base,Id))
        throw std::runtime_error("body");
    const Vec P{.59*Side,.45,Shapes[Model].FrontBumper-.05},N{-.6*Side,0.,-.8};
    if (!Car->Shell().Hit(P,N,13.,.19,6.*Side)) throw std::runtime_error("first contact");
    Car->Panels().Hit(Model,P,N,13.,.19,6.*Side);
    for (int I=0;I<24;++I)
    {
        Car->Shell().Step(PosadkaDrive::StepTime);
        Car->Panels().Step(PosadkaDrive::StepTime,Car->Shell(),{},&World);
    }
    Field Image;
    if (!Car->Refresh() || !Car->Panels().RaisedHood() || !Car->Panels().BuildLive(0,Car->Grid,Image))
        throw std::runtime_error("raised hood");
    const auto Pose=Car->Panels().Get(0,{});
    Data.Sample=World.SkinPoints;
    for (Cloud* Points:{&Data.Full,&Data.Sample}) for (Vec& V:*Points)
    {
        const auto D=Image.At({100.*V.Z,-100.*V.X,100.*V.Y});
        V=Pose.Origin+Pose.Apply(V+Vec{-D.Y,D.Z,D.X}*.01);
        if (!std::isfinite(V.Squared())) throw std::runtime_error("invalid vertex");
    }
    return Data;
}

constexpr int Radius=70,StepMM=15;
struct Slice
{
    int WidthMM,InsetMM;
    Vec Origin,Normal,Tangent;
    double Offset(Vec V) const { return 1000.*(V-Origin).Dot(Tangent); }
    bool Within(Vec V,int Centre) const
    {
        return V.Y>=.44 && std::abs(Offset(V)-Centre*StepMM)<=WidthMM*.5;
    }
};

// Build the independent height threshold for every post centre from ALL
// exported vertices. The physical threshold excludes the trace's 1 mm slack.
using Heights=std::array<double,2*Radius+1>;
Heights Thresholds(const Slice& S,const Cloud& Points,double LimitMM=1.e6)
{
    Heights Min;
    Min.fill(10.);
    for (const auto P:Points)
    {
        const double Depth=1000.*(S.Origin-P).Dot(S.Normal);
        if (Depth<S.InsetMM || Depth>LimitMM) continue;
        const int J=int(std::round(S.Offset(P)/StepMM));
        const int Count=(S.WidthMM+2*StepMM-1)/(2*StepMM);
        for (int C=std::max(-Radius,J-Count);C<=std::min(Radius,J+Count);++C)
            if (S.Within(P,C)) Min[C+Radius]=std::min(Min[C+Radius],P.Y);
    }
    return Min;
}

// An oriented box sweeps ±10 cm along the normal. Its first contact may be
// anywhere in the overlap. Try its midpoint and both ends independently.
// The box never confirms a hit. Only Covers can populate the actual stop.
bool Sweep(const Slice& S,int Centre,double Top,Vec A,Vec B,int End,Vec& Hint)
{
    if (std::abs(A.Y-B.Y)>1.e-9 || std::abs((A-S.Origin).Dot(S.Normal))>1.e-9 ||
        std::abs((B-S.Origin).Dot(S.Normal))>1.e-9) throw std::runtime_error("invalid sweep");
    const double L=std::max(std::min(S.Offset(A),S.Offset(B)),Centre*StepMM-.5*S.WidthMM);
    const double R=std::min(std::max(S.Offset(A),S.Offset(B)),Centre*StepMM+.5*S.WidthMM);
    if (L>R || A.Y-.005>Top || A.Y+.005<.44) return false;
    const double Offset=End==1 ? L:End==2 ? R:.5*(L+R);
    Hint=S.Origin+S.Tangent*(.001*Offset)-S.Normal*(.001*S.InsetMM);
    Hint.Y=std::clamp(A.Y,.44,Top);
    return true;
}

struct Totals
{
    int Truth=0,Before=0,After=0,New=0,Lost=0,FalseBefore=0,FalseAfter=0,Moved=0,MaxRays=0;
    int OldRays=0,NewRays=0,NewFalse=0;
    int Sweeps=0,Hints=0,Follow=0,MaxFollow=0,MaxQueries=0,Beyond=0,Missing=0;
};
struct Reference { Heights Full,Limit,Sample; };
using Series=std::array<Totals,3>;
Series Test(const Slice& S,const Clouds& Data,const Reference& Ref,int TopMM,bool Span)
{
    const double Top=.001*TopMM;
    int Centre=0,Rays=0;
    auto Covers=[&](Vec P,double Depth,HoodStop& Stop)
    {
        if (!(Depth>=0. && Depth<=.09) || std::abs((P-S.Origin).Dot(S.Normal))>1.e-9)
            throw std::runtime_error("invalid probe");
        ++Rays;
        if (!S.Within(P,Centre) || P.Y>Top || S.InsetMM>1000.*Depth+1.) return false;
        // Same component and unit normal. Like Edge.Covered in PosadkaCar,
        // keep the signed penetration even within the 1 mm trace tolerance.
        const double Gap=.001*S.InsetMM;
        Stop={{P-S.Normal*Gap,S.Normal},17,Depth-Gap};
        return true;
    };
    PreviousReach::HoodFace A{S.Origin,S.Normal,{}};
    HoodFace B{S.Origin,S.Normal,{}};
    A.Covered=[&](Vec P,double D){ return Covers(P,D,A.Confirmed); };
    B.Covered=[&](Vec P,double D){ return Covers(P,D,B.Confirmed); };
    int End=0,Boxes=0,Before=0;
    bool Located=false;
    if (Span) B.Locate=[&](Vec From,Vec To,Vec& Hint)
    {
        if (++Boxes>1 || Rays!=Before) throw std::runtime_error("sweep order");
        Located=Sweep(S,Centre,Top,From,To,End,Hint);
        return Located;
    };
    PreviousReach::HoodFootprint Old;
    HoodFootprint Updated;
    for (auto V:Data.Sample) { Old.Consider(A,V);Updated.Consider(B,V); }
    Series Rows;
    for (Centre=-Radius;Centre<=Radius;++Centre)
    {
        Vec U{},V{};
        A.Confirmed={};
        Rays=0;
        const bool Found=Old.Find(A,U);
        Before=Rays;
        bool Now=false;
        for (End=0;End<(Span ? 3:1);++End)
        {
            // If the first sweep missed the post (or was unnecessary),
            // there is no hint to perturb. Reuse that identical result.
            if (!End || Located)
            {
                B.Confirmed={};
                Boxes=Rays=0;
                Located=false;
                Now=Updated.Find(B,V);
            }
            if (Now && (B.Confirmed.Component!=17 ||
                (V-B.Confirmed.Surface.At-S.Normal*(.001*S.InsetMM)).Squared()>1.e-24 ||
                (Found ? A.Confirmed.InitialDepth!=B.Confirmed.InitialDepth:B.Confirmed.InitialDepth<0.)))
                throw std::runtime_error("confirmation mismatch");
            const int Extra=Rays-Before;
            if (Span && ((Found && Boxes) || Extra<0 || Extra>(Located ? 4:0) ||
                (Now && !Found && !Extra))) throw std::runtime_error("query budget");
            if (Span && Now && !Found)
            {
                const auto Vertex=V-S.Normal*(B.Confirmed.InitialDepth+.001*S.InsetMM);
                if (B.Confirmed.InitialDepth<.001 || std::none_of(Data.Sample.begin(),Data.Sample.end(),
                    [&](Vec P){return (P-Vertex).Squared()<1.e-24;}))
                    throw std::runtime_error("contact outside sampled sheet");
            }
            auto& R=Rows[End];
            R.OldRays+=Before;
            R.NewRays+=Rays;
            R.MaxRays=std::max(R.MaxRays,Rays);
            R.Sweeps+=Boxes;
            R.Hints+=Located;
            R.Follow+=Extra;
            R.MaxFollow=std::max(R.MaxFollow,Extra);
            R.MaxQueries=std::max(R.MaxQueries,Boxes+Rays);
            R.Lost+=Found && !Now;
            R.Moved+=Found && Now && (U-V).Squared()!=0.;
            const int I=Centre+Radius;
            if (Ref.Full[I]<=Top)
            {
                ++R.Truth;
                R.Before+=Found;
                R.After+=Now;
                R.New+=Now && !Found;
                if (!Now && Span)
                {
                    R.Beyond+=Ref.Limit[I]>Top;
                    R.Missing+=Ref.Limit[I]<=Top && Ref.Sample[I]>Top;
                }
            }
            else
            {
                R.FalseBefore+=Found;
                R.FalseAfter+=Now;
                R.NewFalse+=Now && !Found;
            }
        }
    }
    return Rows;
}
}

int main(int argc,char** argv)
try
{
    const bool Span=argc==4 && std::string_view(argv[3])=="--span";
    if (!Span && argc!=3) return 2;
    std::cout<<"id,side,angle_deg,width_mm,recess_mm,top_mm,poses,true,hit_before,hit_after,"
               "added_true,lost_contacts,changed_lever,fp_before,fp_after,max_rays,rays_before,rays_after,added_fp";
    if (Span) std::cout<<",hint,sweeps,hints,follow_rays,max_follow,max_queries,beyond_90mm,no_sample";
    std::cout<<'\n';
    int Errors=0,Added[3]={};
    const char* Labels[]={"middle","min","max"};
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int Side:{1,-1})
    {
        const auto Data=Freeze(argv[1],argv[2],Id,Side);
        const auto& Shape=Shapes[Profile(Id,PosadkaLineup::Cars[Id].Base)];
        for (double Angle:{76.5,78.5,80.5,82.5,84.5,86.5,88.5})
        for (int Width:{40,65}) for (int Inset:{0,25})
        {
            const double A=Angle*std::numbers::pi/180.;
            const Slice S{Width,Inset,{-.75*Shape.Width*Side,.28,Shape.FrontBumper-.13},
                {Side*std::sin(A),0.,-std::cos(A)},{Side*std::cos(A),0.,std::sin(A)}};
            Reference Ref{Thresholds(S,Data.Full),{},{}};
            if (Span)
            {
                Ref.Limit=Thresholds(S,Data.Full,90.);
                Ref.Sample=Thresholds(S,Data.Sample,90.);
            }
            for (int Top:{1030,1290,1550})
            {
                const auto Rows=Test(S,Data,Ref,Top,Span);
                for (int J=0;J<(Span ? 3:1);++J)
                {
                    const auto& R=Rows[J];
                    Added[J]+=R.New;
                    Errors+=R.Lost+R.Moved+R.NewFalse+(R.MaxRays>(Span ? 32:28));
                    std::cout<<Id<<','<<Side<<','<<Angle<<','<<Width<<','<<Inset<<','<<Top<<','
                             <<2*Radius+1<<','<<R.Truth<<','<<R.Before<<','<<R.After<<','<<R.New<<','
                             <<R.Lost<<','<<R.Moved<<','<<R.FalseBefore<<','<<R.FalseAfter<<','<<R.MaxRays
                             <<','<<R.OldRays<<','<<R.NewRays<<','<<R.NewFalse;
                    if (Span) std::cout<<','<<Labels[J]<<','<<R.Sweeps<<','<<R.Hints<<','<<R.Follow
                          <<','<<R.MaxFollow<<','<<R.MaxQueries<<','<<R.Beyond<<','<<R.Missing;
                    std::cout<<'\n';
                }
            }
        }
    }
    return !std::cout.flush() || Errors || !Added[0] || (Span && (!Added[1] || !Added[2])) ? 1:0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
