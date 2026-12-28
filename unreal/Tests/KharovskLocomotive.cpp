// C++20. Из unreal/ — KharovskLocomotive [каталог P35M] [выход для Preview].
#include "P35KharovskLocomotive.h"
#include "P35StreetLamps.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
namespace Train=PosadkaBake::KharovskLocomotive;
using namespace PosadkaBake;
using Mesh=std::vector<FSection>;
using File=std::vector<uint8_t>;

void Check(bool Valid,std::string_view Message)
{
    if (!Valid) throw std::runtime_error(std::string(Message));
}

File Load(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    File Bytes(std::istreambuf_iterator<char>(In),{});
    Mesh Parts;
    Check(!Parse(Bytes,Parts),Path.string());
    return Bytes;
}

void Save(const fs::path& Path,const Mesh& Parts)
{
    fs::create_directories(Path.parent_path());
    std::ofstream Out(Path,std::ios::binary);
    const auto Write=[&](const void* P,size_t N){ Out.write(static_cast<const char*>(P),std::streamsize(N)); };
    const uint32_t Header[]={1,uint32_t(Parts.size())};
    Write("P35M",4);
    Write(Header,sizeof(Header));
    for (const auto& S:Parts)
    {
        const uint32_t Row[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Row,sizeof(Row));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(uint32_t));
    }
    Out.close();
    Check(Out.good(),"write");
    Load(Path);
}

struct Point
{
    double U,V;
    static Point Frame(const float* P,bool Old,bool Normal=false)
    {
        // Координаты вдоль и поперёк длинной стороны, независимо от номеров граней.
        const double X=P[0]-(Normal ? 0. : Old ? 8400. : 7630.);
        const double Y=P[1]-(Normal ? 0. : Old ? 6100. : 7240.);
        const double U=Old ? -.04997916927067833 : -std::sin(3.131);
        const double V=Old ? .9987502603949663 : -std::cos(3.131);
        return {X*U+Y*V,Y*U-X*V};
    }
};

// Пересечение вертикали с фактическим треугольником грунта.
double Ground(const FSection& S,uint32_t T,double X,double Y)
{
    const auto V=[&](uint32_t K){return S.Vertex(S.IndexAt(3*T+K));};
    const auto A=V(0),B=V(1),C=V(2);
    const auto W=[&](FVertex P,FVertex Q)
    {
        return (P.Position[0]-X)*(Q.Position[1]-Y)-(P.Position[1]-Y)*(Q.Position[0]-X);
    };
    const double U=W(B,C),V0=W(C,A),L=W(A,B);
    Check(S.Material==78 && U*V0>0 && V0*L>0,"ground sample");
    return (U*A.Position[2]+V0*B.Position[2]+L*C.Position[2])/(U+V0+L);
}

struct Counts
{
    unsigned Remove=0,Move=0,Kept=0,Old=0,New=0;
    double MaxCm=0.,MaxNormal=0.;
};

Counts Compare(const Mesh& Before,const Mesh& After,bool Solid)
{
    Check(Before.size()==After.size(),"sections");
    const double Dz=Solid ? Ground(Before[2],4082,7630.,7240.)-Ground(Before[2],4148,8400.,6100.) : 0.;
    Counts N;
    for (size_t K=0;K<Before.size();++K)
    {
        const FSection& X=Before[K];
        const FSection& Y=After[K];
        Check(X.Material==Y.Material,"material changed");
        N.Old+=X.NumVertices;
        N.New+=Y.NumVertices;
        std::vector<bool> Used(Y.NumVertices);
        uint32_t J=0;
        for (uint32_t I=0;I<X.NumIndices;I+=3)
        {
            bool House=true,Vehicle=true;
            for (uint32_t C=0;C<3;++C)
            {
                const auto A=X.Vertex(X.IndexAt(I+C));
                const auto H=Point::Frame(A.Position,false);
                const auto L=Point::Frame(A.Position,true);
                House&=H.U>=-711. && H.U<=526. && std::abs(H.V)<163. && A.Position[2]>55. && A.Position[2]<676.;
                Vehicle&=std::abs(L.U)<601. && std::abs(L.V)<161. && A.Position[2]>68. && A.Position[2]<479.;
            }
            if (House) { ++N.Remove; continue; }
            if (Vehicle) ++N.Move; else ++N.Kept;
            for (uint32_t C=0;C<3;++C)
            {
                Check(J<Y.NumIndices,"missing triangle");
                const auto A=X.Vertex(X.IndexAt(I+C));
                const uint32_t Index=Y.IndexAt(J++);
                Used.at(Index)=true;
                const auto B=Y.Vertex(Index);
                if (!Vehicle)
                {
                    Check(!std::memcmp(&A,&B,sizeof(A)),"unrelated surface or lamp changed");
                    continue;
                }
                Check(!std::memcmp(A.UV,B.UV,sizeof(A.UV)) && !std::memcmp(A.Color,B.Color,sizeof(A.Color)),
                      "UV or color changed");
                const auto P=Point::Frame(A.Position,true),Q=Point::Frame(B.Position,false);
                const auto M=Point::Frame(A.Normal,true,true),R=Point::Frame(B.Normal,false,true);
                N.MaxCm=std::max(N.MaxCm,std::hypot(P.U-Q.U,P.V-Q.V,double(A.Position[2])+Dz-B.Position[2]));
                N.MaxNormal=std::max(N.MaxNormal,std::hypot(M.U-R.U,M.V-R.V,double(A.Normal[2])-B.Normal[2]));
            }
        }
        Check(J==Y.NumIndices,"extra triangles");
        Check(std::all_of(Used.begin(),Used.end(),[](bool T){return T;}),"unused vertex");
    }
    Check(N.Remove==(Solid ? 148u : 864u) && N.Move==(Solid ? 1592u : 0u),"geometric partition");
    Check(N.Old-N.New==(Solid ? 298u : 1030u),"vertex count");
    Check(N.MaxCm<.001 && N.MaxNormal<1e-6,"non-rigid transform");
    return N;
}

void Run(std::string_view Name,const fs::path& Root,const fs::path& Out)
{
    const bool City=Name=="city_18";
    const auto Other=Train::Partner(Name);
    Check(Other==(City ? "detail_18" : "city_18"),"partner");
    const auto Filename=std::string(Name)+".p35";
    const auto A=Load(Root/Filename),B=Load(Root/(std::string(Other)+".p35"));
    Mesh Before,After;
    Check(!Parse(A,Before),"before");
    Train::Storage Storage;
    const auto Reject=[&](std::string_view Key,const File& X,const File& Y)
    {
        Check(!Train::Prepare(Key,X,Y,After,Storage),"unknown input");
        Check(After.empty() && Storage.empty(),"partial edit");
    };
    Reject("city_180",A,B);
    Reject("detail_1",A,B);
    Reject(Name,B,A);
    Reject(Name,{},B);
    Reject(Name,A,{});
    auto Changed=A;
    Changed.at(48)^=1;
    Reject(Name,Changed,B);
    Changed=B;
    Changed.back()^=1;
    Reject(Name,A,Changed);
    Check(Train::Locate(Name,A,B,After,Storage),"prepare");
    Compare(Before,After,City);
    const StreetLamps::Layout Left(Name,Before),Right(Name,After);
    Check(Left.Lamps.size()==Right.Lamps.size(),"lamp count");
    Train::Storage Old(Before.size()),New(After.size());
    for (size_t K=0;K<Before.size();++K)
    {
        Before[K]=Left.Prepare(Name,Before[K],Old[K].V,Old[K].I);
        After[K]=Right.Prepare(Name,After[K],New[K].V,New[K].I);
    }
    const auto N=Compare(Before,After,City);
    for (auto Preview:{"Before","After"})
    {
        const auto Dest=Out/Preview/Filename;
        Check(fs::weakly_canonical(Root/Filename)!=fs::weakly_canonical(Dest),"input path collision");
        Save(Dest,Preview==std::string_view("Before") ? Before : After);
    }
    Mesh Final;
    Train::Storage Active;
    Check(Train::Prepare(Name,A,B,Final,Active) && Final.size()==After.size(),"final assembly");
    const StreetLamps::Layout Layout(Name,Final);
    Check(Layout.Lamps.size()==Left.Lamps.size(),"lamp count after assembly");
    Train::Storage Lit(Final.size());
    for (size_t K=0;K<Final.size();++K)
    {
        Final[K]=Layout.Prepare(Name,Final[K],Lit[K].V,Lit[K].I);
        const auto& P=Final[K];
        const auto& Q=After[K];
        Check(P.Material==Q.Material,"material");
        if (City && (K==6 || K==10 || K==14))
        {
            std::vector<bool> Used(P.NumVertices);
            for (uint32_t J=0;J<P.NumIndices;++J) Used.at(P.IndexAt(J))=true;
            Check(std::all_of(Used.begin(),Used.end(),[](bool Hit){return Hit;}),"unused vertices");
            std::cout<<"MI "<<P.Material<<" vertices "<<P.NumVertices<<" faces "<<P.NumIndices/3<<'\n';
        }
        else
            Check(P.NumIndices==Q.NumIndices && P.NumVertices==Q.NumVertices &&
                  !std::memcmp(P.Vertices,Q.Vertices,P.NumVertices*sizeof(FVertex)) &&
                  !std::memcmp(P.Indices,Q.Indices,P.NumIndices*sizeof(uint32_t)),"unexpected changes");
    }
    const auto Target=Out/"Mechanism"/Filename;
    Check(fs::weakly_canonical(Root/Filename)!=fs::weakly_canonical(Target),"output path");
    Save(Target,Final);
    std::cout<<Name<<": "<<N.Old<<" -> "<<N.New<<" vertices, "<<N.Kept+N.Move+N.Remove<<" -> "
             <<N.Kept+N.Move<<" triangles ("<<N.Kept<<" unchanged, "<<N.Move<<" moved, "<<N.Remove
             <<" removed), lamps "<<Right.Lamps.size()<<", max error mm "<<N.MaxCm*10
             <<", normal error "<<N.MaxNormal<<", rejected 7 bad inputs\n";
}
}

int main(int Argc,char** Argv)
{
    for (auto Name:{"city_18","detail_18"})
        Run(Name,Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/EngineSurvey/Preview");
}
