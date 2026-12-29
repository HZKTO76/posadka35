// C++20. KasperLidSweep Before.rig After.rig report.csv [trace.csv]
// Check the actual float streams supplied to UE, including the reflected axes.
#include "../Source/Posadka35/PosadkaKasperBlink.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaRig;

void Check(bool Ok,const char* Message)
{
    if(!Ok) throw std::runtime_error(Message);
}

Model Read(const char* Path)
{
    std::ifstream Stream(Path,std::ios::binary);
    Check(Stream.good(),"Cannot open P35H");
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Stream),{}};
    Model M;
    Check(M.Load(Bytes.data(),Bytes.size()),"Invalid P35H");
    return M;
}

bool Same(Vec A,Vec B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z;
}

Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}

std::vector<Vec> Displacements(const Section& S)
{
    std::vector<Vec> Values(S.Rest.size());
    for(const auto& Key:S.Blink) Values[Key.Id]=Key.P;
    return Values;
}

// Map by triangle corner, never by position. Opposite rims can coincide.
std::vector<int32_t> Sources(const Section& Old,const Section& New)
{
    Check(New.Rest.size()==Old.Rest.size()+4 && New.Index.size()==Old.Index.size(),
          "Expected four additional shading vertices and identical face count");
    std::vector<int32_t> Map(New.Rest.size(),-1);
    for(size_t I=0;I<Old.Index.size();++I)
    {
        auto& Id=Map[New.Index[I]];
        Check(Id==-1 || Id==Old.Index[I],"Inconsistent face split");
        Id=Old.Index[I];
    }
    const auto OldDelta=Displacements(Old),NewDelta=Displacements(New);
    for(size_t I=0;I<Map.size();++I)
    {
        Check(Map[I]>=0 && (I>=Old.Rest.size() || size_t(Map[I])==I),"Missing or reordered face vertex");
        const auto& A=Old.Rest[Map[I]];
        const auto& B=New.Rest[I];
        Check(Same(A.P,B.P) && Same(OldDelta[Map[I]],NewDelta[I]) &&
              A.Sign==B.Sign && A.U==B.U && A.V==B.V &&
              !std::memcmp(A.Color,B.Color,4) && !std::memcmp(A.Joint,B.Joint,4) &&
              !std::memcmp(A.Weight,B.Weight,4),"Face split changed position, UV, handedness, colour or skin");
    }
    return Map;
}

struct Metrics
{
    int Frames=0,Poses=0;
    float Projection=1,DotT=1,DotB=1,DotN=1,Corner=1;
    size_t Bad=0,Peak=0,Total=0;

    void Write(std::ostream& Out,const std::string& Mode,const char* Version) const
    {
        Out<<Mode<<','<<Version<<','<<Frames<<','<<Poses<<','<<Projection<<','<<DotT<<','
           <<DotB<<','<<DotN<<','<<Corner<<','<<Peak<<','<<Total<<'\n';
    }
};

struct Frame { Vec P,N,T,B; };

void Sample(const Section& S,float Closed,std::vector<Frame>& Pose,Metrics& Stats)
{
    Pose.resize(S.Rest.size());
    Skin(S,nullptr,Closed,[&](size_t I,Vec P,Vec N,Vec T)
    {
        const auto& V=S.Rest[I];
        // PosadkaRigStreams flips tangent Y when Sign is positive.
        const Vec B=Cross(N,T)*(-V.Sign);
        Check(P.Valid(250) && std::abs(N.Size2()-1)<.0001f && std::abs(T.Size2()-1)<.0001f &&
              std::abs(B.Size2()-1)<.0001f && std::abs(N.Dot(T))<.0001f &&
              std::abs(N.Dot(B))<.0001f && std::abs(T.Dot(B))<.0001f,"Invalid N/T/B frame");
        const Vec Rest=V.T.UE();
        const Vec Projected=Rest+N*(-Rest.Dot(N));
        Check(Projected.Unit().Dot(T)>.9999f,"Rest tangent lost during projection");
        Stats.Projection=std::min(Stats.Projection,std::sqrt(Projected.Size2()));
        if(Stats.Poses)
        {
            Stats.DotT=std::min(Stats.DotT,Pose[I].T.Dot(T));
            Stats.DotB=std::min(Stats.DotB,Pose[I].B.Dot(B));
            Stats.DotN=std::min(Stats.DotN,Pose[I].N.Dot(N));
        }
        Pose[I]={P,N,T,B};
    });
}

struct Sweep
{
    std::vector<Frame> Head,Fringe;
    Metrics Stats;
    float Turn=1,Length=1;

    void Step(const Model& M,float Closed,bool Changed)
    {
        // Match APosadkaKasper::Tick. Count repeated samples in the CSV
        // even when the renderer holds a static mesh for successive ticks.
        if(Changed)
        {
            Metrics Current;
            Current.Poses=Stats.Poses;
            Sample(M.Parts[Face],Closed,Head,Current);
            Sample(M.Parts[Lashes],Closed,Fringe,Current);
            Turn=Current.DotT;
            Length=Current.Projection;
            Stats.Projection=std::min(Stats.Projection,Current.Projection);
            Stats.DotT=std::min(Stats.DotT,Current.DotT);
            Stats.DotB=std::min(Stats.DotB,Current.DotB);
            Stats.DotN=std::min(Stats.DotN,Current.DotN);
            ++Stats.Poses;
            Stats.Bad=0;
            const auto& Indices=M.Parts[Face].Index;
            for(size_t I=0;I<Indices.size();I+=3)
            {
                const auto& A=Head[Indices[I]];
                const auto& B=Head[Indices[I+1]];
                const auto& C=Head[Indices[I+2]];
                // UE coordinates reverse winding compared with the baked P35H.
                const Vec Normal=Cross(C.P+A.P*(-1),B.P+A.P*(-1)).Unit();
                Check(Normal.Size2()>.9999f,"Collapsed face triangle");
                for(Vec N:{A.N,B.N,C.N})
                {
                    const float Dot=Normal.Dot(N);
                    Stats.Corner=std::min(Stats.Corner,Dot);
                    Stats.Bad+=Dot<=0;
                }
            }
        }
        ++Stats.Frames;
        Stats.Peak=std::max(Stats.Peak,Stats.Bad);
        Stats.Total+=Stats.Bad;
    }
};

bool Compare(const Model& Before,const Model& After,const std::vector<int32_t>& Map,
             int Fps,std::ostream& Out,std::ostream* Trace)
{
    Sweep A,B;
    const int Frames=Fps ? Fps*157/10 : 257;
    float Seconds=0,Previous=-1;
    int Events=0;
    for(int I=0;I<Frames;++I)
    {
        const float Closed=Fps ? PosadkaKasper::Blink(Seconds) : float(I)/256.f;
        if(Closed==1 && Previous!=1) ++Events;
        const bool Changed=Closed!=Previous;
        A.Step(Before,Closed,Changed);
        B.Step(After,Closed,Changed);
        if(Changed)
        {
            for(size_t J=0;J<Map.size();++J)
                Check(Same(A.Head[Map[J]].P,B.Head[J].P),"Face motion changed at a triangle corner");
            for(size_t J=0;J<A.Fringe.size();++J)
                Check(Same(A.Fringe[J].P,B.Fringe[J].P),"Eyelash motion changed");
        }
        if(Trace && !Fps)
            *Trace<<Closed<<','<<A.Stats.Bad<<','<<B.Stats.Bad<<','<<A.Turn<<','<<B.Turn
                  <<','<<A.Length<<','<<B.Length<<'\n';
        Previous=Closed;
        if(Fps) Seconds+=1.f/Fps;
    }
    const std::string Mode=Fps ? "fps"+std::to_string(Fps) : "uniform257";
    A.Stats.Write(Out,Mode,"before");
    B.Stats.Write(Out,Mode,"after");
    // Coarse ticks can skip much of the arc. At game rates compare the
    // worst turn with the old rig at the same timestamps.
    const auto& S=B.Stats;
    const bool Stable=Fps ? S.DotT>=A.Stats.DotT-.0001f && S.DotB>=A.Stats.DotB-.0001f &&
                            S.DotN>=A.Stats.DotN-.0001f :
                            S.DotT>.99f && S.DotB>.99f && S.DotN>.99f;
    return Events==(Fps ? 4 : 1) && S.Total==0 && S.Projection>=.2599f && Stable;
}
}

int main(int Argc,char** Argv)
try
{
    if(Argc!=4 && Argc!=5)
    {
        std::cerr<<"Usage: KasperLidSweep Before.rig After.rig report.csv [trace.csv]\n";
        return 2;
    }
    const auto Before=Read(Argv[1]),After=Read(Argv[2]);
    const auto Map=Sources(Before.Parts[Face],After.Parts[Face]);
    Check(Before.Parts[Lashes].Rest.size()==After.Parts[Lashes].Rest.size() &&
          Before.Parts[Lashes].Index==After.Parts[Lashes].Index,"Eyelash topology changed");
    std::ofstream Out(Argv[3]);
    Check(Out.good(),"Cannot open CSV");
    Out<<std::setprecision(9)
       <<"mode,version,frames,poses,min_projection,min_dot_t,min_dot_b,min_dot_n,"
         "min_corner_dot,max_bad_corners,bad_corner_samples\n";
    std::ofstream Trace;
    if(Argc==5)
    {
        Trace.open(Argv[4]);
        Check(Trace.good(),"Cannot open trace");
        Trace<<std::setprecision(9)
             <<"closed,bad_before,bad_after,dot_t_before,dot_t_after,projection_before,projection_after\n";
    }
    bool Ok=true;
    for(int Fps:{0,30,60,120})
        if(!Compare(Before,After,Map,Fps,Out,Argc==5 ? &Trace : nullptr)) Ok=false;
    if(Argc==5)
    {
        Trace.close();
        Check(Trace.good(),"Cannot write trace");
    }
    Out.close();
    Check(Out.good(),"Cannot write CSV");
    Check(Ok,"Blink events, tangent stability or corner orientation regressed. See CSV");
    std::cout<<"KasperLidSweep OK (257 poses, 30/60/120 fps)\n";
}
catch(const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
