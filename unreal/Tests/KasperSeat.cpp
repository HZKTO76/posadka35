// Validate both the seated P35H pose and the all-or-nothing load failure path.
#include "../Source/Posadka35/PosadkaKasperSeat.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>

using namespace PosadkaRig;
namespace Seat=PosadkaKasper::Seat;
using Bytes=std::vector<uint8_t>;

static void Check(bool OK)
{
    if(!OK) throw std::runtime_error("Kasper sitting pose regression");
}

static Bytes Read(const char* Path)
{
    std::ifstream Source(Path,std::ios::binary);
    Check(bool(Source));
    return {std::istreambuf_iterator<char>(Source),{}};
}

static void Put(Bytes& Packet,size_t Offset,uint32_t Value)
{
    Check(Offset+4<=Packet.size());
    std::memcpy(Packet.data()+Offset,&Value,4);
}

int main(int Argc,char** Argv)
{
    if(Argc!=3) return 2;
    const auto Rig=Read(Argv[1]),Pose=Read(Argv[2]);
    Model M;
    Check(M.Load(Rig.data(),Rig.size()));
    const auto Rest=M.Parts[Body].Rest;
    const auto& Out=M.Parts[Body].Rest;
    const size_t N=Rest.size();
    Check(N && Pose.size()==20+40*N);
    int Rejected=0;
    auto Reject=[&](const uint8_t* Data,size_t Size)
    {
        Check(!Seat::Apply(M,Data,Size));
        ++Rejected;
        Check(!std::memcmp(Out.data(),Rest.data(),N*sizeof(Vertex)));
    };
    Reject(nullptr,Pose.size());
    Reject(Pose.data(),19);
    Reject(Pose.data(),Pose.size()-1);
    auto Bad=Pose;
    Bad.push_back(1);
    Reject(Bad.data(),Bad.size());
    for(size_t I:{0u,4u,8u,12u,16u,20u})
    {
        Bad=Pose;
        Bad[I]^=1;
        Reject(Bad.data(),Bad.size());
    }
    // Recompute the integrity check after damaging the very last frame.
    // A streaming writer that mutates early vertices would fail this test.
    static_assert(sizeof(float)==4);
    for(size_t I:{0u,12u,24u,36u})
    {
        Bad=Pose;
        const float Invalid=std::numeric_limits<float>::quiet_NaN();
        std::memcpy(Bad.data()+Bad.size()-40+I,&Invalid,4);
        Put(Bad,16,Seat::Checksum(Bad.data()+20,Bad.size()-20));
        Reject(Bad.data(),Bad.size());
    }
    std::swap(M.Parts[Body].Index[0],M.Parts[Body].Index[1]);
    Reject(Pose.data(),Pose.size());
    std::swap(M.Parts[Body].Index[0],M.Parts[Body].Index[1]);
    Check(Seat::Apply(M,Pose.data(),Pose.size()));
    const auto Posed=Out;
    Check(!Seat::Apply(M,Pose.data(),Pose.size()));
    Check(!std::memcmp(Out.data(),Posed.data(),N*sizeof(Vertex)));
    size_t Moved=0;
    float Sole=3.f;
    for(size_t I=0;I<N;++I)
    {
        const auto& V=Out[I];
        Check(V.U==Rest[I].U && V.V==Rest[I].V);
        Check(!std::memcmp(V.Color,Rest[I].Color,4));
        Check(!std::memcmp(V.Joint,Rest[I].Joint,4));
        Check(!std::memcmp(V.Weight,Rest[I].Weight,4));
        if((V.P+Rest[I].P*(-1.f)).Size2()>1.e-12f) ++Moved;
        if(V.Color[0]==102) Sole=std::min(Sole,V.P.Y);
    }
    Check(Moved>N/2 && Moved<N && std::abs(Sole-.266f)<.00001f);
    // The six non-body layers, including both blink endpoints and every
    // eye and eyelash pose, must remain exactly as they were on the base rig.
    Model Base;
    Check(Base.Load(Rig.data(),Rig.size()));
    for(int Step=0;Step<=8;++Step)
    {
        float A[27*12]{},B[27*12]{};
        M.Gaze(A,.91f*Step,2,true);
        Base.Gaze(B,.91f*Step,2,true);
        for(int L=Face;L<LayerCount;++L)
        {
            std::vector<Vec> Before;
            Skin(Base.Parts[L],L==Eyes?B:nullptr,float(Step)/8.f,[&](size_t,Vec P,Vec Normal,Vec T)
            {
                Before.insert(Before.end(),{P,Normal,T});
            });
            Skin(M.Parts[L],L==Eyes?A:nullptr,float(Step)/8.f,[&](size_t I,Vec P,Vec Normal,Vec T)
            {
                const Vec After[]={P,Normal,T};
                Check(3*I+3<=Before.size() && !std::memcmp(After,&Before[I*3],sizeof(After)));
            });
        }
    }
    std::cout<<"Invalid poses rejected: "<<Rejected<<", second application rejected, "
             <<Moved<<"/"<<N<<" displaced vertices, sole Y "<<1000.f*Sole<<" mm, 9 facial poses identical\n";
}
