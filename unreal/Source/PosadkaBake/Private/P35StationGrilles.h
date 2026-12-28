// Trackside windows of Kharovskaya, based on the 2013 photograph.
// Local X runs across a glazed opening, Y projects towards the tracks.
// Dimensions of the painted steel sections are estimates in centimetres.
#pragma once
#include "P35Mesh.h"
#include <cmath>

namespace PosadkaBake::StationGrilles
{
struct Frame
{
    const FVertex& Glass;
    double Nx,Ny;
    std::vector<FVertex>& Vertices;
    std::vector<uint32_t>& Indices;

    // Extrude an octagonal section. The four sides of a loop share
    // mitre planes. Short welds terminate against the flats of their hosts.
    void Rail(double X,double Z,double Tx,double Tz,double Length,
              double Width,double Depth,bool Mitred) const
    {
        constexpr double Chamfer=.18;
        const double A=Width-Chamfer,B=Depth-Chamfer;
        const double U[]={Width,A,-A,-Width,-Width,-A,A,Width};
        const double V[]={B,Depth,Depth,B,-B,-Depth,-Depth,-B};
        double Perimeter=0.;
        for (int J=0;J<8;++J)
        {
            const int K=(J+1)%8;
            const double Du=U[K]-U[J],Dv=V[K]-V[J],Edge=std::hypot(Du,Dv);
            const double Across=Dv/Edge,Out=-Du/Edge;
            const uint32_t Start=uint32_t(Vertices.size());
            for (int Corner=0;Corner<4;++Corner)
            {
                const bool End=Corner==1 || Corner==2;
                const int Id=Corner>=2 ? K : J;
                const double Overhang=Mitred ? U[Id] : 0.;
                const double Run=End ? Length+Overhang : -Overhang;
                const double Px=X+Tx*Run+Tz*U[Id];
                const double Py=9.+V[Id];
                const double Pz=Z+Tz*Run-Tx*U[Id];
                // Subdued warm white enamel, dirt collecting near the sill.
                const auto Dirt=uint8_t(Pz<24. ? 14.*(24.-Pz)/24. : 0.);
                Vertices.push_back({
                    {float(Glass.Position[0]+Ny*Px+Nx*Py),float(Glass.Position[1]-Nx*Px+Ny*Py),
                     float(Glass.Position[2]+Pz)},
                    {float(Ny*Tz*Across+Nx*Out),float(-Nx*Tz*Across+Ny*Out),float(-Tx*Across)},
                    {float(Run*.01),float((Perimeter+(Id==K ? Edge : 0.))*.01)},
                    {uint8_t(186-Dirt),uint8_t(190-Dirt),uint8_t(185-2*Dirt),255}});
            }
            for (unsigned I:{0u,1u,2u,0u,2u,3u}) Indices.push_back(Start+I);
            Perimeter+=Edge;
        }
    }

    void Loop(double Left,double Bottom,double Right,double Top,double Half) const
    {
        Rail(Left,Bottom,1.,0.,Right-Left,Half,Half,true);
        Rail(Right,Bottom,0.,1.,Top-Bottom,Half,Half,true);
        Rail(Right,Top,-1.,0.,Right-Left,Half,Half,true);
        Rail(Left,Top,0.,-1.,Top-Bottom,Half,Half,true);
    }

    void Window() const
    {
        constexpr double Span=145.,Border=1.25,Bar=1.10,HalfLoop=7.25;
        constexpr double Left=3.,Bottom=5.,Top=210.,Low=21.5,High=193.5;
        Loop(Left,Bottom,Span-Left,Top,Border);
        double Last=Left+Border;
        for (double Fraction:{.19,.395,.605,.81})
        {
            const double Center=Span*Fraction;
            Loop(Center-HalfLoop,Low,Center+HalfLoop,High,Bar);
            Rail(Center,Bottom+Border,0.,1.,Low-Bar-Bottom-Border,.84,.84,false);
            Rail(Center,High+Bar,0.,1.,Top-Border-High-Bar,.84,.84,false);
            Rail(Last,107.5,1.,0.,Center-HalfLoop-Bar-Last,.84,.84,false);
            Last=Center+HalfLoop+Bar;
        }
        Rail(Last,107.5,1.,0.,Span-Left-Border-Last,.84,.84,false);
        // Flat straps meet both masonry reveals, clear of sill and sash.
        for (double Z:{28.,107.5,187.})
        {
            Rail(0.,Z,1.,0.,Left-Border,3.,.6,false);
            Rail(Span-Left+Border,Z,1.,0.,Left-Border,3.,.6,false);
        }
    }
};

// Only called after both source meshes pass KharovskStation::Prepare's hash checks.
inline bool Build(const FSection& Glass,std::vector<FVertex>& Vertices,std::vector<uint32_t>& Indices)
{
    if (Glass.Material!=84 || Glass.NumVertices<28) return false;
    for (unsigned Face:{8u,10u,12u,4u,6u})
    {
        const auto A=Glass.Vertex(2*Face),B=Glass.Vertex(2*Face+2);
        const double X=B.Position[0]-A.Position[0],Y=B.Position[1]-A.Position[1];
        if (std::abs(X-145.*A.Normal[1])>.01 || std::abs(Y+145.*A.Normal[0])>.01 ||
            std::abs(B.Position[2]-A.Position[2]-215.)>.01) return false;
        // Derive the axis from both corners. The supplied per-vertex
        // normal has insufficient precision at the far end of a strap.
        Frame{A,-Y/145.,X/145.,Vertices,Indices}.Window();
    }
    return true;
}
}
