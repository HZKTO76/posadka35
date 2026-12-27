// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/Nose.cpp -o Nose
// ./Nose [unreal/Content/PosadkaData]
// Замеряем реальные поверхности P35M после запекания. Тест срабатывает,
// если усилитель вылез наружу или пропал зазор между капотом и решёткой.
#include "../Source/PosadkaBake/Private/P35Coachwork.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Coachwork::V3;
using Vertices=std::vector<FVertex>;

V3 Point(const FVertex& V)
{
    return {V.Position[0],V.Position[1],V.Position[2]};
}

struct Surface
{
    V3 A,B,C;
    double At(double X,double Y) const
    {
        const double D=B.X*C.Y-B.Y*C.X;
        if (std::abs(D)<1.e-8) return -1.;
        const double U=((X-A.X)*C.Y-(Y-A.Y)*C.X)/D;
        const double W=((Y-A.Y)*B.X-(X-A.X)*B.Y)/D;
        return U>=-.0001 && W>=-.0001 && U+W<=1.0001 ? A.Z+U*B.Z+W*C.Z : -1.;
    }
};

void CheckClassicBumper(const std::vector<FRefinedSection>& Before,const std::vector<FSection>& Parts,bool Whole)
{
    assert(Before.size()==Parts.size()+(Whole ? 0 : 1));
    const auto& Metal=Parts.at(Whole ? 1 : 0);
    assert(Metal.Material==1);
    unsigned Moved=0,Ends=0;
    for (unsigned I=unsigned(Before[1].Indices.size());I<Metal.NumIndices;I+=3)
    {
        const auto A=Metal.Vertex(Metal.IndexAt(I));
        const auto B=Metal.Vertex(Metal.IndexAt(I+1));
        const auto C=Metal.Vertex(Metal.IndexAt(I+2));
        if (A.Position[2]>52.4) continue; // На цельном кузове дальше идут фары и решётка.
        const auto Cross=(Point(B)-Point(A)).Cross(Point(C)-Point(A));
        const bool Rubber=Coachwork::FrontTrim::Match(A,.46,.02);
        assert(Rubber || Coachwork::FrontTrim::Match(A,.19,.92));
        for (const auto& V:{A,B,C})
        {
            const auto P=Point(V);
            assert(P.X>160 && P.Z>38 && V.Color[3]==255);
            assert(Rubber ? std::abs(P.Y)>71. : std::abs(P.Y)<76.);
            const auto& N=V.Normal;
            assert(Cross.Dot({N[0],N[1],N[2]})<0);
            if (P.X>210 && P.Z>42 && P.Z<49) assert(N[0]>.9);
        }
        ++Moved;
        Ends+=Rubber;
    }
    assert(Ends>=288 && Moved-Ends>=288);
    const auto Retained=Whole ? Parts.front().NumIndices : 0;
    assert(Before[0].Indices.size()==Retained+3*Moved);
    if (Whole) assert(Parts.front().Material==17);
}

void CheckClassicShell(const std::filesystem::path& Data)
{
    std::ifstream File(Data/"meshes"/"klassik.p35",std::ios::binary);
    assert(File);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    for (double Limit:{6.,Refinement::LimitCM})
    {
        std::vector<FSection> Parts;
        assert(!Parse(Bytes,Parts));
        std::vector<FRefinedSection> Mesh;
        assert(RefineBody(Parts,Mesh,Limit) && Coachwork::ShapeBody(1,Mesh));
        const auto Before=Mesh;
        assert(Coachwork::Finish(1,Parts,Mesh));
        CheckClassicBumper(Before,Parts,true);
    }
}

// Кант не должен оставаться висеть на кузове при отделении фары, а ламели
// — попадать в бампер или крыло. Проверяем уже сформованные заводские панели.
void CheckTrim(const std::filesystem::path& Panels,int Model,const std::string& Name)
{
    unsigned Left=0,Right=0,Grille=0;
    for (int K:{2,5,6,7,8,9})
    {
        std::ifstream File(Panels/(Name+"_"+std::to_string(K)+".p35"),std::ios::binary);
        assert(File);
        std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        std::vector<FSection> Pieces;
        assert(!Parse(Bytes,Pieces));
        const auto Source=Pieces;
        std::vector<FRefinedSection> Mesh;
        assert(RefineBody(Pieces,Mesh,6.,Arch::Detail(Model)) && Coachwork::ShapeBody(Model,Mesh));
        const auto Original=Mesh;
        assert(Coachwork::Finish(Model,Pieces,Mesh));
        if (Model==1 && K==2)
        {
            CheckClassicBumper(Original,Pieces,false);
            continue;
        }
        for (std::size_t I=0;I<Pieces.size();++I)
        {
            const auto& Part=Pieces[I];
            const auto& Old=Original[I];
            assert(Part.Material==Source[I].Material && Part.NumIndices>=Old.Indices.size());
            assert(std::equal(Old.Indices.begin(),Old.Indices.end(),Mesh[I].Indices.begin()));
            if (Part.Material!=1 || K<5 || K>7)
            {
                assert(Part.NumIndices==Old.Indices.size() && Part.NumVertices==Old.Vertices.size());
                continue;
            }
            const auto Added=unsigned(Part.NumIndices-Old.Indices.size())/3;
            (K==5 ? Left : K==6 ? Right : Grille)+=Added;
            for (unsigned J=unsigned(Old.Indices.size());J<Part.NumIndices;J+=3)
            {
                const auto A=Part.Vertex(Part.IndexAt(J));
                const auto B=Part.Vertex(Part.IndexAt(J+1));
                const auto C=Part.Vertex(Part.IndexAt(J+2));
                const auto Cross=(Point(B)-Point(A)).Cross(Point(C)-Point(A));
                for (const auto& V:{A,B,C})
                {
                    const auto P=Point(V);
                    assert(P.X>170 && P.X<221 && P.Z>47 && P.Z<84);
                    if (K==7) assert(std::abs(P.Y)<42);
                    else assert((K==5 ? -P.Y : P.Y)>23);
                    const auto& N=V.Normal;
                    assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<1.e-5);
                    assert(Cross.Dot({N[0],N[1],N[2]})<-.00001);
                }
            }

            if (Model<3 || K==7) continue;
            // Отражатели дальнего и ближнего света были круглыми в исходной
            // сетке. После наклона верхнего угла фары они не должны стать овалами.
            const double Divide=Model==3 ? 41. : Model==4 ? 43.3 : 44.35;
            for (bool Outer:{false,true})
            {
                double L=100,R=0,Low=100,High=0;
                for (unsigned J=0;J<Source[I].NumVertices;++J)
                {
                    const auto V=Source[I].Vertex(J);
                    if (std::abs(V.UV[0]+12.17f)>.001 || std::abs(V.UV[1]+12.85f)>.001 ||
                        (std::abs(V.Position[1])>Divide)!=Outer) continue;
                    const auto P=Point(Part.Vertex(J));
                    L=std::min(L,std::abs(P.Y)); R=std::max(R,std::abs(P.Y));
                    Low=std::min(Low,P.Z); High=std::max(High,P.Z);
                }
                assert(R-L>5 && High-Low>5);
                const double Aspect=(R-L)/(High-Low);
                assert(Aspect>.86 && Aspect<1.17);
            }
        }
    }
    assert(Left>0 && Left==Right && Grille>0);
    if (Model==1) assert(Grille>800);
    std::cout<<Name<<" added triangles, headlamp "<<Left<<", grille "<<Grille<<std::endl;
}

void Check(const std::filesystem::path& Panels,int Model,const std::string& Name)
{
    CheckTrim(Panels,Model,Name);
    std::vector<Surface> Skin;
    std::vector<V3> Ribs;
    double Front=0.,Frame=0.;
    unsigned Pockets=0,Undertray=0;
    constexpr unsigned Paint[]={0,17,19,20,21,22,23};
    for (int K:{0,1})
    {
        std::ifstream File(Panels/(Name+"_"+std::to_string(K)+".p35"),std::ios::binary);
        assert(File);
        std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        std::vector<FSection> Pieces;
        assert(!Parse(Bytes,Pieces));
        std::vector<Vertices> Fitted;
        Coachwork::SeatRails(Model,Pieces,Fitted);
        for (const auto& S:Pieces)
        {
            for (unsigned I=0;I<S.NumVertices;++I)
            {
                const auto V=S.Vertex(I);
                const auto P=Point(V);
                if (S.Material==Paint[Model] && P.X>172 && std::abs(P.Y)<.01 && P.Z>54)
                {
                    if (!K && P.Z<84.) Frame=std::max(Frame,P.Z);
                    if (K && V.UV[1]==0.f) Front=P.X;
                }
                if (K || !Model || S.Material!=1 || P.X<165 || std::abs(P.Y)<59.) continue;
                auto Moved=V;
                Coachwork::SeatFrontTrim(Model,Moved);
                const V3 Q=Point(Moved);
                if (P.Z>50 && P.Z<77 && std::abs(V.UV[0]+12.35)<.001 && V.UV[1]==-12.f)
                {
                    assert(Q.X<P.X-2. && std::abs(Q.Y)<std::abs(P.Y)-1.);
                    ++Pockets;
                }
                if (Model>1 && P.Z<20 && V.UV[0]==-13.f && V.UV[1]==-12.f && Q.X<P.X-5.) ++Undertray;
            }
        }
        if (!K)
        {
            // Измеряем X в верхнем ряду передней стенки у оси симметрии.
            double End=0.;
            for (const auto& S:Pieces) if (S.Material==Paint[Model])
                for (unsigned I=0;I<S.NumVertices;++I)
                {
                    const auto P=Point(S.Vertex(I));
                    if (std::abs(P.Y)<.01 && P.Z==Frame) End=std::max(End,P.X);
                }
            Frame=End;
            continue;
        }
        std::vector<FRefinedSection> Mesh;
        assert(RefineBody(Pieces,Mesh,6.,Arch::Detail(Model)) && Coachwork::ShapeBody(Model,Mesh));
        for (std::size_t I=0;I<Mesh.size();++I)
        {
            const auto& Group=Mesh[I];
            if (Pieces[I].Material==Paint[Model])
                for (std::size_t J=0;J<Group.Indices.size();J+=3)
                {
                    auto Pos=[&](unsigned N){return Point(Group.Vertices[Group.Indices[J+N]]);};
                    const auto A=Pos(0);
                    Skin.push_back({A,Pos(1)-A,Pos(2)-A});
                }
            if (Pieces[I].Material==1)
                for (const auto& V:Group.Vertices)
                    if (V.Position[0]>161 && std::abs(V.Position[1])>42 &&
                        (std::abs(V.UV[0]+12.59)<.001 || std::abs(V.UV[0]+12.53)<.001))
                        Ribs.push_back(Point(V));
        }
    }
    assert(Front-Frame>.24 && Front-Frame<.26);
    assert(!Model || Pockets>0);
    assert(Model<2 || Undertray>0);
    assert(!Skin.empty() && Ribs.size()>100);
    double Minimum=100.;
    for (const auto P:Ribs)
    {
        double Z=-1.;
        for (const auto& Triangle:Skin) Z=std::max(Z,Triangle.At(P.X,P.Y));
        Minimum=std::min(Minimum,Z-P.Z);
    }
    std::cout<<Name<<" gap (mm) "<<(Front-Frame)*10.<<" rib clearance (mm) "<<Minimum*10.<<std::endl;
    assert(Minimum>.25);
}
}

int main(int argc,char** argv)
{
    const std::filesystem::path Data=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    CheckClassicShell(Data);
    int Model=0;
    for (const char* Name:{"saray","klassik","klin","torp","partner","granit","dps"})
        Check(Data/"panels",Model++,Name);
}
