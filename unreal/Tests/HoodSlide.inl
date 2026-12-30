// Finite static face after MoveSwept. World units in m, mock query units in cm.
#include <chrono>
namespace SlidingTrial
{
using namespace HoodSweep;
Vec Metres(FVector V){return {-.01*V.Y,.01*V.Z,.01*V.X};}
FVector Cm(Vec V){return FVector{V.Z,-V.X,V.Y}*100.;}

struct Street final : PosadkaPanels::Scene
{
    const World* Map=nullptr;
    std::string_view Case;
    int Tick=0;
    mutable int Calls=0,Hits=0;
    bool Trace(Vec,Vec,PosadkaPanels::Plane&) const override {return false;}
    bool Flat() const override {return Case=="flat";}
    bool TraceHood(Vec From,Vec To,unsigned Key,PosadkaPanels::Plane& Hit) const
    {
        ++Calls;
        if (Case=="clear" || (Case=="remove" && Tick>1)) return false;
        SurfaceProbe Probe;
        Probe.World=Map;
        if (!Probe.TraceHood(From,To,Case=="wrong" ? Key+100:Key,Hit)) return false;
        if (Case=="reverse") Hit.Normal=Hit.Normal*(-1.);
        ++Hits;
        return true;
    }
};

struct Readout
{
    int Hits=0,Queries=0,Peak=0,Inside=0,Mask=0;
    double Gap=1.e6,Deg=0.,StepUs=0.;
    unsigned Tyres=0;
    std::array<double,4> Air{};
    Cloud Frame;
    std::vector<PosadkaDamage::Pixel> Texels;
};

Readout Drive(const Surface& Road,const Cloud& Mesh,const fs::path& Src,int Side,int Tilt,
              Ridge Post,std::string_view Case,int Hz,const fs::path& ExportPath,int EndTick=12,bool SheetOnly=false)
{
    if (EndTick<1 || EndTick>12 || (EndTick*Hz)%120)
        throw std::runtime_error("unaligned capture");
    Readout R;
    Run(Road,Mesh,Src,{},Side,Tilt,"post",Post,[&](APosadkaCar& Car,FVector Start,FQuat Basis)
    {
        auto& Body=Car.Bodies;
        const auto& Map=Car.Map;
        if (Case=="other") Car.Map.Separate=true;
        const auto Along=FVector::CrossProduct(Map.Up,Map.Face);
        const auto Dir=[&](FVector V){return Metres(Basis.RotateVector(V))*100.;};
        const auto Yaw=Car.Drive.Yaw;
        PosadkaPanels::Frame F{};
        F.Yaw=Yaw;
        F.Bank.Right=PosadkaPanels::Turn(Dir(-FVector::RightVector),Yaw);
        F.Bank.Up=PosadkaPanels::Turn(Dir(FVector::UpVector),Yaw);
        F.Bank.Forward=PosadkaPanels::Turn(Dir(FVector::ForwardVector),Yaw);
        Street Level;
        Level.Map=&Map;
        Level.Case=Case;
        FVector Position=Start;
        for (int Frame=0;Frame<EndTick*Hz/120;++Frame) for (int I=0;I<120/Hz;++I)
        {
            const int Tick=++Level.Tick;
            double Slide=Case=="slow" ? .8:Case=="fast" ? 3.:0.;
            if (Case=="back") Slide=-.8;
            const double Retreat=Case=="away" ? 22. : 0.;
            const FVector V=Along*(Slide*Side)+Map.Face*Retreat;
            Position=Start+V*(100.*Tick/120.);
            if (Case=="jump" && Tick>=2) Position+=Along*240.;
            F.X=.01*Position.X;F.Y=.01*Position.Y;F.Z=.01*Position.Z;
            F.Vx=V.X;F.Vy=V.Y;F.Vz=V.Z;
            const int Prior=Level.Calls;
            Body.Shell().Step(PosadkaDrive::StepTime);
            const auto T0=std::chrono::steady_clock::now();
            Body.Panels().Step(PosadkaDrive::StepTime,Body.Shell(),F,&Level);
            R.StepUs+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-T0).count();
            R.Peak=std::max(R.Peak,Level.Calls-Prior);
        }
        if (Car.ImpactAudio.Hits!=1 || R.Peak>6) throw std::runtime_error("duplicate hit or unbounded queries");
        R.Hits=Level.Hits;R.Queries=Level.Calls;
        R.Mask=Body.Panels().Broken(0);R.Deg=Pitch(Body);
        R.Frame=Body.Shell().Positions();
        R.Tyres=Car.Drive.Tyres.Mask;
        std::copy_n(&Car.Drive.Tyres.Air[0],4,R.Air.begin());
        PosadkaDamage::Field Sheet;
        if (!Body.Refresh() || !Body.Panels().BuildLive(0,Body.Grid,Sheet)) throw std::runtime_error("live hood");
        const auto Pose=Body.Panels().Get(0,F);
        for (auto V:Mesh)
        {
            const auto D=Sheet.At({100.*V.Z,-100.*V.X,100.*V.Y});
            const auto Q=Position+Basis.RotateVector(Cm(Pose.Origin+Pose.Apply(V+Vec{-D.Y,D.Z,D.X}*.01)))-Map.Point;
            const double T=FVector::DotProduct(Q,Along);
            const double Z=Map.Origin+FVector::DotProduct(Q,Map.Up);
            if (std::abs(T)>Map.HalfSpan || std::abs(T-Map.Post)>Map.PostHalf ||
                Z<Map.High || Z>Map.PostTop) continue;
            const double Gap=10.*FVector::DotProduct(Q,Map.Face);
            R.Gap=std::min(R.Gap,Gap);
            R.Inside+=Gap<0.;
        }
        if (!ExportPath.empty())
        {
            const auto Dest=ExportPath/std::to_string(24+EndTick);
            if (SheetOnly)
            {
                fs::create_directories(Dest);
                if (fs::equivalent(Src,Dest)) throw std::runtime_error("separate output required");
                ImpactMesh::Mesh(Src/"torp_1.p35",Dest/"torp_1.p35",&Sheet,Body.Panels().Get(0,{}));
            }
            else Export(Body,Src,Dest);
        }
        R.Texels=std::move(Sheet.Texels);
        Body.Panels().Reset();
        if (Body.Panels().RaisedHood() || Body.Panels().LiveRevision(0)) throw std::runtime_error("repair");
    });
    return R;
}

double Compare(const Readout& Base,const Readout& R)
{
    if (Base.Frame.size()!=R.Frame.size() || R.Tyres!=Base.Tyres || R.Air!=Base.Air ||
        R.Mask!=Base.Mask || R.Deg!=Base.Deg) throw std::runtime_error("second impulse or changed mounts");
    for (std::size_t I=0;I<R.Frame.size();++I)
        if ((R.Frame[I]-Base.Frame[I]).Squared()!=0.) throw std::runtime_error("frame");
    double Max=0.;
    for (int J=0;J<PosadkaDamage::Field::Band;++J)
        Max=std::max(Max,(R.Texels.at(J).Vector()-Base.Texels.at(J).Vector()).Length());
    return 10.*Max;
}

// Replay a fresh impact up to each sample. Refresh, BuildLive and Reset
// stay at the end, so a measurement cannot affect subsequent motion.
int Timeline(const fs::path& Src,const fs::path& Out)
{
    const auto Mesh=DebrisFixture::Mesh(Src/"torp_1.p35");
    Surface Road;
    Road.Samples=PosadkaPanels::SampleSkin(Mesh);
    const Ridge Post{89.,37.5,4.};
    std::cout<<"angle_deg,post_cm,width_cm,case,side,tilt,hz,tick,time_ms,queries,hits,inside,gap_mm,pitch,mask\n"
             <<std::setprecision(10);
    for (int Side:{1,-1}) for (std::string_view Mode:{"still","slow","back","fast"})
    for (int Tick=1;Tick<=12;++Tick)
    {
        Readout Ref;
        for (int Hz:{120,60,30})
        {
            if ((Tick*Hz)%120) continue;
            const auto Where=Hz==120 && !Out.empty() ?
                Out/(std::string(Mode)+"-"+std::to_string(Side)):fs::path{};
            const auto R=Drive(Road,Mesh,Src,Side,0,Post,Mode,Hz,Where,Tick,true);
            if (Hz==120) Ref=R;
            else if (Compare(Ref,R)!=0. || R.Queries!=Ref.Queries || R.Hits!=Ref.Hits ||
                     R.Gap!=Ref.Gap || R.Inside!=Ref.Inside) throw std::runtime_error("timeline mismatch");
            std::cout<<Post.Degrees<<','<<-Post.Offset*Side<<','<<Post.Width<<','<<Mode<<','<<Side
                     <<",0,"<<Hz<<','<<Tick<<','<<1000.*Tick/120.<<','<<R.Queries<<','<<R.Hits<<','
                     <<R.Inside<<',';
            if (R.Gap<1.e5) std::cout<<R.Gap;
            std::cout<<','<<R.Deg<<','<<R.Mask<<std::endl;
        }
    }
    return 0;
}

int Check(int argc,char** argv)
{
    const fs::path Src=argv[1],Out=argc>4 ? argv[4]:"";
    if (std::string_view(argv[2])=="timeline") return Timeline(Src,Out);
    const bool Original=std::string_view(argv[2])=="baseline";
    const auto Mesh=DebrisFixture::Mesh(Src/"torp_1.p35");
    Surface Road;
    Road.Samples=PosadkaPanels::SampleSkin(Mesh);
    std::cout<<"angle_deg,post_cm,width_cm,case,side,tilt,hz,queries,hits,most_in_step,inside,gap_mm,pitch_36,mask_36,fold_mm,step_us\n"
             <<std::setprecision(10);
    int Fail=0;
    for (const Ridge Post:{Ridge{89.,37.5,4.},Ridge{86.,30.,4.},Ridge{88.,51.,4.}})
    for (int Side:{1,-1}) for (int Tilt:{0,1,-1})
    {
        Readout Control;
        for (std::string_view C:{"clear","still","slow","back","fast","wrong","other","reverse","remove","away","flat","jump"})
        {
            if ((Tilt || Post.Degrees!=89.) && C!="still" && C!="slow" && C!="clear" && C!="fast") continue;
            Readout Reference;
            for (int Hz:{120,60,30})
            {
                // Sweep all banks at solver rate. Replay the level car at all render rates.
                if (Hz!=120 && (Tilt || Post.Degrees!=89.)) continue;
                const auto Where=Post.Degrees==89. && Side==1 && Tilt==0 && !Out.empty() &&
                    Hz==120 && C=="still" ? Out:fs::path{};
                const auto R=Drive(Road,Mesh,Src,Side,Tilt,Post,C,Hz,Where);
                if (C=="clear" && Hz==120) Control=R;
                if (Hz==120) Reference=R;
                else if (Compare(Reference,R)!=0. || R.Queries!=Reference.Queries || R.Gap!=Reference.Gap ||
                         R.Inside!=Reference.Inside) throw std::runtime_error("frame rate");
                const double Fold=Compare(Control,R);
                const bool Stay=C=="still" || C=="slow" || C=="fast" || C=="back";
                if (Original || (!Stay && C!="remove" && C!="jump"))
                {
                    if (Fold!=0. || (Original && R.Queries)) throw std::runtime_error("phantom fold");
                }
                else
                {
                    if (Fold<=0. || Fold>220.001) throw std::runtime_error("unbounded or missing fold");
                    if (Stay && R.Inside) ++Fail;
                }
                std::cout<<Post.Degrees<<','<<-Post.Offset*Side<<','<<Post.Width<<','<<C<<','<<Side<<','<<Tilt<<','<<Hz<<','
                         <<R.Queries<<','<<R.Hits<<','<<R.Peak<<','<<R.Inside<<',';
                if (R.Gap<1.e5) std::cout<<R.Gap;
                std::cout<<','<<R.Deg<<','<<R.Mask<<','<<Fold<<','<<R.StepUs/12.<<std::endl;
            }
        }
    }
    if (Fail) throw std::runtime_error("contact depth");
    return 0;
}
}
