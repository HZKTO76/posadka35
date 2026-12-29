// Export a temporary P35H of the model after the same pass as FHeroData::Load.
// The original source remains intact. Tests/Hero.cpp poses both versions.
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs=std::filesystem;
using namespace PosadkaRig;
using Bytes=std::vector<uint8_t>;
static void Check(bool OK)
{
    if(!OK) throw std::runtime_error("portrait regression");
}

static Bytes Read(const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    Check(File.good());
    return {std::istreambuf_iterator<char>(File),{}};
}

static Bytes WriteModel(const Model& M)
{
    Bytes Out;
    auto Put=[&](const void* Data,size_t Size)
    {
        const auto* P=static_cast<const uint8_t*>(Data);
        if(Size) Out.insert(Out.end(),P,P+Size);
    };
    const uint32_t Header[]={2,LayerCount};
    Put("P35H",4); Put(Header,sizeof(Header)); Put(M.Centers,sizeof(M.Centers));
    for(const auto& S:M.Parts)
    {
        const uint32_t Size[]={uint32_t(S.Rest.size()),uint32_t(S.Index.size()),uint32_t(S.Blink.size())};
        Put(Size,sizeof(Size));
        Put(S.Rest.data(),S.Rest.size()*sizeof(Vertex));
        Put(S.Index.data(),S.Index.size()*sizeof(int32_t));
        Put(S.Blink.data(),S.Blink.size()*sizeof(BlinkKey));
    }
    return Out;
}

int main(int Argc,char** Argv)
{
    if(Argc<3 || Argc>5) return 2;
    const bool FaceOnly=std::string(Argv[Argc-1])=="--face";
    if(FaceOnly) --Argc;
    if(Argc!=3 && Argc!=4) return 2;
    const fs::path Source=Argv[1],Dest=Argv[2];
    Check(fs::weakly_canonical(Source)!=fs::weakly_canonical(Dest));
    const auto BytesIn=Read(Source);
    Model Base;
    Check(Base.Load(BytesIn.data(),BytesIn.size()));
    Check(WriteModel(Base)==BytesIn);
    auto Modified=Base;
    Check(PosadkaPortrait::Fit(Modified));
    if(!FaceOnly) Check(PosadkaScalp::Fit(Modified));
    const auto Output=WriteModel(Modified);
    if(!FaceOnly) Check(!PosadkaScalp::Fit(Modified) && WriteModel(Modified)==Output);
    Check(!PosadkaPortrait::Fit(Modified) && WriteModel(Modified)==Output);
    Check(Modified.Load(Output.data(),Output.size()));
    Check(WriteModel(Modified)==Output);
    auto Bad=Base;
    Bad.Parts[Eyes].Index[0]=Bad.Parts[Eyes].Index[1]=Bad.Parts[Eyes].Index[2]=3;
    Bad.Parts[Eyes].Rest.pop_back();
    auto Invalid=WriteModel(Bad);
    Check(!PosadkaPortrait::Fit(Bad) && WriteModel(Bad)==Invalid);
    Check(!std::memcmp(Base.Centers,Modified.Centers,sizeof(Base.Centers)));
    for(int L=0;L<LayerCount;++L)
    {
        const auto& A=Base.Parts[L];
        const auto& B=Modified.Parts[L];
        Check(A.Rest.size()==B.Rest.size() && A.Blink.size()==B.Blink.size());
        if(L!=Eyes) Check(A.Index==B.Index);
        unsigned Moved=0,Keys=0;
        for(size_t I=0;I<B.Rest.size();++I)
        {
            const auto& V=A.Rest[I];
            const auto& U=B.Rest[I];
            Check(!std::memcmp(V.Weight,U.Weight,4) && !std::memcmp(V.Joint,U.Joint,4));
            Check(V.Sign==U.Sign && V.U==U.U && V.V==U.V);
            if(std::memcmp(&V,&U,sizeof(V))) ++Moved;
        }
        for(size_t I=0;I<B.Blink.size();++I)
        {
            Check(A.Blink[I].Id==B.Blink[I].Id);
            if(std::memcmp(&A.Blink[I],&B.Blink[I],sizeof(BlinkKey))) ++Keys;
        }
        if(L!=Face && L!=Lashes && (L!=Hair || FaceOnly)) Check(!Moved && !Keys);
        std::cout<<"layer "<<L<<" vertices "<<B.Rest.size()<<" changed "<<Moved<<" keys "<<Keys
                 <<" faces "<<A.Index.size()/3<<" -> "<<B.Index.size()/3<<'\n';
    }
    if(Argc==3)
    {
        fs::create_directories(Dest.parent_path());
        Check(!fs::exists(Dest) || !fs::equivalent(Dest,Source));
        std::ofstream File(Dest,std::ios::binary);
        File.write(reinterpret_cast<const char*>(Output.data()),std::streamsize(Output.size()));
        File.close();
        Check(File.good());
    }
    else Check(std::string(Argv[3])=="verify");
    Check(Read(Dest)==Output);
    std::array<double,51> Times;
    using Clock=std::chrono::steady_clock;
    for(auto& T:Times)
    {
        Modified=Base;
        const auto Begin=Clock::now();
        Check(PosadkaPortrait::Fit(Modified));
        if(!FaceOnly) Check(PosadkaScalp::Fit(Modified));
        T=std::chrono::duration<double,std::milli>(Clock::now()-Begin).count();
    }
    std::sort(Times.begin(),Times.end());
    std::cout<<"bytes "<<BytesIn.size()<<" -> "<<Output.size()
             <<" one-time fit ms median "<<Times[25]<<" p95 "<<Times[48]<<std::endl;
}
