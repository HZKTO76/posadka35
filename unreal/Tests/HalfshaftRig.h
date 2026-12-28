#pragma once
#include "ReleaseMesh.h"
#include "../Source/Posadka35/PosadkaHalfshaft.h"
#include <numbers>

namespace HalfshaftRig
{
inline constexpr double Degree=std::numbers::pi/180.;

inline PosadkaHalfshaft::Frame Steer(int Id,int I,double Angle,double Z,double Tilt)
{
    const auto O=PosadkaDamage::StockHub(Id,I);
    const double R=PosadkaLineup::WheelScale(Id),W=PosadkaLineup::WheelWidthScale(Id);
    const double S=std::sin(Angle*Degree),C=std::cos(Angle*Degree),T=std::sin(Tilt*Degree),U=std::cos(Tilt*Degree);
    return {{O.X,O.Y,O.Z+Z},{R*C,R*S,0.},{-W*S*U,W*C*U,W*T},{R*S*T,-R*C*T,R*U}};
}

// Один диапазон топологии на дерево. Координаты задаёт стенд в СК кузова или кулака.
inline void Part(ReleaseMesh::PanelMesh& A,const PosadkaHalfshaft::Mesh& M,
                 const std::vector<ReleaseMesh::Point>& Points,
                 std::size_t Begin,std::size_t End)
{
    A.Rest=Points;
    if (A.Tree.empty())
    {
        for (auto K=Begin;K<End;K+=3)
            A.Faces.push_back({unsigned(M.Indices[K]),unsigned(M.Indices[K+1]),unsigned(M.Indices[K+2])});
        A.Split(0,unsigned(A.Faces.size()));
        A.Bounds.resize(A.Faces.size());
        A.Now.resize(A.Rest.size());
    }
    A.Update(nullptr,{});
}
}
