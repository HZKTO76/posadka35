// Участок городской сетки. По умолчанию тротуар из city_19.p35 на месте блока 19.
// Учитываем только треугольники в пределах ±1 м от точки проверки.
#pragma once
#include "../Source/Posadka35/PosadkaBodyField.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <stdexcept>

namespace StreetKerb
{
using PosadkaDamage::Point;
// Координаты UE, метры. Центр почти отвесной грани шириной 5 мм
// у тротуара из Tests/DebrisCity.cpp. Направление вдоль неё dX/dY.
inline constexpr double X=70.62154984,Y=-959.50,Slope=-.05944716;
struct Street
{
    struct Face { Point A,U,V; };
    std::vector<Face> Faces;
    explicit Street(const std::filesystem::path& Root,int Cell=19,
                    Point Origin={130.,-910.,0.},Point Focus={X,Y,0.})
    {
        std::ifstream In(Root/"meshes"/("city_"+std::to_string(Cell)+".p35"),std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
        std::vector<PosadkaBake::FSection> Parts;
        if (const char* Error=PosadkaBake::Parse(Data,Parts)) throw std::runtime_error(Error);
        for (const auto& S:Parts)
        {
            const auto Get=[&](unsigned I)
            {
                const auto V=S.Vertex(S.IndexAt(I));
                return Point{Origin.X+.01*V.Position[0],Origin.Y+.01*V.Position[1],Origin.Z+.01*V.Position[2]};
            };
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                const Point A=Get(I),B=Get(I+1),C=Get(I+2);
                if (std::max({A.X,B.X,C.X})<Focus.X-1. || std::min({A.X,B.X,C.X})>Focus.X+1. ||
                    std::max({A.Y,B.Y,C.Y})<Focus.Y-1. || std::min({A.Y,B.Y,C.Y})>Focus.Y+1.) continue;
                Faces.push_back({A,B-A,C-A});
            }
        }
    }

    bool Trace(Point A,Point B,Point& Hit,Point& Normal) const
    {
        const Point Ray=B-A;
        double Best=2.;
        for (const auto& F:Faces)
        {
            const auto H=Ray.Cross(F.V);
            const double Det=F.U.Dot(H);
            if (std::abs(Det)<1.e-12) continue;
            const Point From=A-F.A;
            const double U=From.Dot(H)/Det;
            if (U<0. || U>1.) continue;
            const Point K=From.Cross(F.U);
            const double V=Ray.Dot(K)/Det,T=F.V.Dot(K)/Det;
            if (V<0. || U+V>1. || T<0. || T>1. || T>=Best) continue;
            Best=T;
            Hit=A+Ray*T;
            const Point N=F.U.Cross(F.V);
            Normal=N*((N.Dot(Ray)>0. ? -1. : 1.)/N.Length());
        }
        return Best<=1.;
    }
};
}
