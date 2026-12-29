// Из unreal/ — c++ -std=c++20 -O3 Tests/CordCut.cpp -o Saved/Cord/CordCut
// Saved/Cord/CordCut Saved/Cord/sources/mesh Saved/Cord/cut 0 1 [stock_samara_tyre_r [--heel|--before-heel]] [--second angle amount] > Saved/Cord/cut.csv
// Сетка в локальных см до WPO, углы в радианах. На входе выход CordSource.
#include "../Source/Posadka35/PosadkaTyreHeel.h"
#include "../Source/Posadka35/PosadkaCasingMesh.h"
#include "../Source/Posadka35/PosadkaTyreDamage.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include "../Source/PosadkaBake/Private/P35FactoryRim.h"
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
namespace Cut=PosadkaTyres::Cut;
using namespace PosadkaBake;
using PosadkaDamage::Point;
using Bytes=std::vector<std::uint8_t>;

Bytes Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    return {std::istreambuf_iterator<char>(In),{}};
}

void Save(const fs::path& File,const std::vector<FSection>& Parts)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit|std::ios::failbit);
    const auto Write=[&](const void* P,std::size_t N){Out.write(static_cast<const char*>(P),std::streamsize(N));};
    Write("P35M",4);
    const std::uint32_t Header[]={1,std::uint32_t(Parts.size())};
    Write(Header,sizeof(Header));
    for (const auto& S:Parts)
    {
        const std::uint32_t Row[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Row,sizeof(Row));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(std::uint32_t));
    }
}

Cut::Vertex Decode(FVertex A)
{
    Cut::Vertex V;
    V.P={A.Position[0],A.Position[1],A.Position[2]};
    V.N={A.Normal[0],A.Normal[1],A.Normal[2]};
    // В P35M нет тангента. Для стенда ортогонализуем касательную
    // к окружности. В UE базис берётся из буфера LOD0.
    const Point T{-V.P.Z,0.,V.P.X};
    V.T=V.N.Cross(T.Cross(V.N));
    if (V.T.Length()<1.e-8) V.T=V.N.Cross({0.,1.,0.});
    if (V.T.Length()>0.) V.T=V.T*(1./V.T.Length());
    V.U=A.UV[0]; V.V=A.UV[1];
    std::copy_n(A.Color,4,V.Color.begin());
    return V;
}

FVertex Encode(const Cut::Vertex& V)
{
    return {{float(V.P.X),float(V.P.Y),float(V.P.Z)},{float(V.N.X),float(V.N.Y),float(V.N.Z)},
            {float(V.U),float(V.V)},{V.Color[0],V.Color[1],V.Color[2],V.Color[3]}};
}

bool Unchanged(const Cut::Mesh& M,const FSection& S)
{
    if (M.Nodes.size()!=S.NumVertices || M.Indices.size()!=S.NumIndices ||
        std::memcmp(M.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t))) return false;
    for (unsigned K=0;K<S.NumVertices;++K)
    {
        const auto A=Decode(S.Vertex(K));
        const auto& B=M.Nodes[K];
        if ((A.P-B.P).Length()!=0. || (A.N-B.N).Length()!=0. || (A.T-B.T).Length()!=0. ||
            A.U!=B.U || A.V!=B.V || A.Sign!=B.Sign || A.Color!=B.Color) return false;
    }
    return true;
}

struct Report
{
    unsigned Before=0,After=0,Lip=0,Cord=0,Mixed=0,Tiny=0,Flipped=0,Perpendicular=0,Zero=0;
    double CPU=0.;
    // Проверяем уже записанный float32, в том числе очень узкие края
    // клиппинга, где округление может склеить две разные вершины.
    void Measure(const FSection& S)
    {
        for (unsigned K=0;K<S.NumIndices;K+=3)
        {
            const auto A=Decode(S.Vertex(S.IndexAt(K)));
            const auto B=Decode(S.Vertex(S.IndexAt(K+1)));
            const auto C=Decode(S.Vertex(S.IndexAt(K+2)));
            const auto Tag=A.Color[3];
            if (Tag!=B.Color[3] || Tag!=C.Color[3]) ++Mixed;
            else if (Tag==251) ++Lip;
            else if (Tag==250) ++Cord;
            const auto N=(C.P-A.P).Cross(B.P-A.P);
            const auto Direction=A.N+B.N+C.N;
            const double Area=N.Length();
            const double Length=Direction.Length()*Area;
            if (!Length) ++Zero;
            else
            {
                const double Cosine=N.Dot(Direction)/Length;
                Flipped+=Cosine<-.001;
                Perpendicular+=std::abs(Cosine)<=.001;
            }
            Tiny+=Area<1.e-9;
        }
    }
};

bool Process(const fs::path& Path,const fs::path& Folder,const PosadkaTyres::Casing& Cord,bool Support,bool Heel)
{
    const double Angle=Cord.Angle,Amount=Cord.Tear;
    const auto Name=Path.stem().string();
    const auto Check=[&](bool Ok,const char* Why)
    {
        if (!Ok) throw std::runtime_error(Name+" / "+Why);
    };
    const Bytes Source=Read(Path);
    std::vector<FSection> Parts;
    Check(!Parse(Source,Parts),"invalid input");
    const auto Original=Parts;
    const bool Mod=Name.starts_with("mod_tyre_");
    const bool Trail=Name=="stock_niva_trail_tyre_r" || Name=="stock_niva_trail_tyre_l";
    const int Side=Name.ends_with("r") ? 1 : -1;
    const unsigned Slot=Name.find("_wheel_")!=Name.npos && !Name.starts_with("saray_") ? 1 : 0;
    const auto& Tyre=Parts.at(Slot);
    const bool Stamped=Tyre.Material==1;
    Check(Stamped || Tyre.Material==13 || Tyre.Material==47 || Tyre.Material==48,"not a rubber slot");
    double Inner=100.;
    for (unsigned K=0;K<Tyre.NumVertices;++K) Inner=std::min(Inner,FactoryRim::Radius(Tyre.Vertex(K)));
    const double Profile=std::round((Inner+(Mod ? .39 : .2))*100.)*.01;
    PosadkaTyres::Damage Mounted;
    Mounted.SetRim(0,PosadkaFactory::Diameter(true));
    const double Flange=Support ? Mounted.Flange(Side>0 ? 1 : 0) : Profile;
    Check(std::abs(Flange-Profile)<1.e-6,"incorrect fitted rim");
    const bool Ink=Mod && Parts.size()==2;
    if (Ink) Check(Parts[1].Material>=49 && Parts[1].Material<=56,"not a print slot");
    Report Stats;
    FRefinedSection Edited[2];
    const auto Apply=[&](unsigned Index,bool Print)
    {
        auto& S=Parts[Index];
        Cut::Mesh M;
        M.Nodes.reserve(S.NumVertices+Cut::CasingReserve(Cord)); // тот же запас, что в ReadSection
        for (unsigned K=0;K<S.NumVertices;++K) M.Nodes.push_back(Decode(S.Vertex(K)));
        M.Indices.resize(S.NumIndices);
        std::memcpy(M.Indices.data(),S.Indices,sizeof(std::uint32_t)*S.NumIndices);
        Stats.Before+=S.NumIndices/3;
        Check(!Cut::Open(M,Side,Flange,Angle,0.,Stamped,Print,Trail,Support) && Unchanged(M,S),"zero changed geometry");
        const auto Start=std::clock();
        const bool Change=Cut::OpenCasing(M,Side,Flange,Cord,Stamped,Print,Trail,Support);
        if (!Print && Cord.SecondTear>0.) Check(Change,"failed to cut both sites");
        if (Change && Heel && !Print)
            Check(Stamped && Cut::SupportHeel(M,Side,Flange),"heel profile mismatch");
        Stats.CPU+=1.e6*double(std::clock()-Start)/CLOCKS_PER_SEC;
        if (Change && Heel && !Print)
            Check(!Cut::SupportHeel(M,Side,Flange),"heel applied twice");
        if (!Change) Check(Unchanged(M,S),"fallback changed geometry");
        else
        {
            Check(Amount>0. && !M.Nodes.empty() && !M.Indices.empty() && M.Indices.size()%3==0,"invalid cut");
            auto& Out=Edited[Index];
            Out.Vertices.reserve(M.Nodes.size());
            for (const auto& V:M.Nodes)
            {
                const auto Tag=V.Color[3];
                Check(Tag==255 || Tag==251 || Tag==250,"unexpected alpha");
                Check(std::isfinite(V.P.Length()+V.N.Length()+V.T.Length()+V.Sign+V.U+V.V),"invalid vertex");
                Out.Vertices.push_back(Encode(V));
            }
            Out.Indices=M.Indices;
            S=Out.View(S.Material);
        }
        Stats.After+=S.NumIndices/3;
        return Change;
    };
    const bool Open=Apply(Slot,false);
    const bool Printed=Ink && Apply(1,true);
    const auto File=Folder/Path.filename();
    Save(File,Parts);
    const auto Result=Read(File);
    std::vector<FSection> CheckParts;
    Check(!Parse(Result,CheckParts) && CheckParts.size()==Parts.size(),"invalid P35M export");
    for (unsigned I=0;I<Parts.size();++I)
    {
        const auto& A=Original[I];
        const auto& B=CheckParts[I];
        Check(A.Material==B.Material,"changed material");
        if (I==Slot || (I==1 && Ink)) Stats.Measure(B);
        else Check(A.NumIndices==B.NumIndices && A.NumVertices==B.NumVertices &&
                   !std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(std::uint32_t)) &&
                   !std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)),"changed metal");
    }
    if (!Open && !Printed) Check(Source==Result,"modified inactive mesh");
    Check(!Stats.Mixed && !Stats.Zero && !Stats.Tiny,"degenerate triangle or mixed tags");
    Check(!Stats.Flipped && !Stats.Perpendicular,"invalid winding or normal");
    if (Open) Check(Stats.Lip && Stats.Cord,"missing lip or reinforcement");
    std::cout<<Name<<','<<Side<<','<<Flange<<','<<Slot<<','<<(Ink ? 1 : -1)<<','<<Open<<','<<Printed
             <<','<<Stats.Before<<','<<Stats.After<<','<<Stats.Lip<<','<<Stats.Cord<<','<<Stats.Mixed
             <<','<<Stats.Tiny<<','<<Stats.Flipped<<','<<Stats.CPU<<','<<Stats.Perpendicular<<','<<Stats.Zero<<'\n';
    return Open;
}
}

int main(int Argc,char** Argv)
try
{
    PosadkaTyres::Casing Cord;
    if (Argc>=8 && std::string(Argv[Argc-3])=="--second")
    {
        Cord.SecondAngle=std::stod(Argv[Argc-2]);
        Cord.SecondTear=std::stod(Argv[Argc-1]);
        if (!std::isfinite(Cord.SecondAngle) || !(Cord.SecondTear>0. && Cord.SecondTear<=1.)) return 2;
        Argc-=3;
    }
    const bool Heel=Argc==7 && std::string(Argv[6])=="--heel";
    // Один и тот же разрез для проверки до и после SupportHeel.
    // Так замер пятки не включает смену сетки штампа при разрезе.
    const bool Support=Heel || (Argc==7 && std::string(Argv[6])=="--before-heel");
    if (Support) --Argc;
    if (Argc!=5 && Argc!=6) return 2;
    const double Angle=std::stod(Argv[3]),Amount=std::stod(Argv[4]);
    if (!std::isfinite(Angle) || !(Amount>=0. && Amount<=1.)) return 2;
    Cord.Angle=Angle;
    Cord.Tear=Amount;
    if (Cord.SecondTear>0. && (Amount==0. ||
        std::abs(std::remainder(Angle-Cord.SecondAngle,PosadkaTyres::CordImpact::Turn))+1.e-12<Cord.Separation))
        return 2;
    fs::create_directories(Argv[2]);
    if (fs::equivalent(Argv[1],Argv[2])) return 2;
    std::vector<fs::path> Paths;
    for (const auto& F:fs::directory_iterator(Argv[1]))
        if (F.path().extension()==".p35" && (Argc==5 || F.path().stem()==Argv[5])) Paths.push_back(F.path());
    std::sort(Paths.begin(),Paths.end());
    std::cout<<"name,side,flange,slot,print_slot,cut,ink_cut,tris_before,tris_after,lip,cord,mixed,tiny,flipped,cpu_us,perpendicular,zero\n";
    std::size_t Count=0;
    for (const auto& P:Paths) Count+=Process(P,Argv[2],Cord,Support,Heel);
    std::cerr<<"CordCut files="<<Paths.size()<<" cut="<<Count<<'\n';
    return Paths.size()==(Argc==5 ? 132u : 1u) && Count==(Amount>0. ? Paths.size() : 0u) && std::cout ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
