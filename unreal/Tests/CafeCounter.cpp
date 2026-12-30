// Из unreal/ — c++ -std=c++20 -O2 -UNDEBUG Tests/CafeCounter.cpp -o cafe
// ./cafe [window.p35]
#include "../Source/Posadka35/PosadkaCafeCounter.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <stdexcept>

namespace
{
using namespace PosadkaCafe::CounterDetail;
using PosadkaStory::Handset::Vertex;

void Save(const Mesh& M,const char* File)
{
    static_assert(sizeof(Vertex)==sizeof(PosadkaBake::FVertex));
    const std::uint32_t Header[]={0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    std::vector<std::uint8_t> Data;
    const auto Append=[&](const void* P,std::size_t N)
    {
        const auto* B=static_cast<const std::uint8_t*>(P);
        Data.insert(Data.end(),B,B+N);
    };
    Append(Header,sizeof(Header));
    Append(M.Vertices.data(),M.Vertices.size()*sizeof(Vertex));
    Append(M.Indices.data(),M.Indices.size()*sizeof(Mesh::Index));
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
    assert(Sections.size()==1 && Sections[0].Material==1);
    if (File)
    {
        std::ofstream Out(File,std::ios::binary);
        Out.exceptions(std::ios::failbit|std::ios::badbit);
        Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        Out.close();
    }
}

// Проверяем нормали и замкнутость каждого элемента с учётом жёстких швов.
void Geometry(const Mesh& M)
{
    using Node=std::array<int,3>;
    std::map<std::pair<Node,Node>,int> Edges;
    for (const auto& V:M.Vertices)
    {
        const auto& [A,B,C]=V.Normal;
        assert(std::abs(std::hypot(A,B,C)-1.)<1.e-5);
        for (auto X:V.Position) assert(std::isfinite(X));
        assert(V.Position[2]>=0. && V.Color[3]==255);
        for (auto UV:V.UV) assert(UV>=-13.f && UV<=-12.f);
    }
    assert(!M.Indices.empty() && M.Indices.size()%3==0);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]).Position;
        const auto& B=M.Vertices.at(M.Indices[I+1]).Position;
        const auto& C=M.Vertices.at(M.Indices[I+2]).Position;
        const double U=B[0]-A[0],V=B[1]-A[1],W=B[2]-A[2];
        const double X=C[0]-A[0],Y=C[1]-A[1],Z=C[2]-A[2];
        const double NX=V*Z-W*Y,NY=W*X-U*Z,NZ=U*Y-V*X;
        const double Area2=std::hypot(NX,NY,NZ);
        assert(Area2>1.e-8);
        Node T[3];
        for (int K=0;K<3;++K)
        {
            const auto& P=M.Vertices.at(M.Indices[I+K]);
            const auto& [L,H,D]=P.Normal;
            if (L*NX+H*NY+D*NZ>=-.15*Area2)
            {
                const auto& [A1,A2,A3]=P.Position;
                std::fprintf(stderr,"normal %zu at %f %f %f, dot=%f\n",I,A1,A2,A3,(L*NX+H*NY+D*NZ)/Area2);
                throw std::runtime_error("winding");
            }
            for (int J=0;J<3;++J) T[K][J]=int(std::lround(P.Position[J]*1.e4));
        }
        for (int K=0;K<3;++K) ++Edges[{T[K],T[(K+1)%3]}];
    }
    for (const auto& [E,N]:Edges)
    {
        if (N!=1) std::fprintf(stderr,"duplicate %d at %d %d %d\n",N,E.first[0],E.first[1],E.first[2]);
        assert(N==1 && Edges.at({E.second,E.first})==1);
    }
}
// Геометрические проверки на контактной, а не экранной глубине.
// Соприкосновение оснований с прилавком в одной плоскости допустимо.
using P=PosadkaStory::Handset::Point;
struct Face
{
    P V[3];
    double L,R,B,T,D,U;
};
double Dot(P A,P B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; }

bool Crosses(P A,P B,const Face& F)
{
    const P U=Minus(F.V[1],F.V[0]),V=Minus(F.V[2],F.V[0]);
    const P W=Minus(B,A),R=Minus(A,F.V[0]),H=Cross(W,V);
    const double ScaleD=Dot(U,H);
    if (std::abs(ScaleD)<1.e-11) return false;
    constexpr double E=1.e-7;
    const double I=Dot(R,H)/ScaleD;
    if (I<E || I>1.-E) return false;
    const auto Q=Cross(R,U);
    const double J=Dot(W,Q)/ScaleD;
    if (J<E || I+J>1.-E) return false;
    const double K=Dot(V,Q)/ScaleD;
    return K>E && K<1.-E;
}

int CheckContacts(const Mesh& M)
{
    std::vector<Face> Faces;
    Faces.reserve(M.Indices.size()/3);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        Face F{{},200.,-200.,200.,-200.,300.,-300.};
        for (int J=0;J<3;++J)
        {
            const auto& A=M.Vertices[M.Indices[I+J]].Position;
            const P Q{A[0],A[1],A[2]};
            F.V[J]=Q;
            F.L=std::min(F.L,Q.X); F.R=std::max(F.R,Q.X);
            F.B=std::min(F.B,Q.Y); F.T=std::max(F.T,Q.Y);
            F.D=std::min(F.D,Q.Z); F.U=std::max(F.U,Q.Z);
        }
        Faces.push_back(F);
    }
    std::sort(Faces.begin(),Faces.end(),[](const Face& A,const Face& B){return A.L<B.L;});
    const auto EdgeHits=[](const Face& A,const Face& B)
    {
        for (int I=0;I<3;++I) if (Crosses(A.V[I],A.V[(I+1)%3],B)) return true;
        return false;
    };
    for (auto I=Faces.begin();I!=Faces.end();++I)
        for (auto J=I+1;J!=Faces.end() && J->L<=I->R;++J)
        {
            if (J->B>I->T || J->T<I->B || J->D>I->U || J->U<I->D) continue;
            if (EdgeHits(*I,*J) || EdgeHits(*J,*I))
            {
                for (const Face* F:{&*I,&*J})
                    for (P Pt:F->V) std::fprintf(stderr,"crossing %f %f %f\n",Pt.X,Pt.Y,Pt.Z);
                throw std::runtime_error("crossing");
            }
        }

    // Камера слева снимает лицо и кисть. От покупателя видно место ключа
    // во всём диапазоне подачи и возврата, а также стакан и вывеску.
    int Rays=0;
    const auto Clear=[&](P Eye,P Target)
    {
        ++Rays;
        for (const auto& F:Faces) assert(!Crosses(Eye,Target,F));
    };
    for (P Eye:{P{-100.,-8.,140.},{-34.,-52.,164.},{-73.,-33.,157.},{-32.,-65.,161.}})
        for (double X:{2.,15.,24.}) for (double Z:{146.,164.,177.})
            Clear(Eye,{X,35.,Z});
    Clear({-100.,-8.,140.},{-17.,5.,110.});
    for (P Eye:{P{11.,35.,162.},{-45.,-44.,127.},{-42.,-44.,127.}})
        for (double X:{-48.,-14.11,-13.,20.}) for (double Y:{-51.,-27.4,-19.8,-16.})
            Clear(Eye,{X,Y,103.01});
    Clear({11.,35.,162.},{49.,-25.,115.});
    Clear({11.,35.,162.},{0.,-39.,224.});
    return Rays;
}

void Coordinates(const Mesh& M)
{
    bool SignVisible=false,LightVisible=false;
    int Work=0;
    float Left=0,Right=0,Rear=0,Front=-400;
    for (const auto& V:M.Vertices)
    {
        const auto& [X,Y,Z]=V.Position;
        assert(std::abs(X)<=114.f && Y<=-15.f && Y>=-145.f && Z<=242.f);
        if (Z<=103.f && Y>=-54.f)
        {
            Left=std::min(Left,X); Right=std::max(Right,X);
            Rear=std::min(Rear,Y); Front=std::max(Front,Y);
        }
        if (X>=-48. && X<=20. && Y>=-54. && Z<205.)
        {
            assert(Z<=103.f);
            if (Z==103.f) ++Work;
        }
        assert(Y<-46. || Z<=116. || Z>=205.);
        SignVisible|=Z>214. && Z<234. && std::abs(X)<65. && Y>-42.f;
        LightVisible|=std::abs(X)<63. && Y<-47. && Z>205. && Z<205.3 && V.Color[0]>248;
    }
    assert(Left==-114.f && Right==114.f && Rear==-54.f && Front==-15.f);
    assert(Work>1000 && SignVisible && LightVisible);
    Mesh Cup;
    Takeaway(Cup);
    float Lowest=200.,Highest=0.;
    for (const auto& V:Cup.Vertices)
    {
        const auto& [X,Y,Z]=V.Position;
        assert(std::hypot(X-49.,Y+25.)<=4.401);
        Lowest=std::min(Lowest,Z); Highest=std::max(Highest,Z);
    }
    assert(Lowest==103.f && Highest>114.9 && Highest<115.);
}
}
int main(int argc,char** argv)
{
    if (argc>2) return 2;
    const auto M=PosadkaCafe::Counter();
    Geometry(M);
    Coordinates(M);
    const int Rays=CheckContacts(M);
    assert(Rays==87 && M.Vertices.size()<=34000 && M.Indices.size()<=3*63000);
    Save(M,argc>1 ? argv[1]:nullptr);
    const auto Set=PosadkaCafe::Backdrop();
    for (auto I:Set.Indices) assert(I<Set.Vertices.size());
    assert(Set.Indices.size()%3==0 && Set.Indices.size()/3<100000);
    std::fprintf(stderr,"Full cafe set: %zu vertices, %zu triangles, %zu bytes\n",
        Set.Vertices.size(),Set.Indices.size()/3,
        Set.Vertices.size()*sizeof(Vertex)+Set.Indices.size()*sizeof(Mesh::Index));
    std::printf("vertices,triangles,buffer_bytes,sections,sight_lines,top_cm\n%zu,%zu,%zu,1,%d,103\n",
        M.Vertices.size(),M.Indices.size()/3,
        M.Vertices.size()*sizeof(Vertex)+M.Indices.size()*sizeof(Mesh::Index),Rays);
}
