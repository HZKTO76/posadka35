// №56 «Держи дверь». На площадке «Рубежа» сердцевина шторы в X=37,
// нижнюю кромку задаёт Take в сантиметрах UE. Полотно уходит в короб.
#pragma once
#include "PosadkaBraceRun.h"
#include "PosadkaCourtesySet.h"
#include "PosadkaCourtesyHand.h"
#include "PosadkaCheckoutSet.h"

namespace PosadkaBrace::Set
{
using PosadkaStory::Handset::Mesh;
inline constexpr int Count=15;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaCourtesy::Set::Detail::Letter;
using PosadkaCheckout::Set::Detail::Screw;
using PosadkaCourtesy::Hand::Detail::Loft;

constexpr double Plane=37.,Middle=20.,Pitch=24.,LipZ=7.5;
constexpr double Skew=.016,Spool=253.;
constexpr Finish Zinc{0x78766d,.38f,.68f},Worn{0xa39e8e,.31f,.77f},
    Enamel{0x0b3431,.41f,.19f},Ceiling{0x0a1416,.54f,.25f},TapeGold{0xd6900a,.39f,.12f},
    TapeEdge{0x3f3526,.51f,.17f},Grip{0x100e0d,.84f,.007f},Tread{0x252623,.71f,.01f},
    Red{0xa70602,.26f,.07f},Exit{0x036738,.23f,.036f},Green{0x86fbb0,.18f,.024f},
    Beacon{0xe43405,.26f,.031f};

// Каждая группа повторяет заводскую завальцовку из №33. Только наружные
// геометрические размеры приспособлены к проёму «Рубежа». При перекосе
// нормали пересчитываются обратной транспонированной матрицей.
inline void Slope(Mesh& M,std::size_t From,double Span=1.,double Height=1.)
{
    for (auto I=From;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto [X,Y,Z]=V.Normal;
        const Point N=Unit({X,Y/Span+Skew*Z/Height,Z/Height});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
        V.Position[1]=float(Middle+V.Position[1]*Span);
        V.Position[2]=float(V.Position[2]*Height+(143.+Middle-V.Position[1])*Skew);
    }
}

inline Mesh Section(int I)
{
    Mesh M;
    for (int J=0;J<4;++J) for (double S:{-1.,1.})
        PosadkaCheckout::Set::Detail::Skin(M,4*I+J,S);
    for (auto& V:M.Vertices)
    {
        V.Position[0]+=255.f;
        V.Position[2]-=float(7.6+24.8*I);
    }
    Slope(M,0,143./106.32,Pitch/24.8);
    return M;
}

inline void Marker(Mesh& M,double Y,double Side)
{
    // Рифлёная светоотражающая лента с двумя винтами в обойме.
    const auto Begin=M.Vertices.size();
    Shell(M,{3.81,0.,4.34},Axis::Back,31.5,4.24,.53,.62,TapeEdge);
    Shell(M,{4.28,0.,4.34},Axis::Back,30.,3.68,.28,.46,TapeGold);
    for (int J=-2;J<=2;++J)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        for (double H:{-1.,1.}) for (double D:{-1.,1.})
            M.Add({4.581,J*5.35+H*1.36+D*1.25,4.34+1.77*H},{1.,0.,0.},Ebony);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K+2,K+3,K+1});
    }
    for (double T:{-1.,1.}) Screw(M,{4.46,T*14.1,4.3},.184*Y*T,.63);
    Yaw(M,Begin,{Plane,Y,0.},Side<0. ? 180.:0.);
}

inline void Pull(Mesh& M,double Y,double Sign)
{
    // Уступ и пластины держат дугу под резиновой кромкой. Просвет для
    // ладони сохраняется на всём ходе даже у просевшего угла.
    const double Centre=Plane+9.*Sign;
    Tube(M,Zinc,1.08,16,2.4,{{Plane+3.84*Sign,Y-12.,3.7},{Centre,Y-12.,3.7},
        {Centre,Y-12.,-1.},{Centre,Y+12.,-1.},{Centre,Y+12.,3.7},{Plane+3.84*Sign,Y+12.,3.7}});
    Tube(M,Grip,1.45,24,0.,{{Centre,Y-9.57,-1.},{Centre,Y+9.57,-1.}});
    for (double D:{-1.,1.})
    {
        const double U=Y+12.*D;
        const auto Face=Sign>0. ? Axis::Back:Axis::Face;
        Shell(M,{Plane+3.72*Sign,U,4.81},Face,5.2,4.64,.84,.51,Zinc);
        for (double L:{-1.,1.})
            Shell(M,{Plane+4.49*Sign,U+L*1.71,6.16},Face,.92,.92,.47,.46,Steel);
        for (int J=0;J<6;++J)
        {
            const double B=Y+(6.36+J*.601)*D;
            Tube(M,J==5 ? Worn:Tread,1.51,18,0.,{{Centre,B-.1,-1.},{Centre,B+.1,-1.}});
        }
    }
}

inline Mesh Sill()
{
    Mesh M;
    Shell(M,{33.,0.,4.43},Axis::Back,285.9,6.29,8.,.83,Enamel,4,.31);
    Shell(M,{34.23,0.,.88},Axis::Back,284.2,1.76,5.54,.85,Grip,4,.41);
    for (double S:{-1.,1.})
    {
        for (double Z:{1.94,7.08})
            Tube(M,Zinc,.157,9,0.,{{Plane+3.99*S,-139.,Z},{Plane+3.99*S,139.,Z}});
        Marker(M,17.,S);Marker(M,-113.,S);Marker(M,111.,S);
        for (double Y:{-89.,-38.,44.,88.})
            Shell(M,{Plane+3.93*S,Y,4.72},S>0. ? Axis::Back:Axis::Face,1.63,1.63,.42,.815,Worn,3);
    }
    Slope(M,0);
    for (double Y:{71.,111.}) Pull(M,Y,-1.);
    Pull(M,-57.,1.);
    return M;
}

inline Mesh Portal()
{
    Mesh M;
    // Короб полый со щелью вдоль оси полотна. Края секций скрыты
    // между щёчками ещё до переключения видимости.
    for (double D:{-1.,1.})
    {
        const auto A=D>0. ? Axis::Back:Axis::Face;
        Shell(M,{Plane+17.*D,Middle,270.},A,316.,42.,3.71,2.66,Enamel,4,1.2);
        Shell(M,{Plane+10.06*D,Middle,248.},Axis::Top,313.,15.92,2.44,.87,Trim);
        Shell(M,{Plane+20.53*D,Middle,286.},A,310.,2.32,.71,.54,Steel);
        for (double S:{-1.,1.})
        {
            const double Y=Middle+145.*S;
            Shell(M,{Plane+4.77*D,Y,124.21},A,13.6,248.31,5.94,.82,Enamel,3,.32);
            Shell(M,{Plane+4.51*D,Y-6.08*S,124.21},A,1.45,248.31,.58,.36,Grip,2);
            Shell(M,{Plane+10.58*D,Y-5.12*S,124.21},A,.88,247.,.46,.39,Zinc);
            for (double Z:{11.,48.,117.,196.,229.})
            {
                const auto K=M.Vertices.size();
                Screw(M,{},Z*.83+S*2.+D,1.41);
                Yaw(M,K,{Plane+10.67*D,Y+2.72*S,Z},D>0. ? 0.:180.);
            }
            for (int I=-2;I<=2;++I)
                Shell(M,{Plane+20.67*D,Y-9.*S,269.+I*4.8},A,20.,2.1,.44,.91,Ceiling,3);
        }
        // Указатель выхода на торце и отражатель на другой стороне.
        Shell(M,{Plane+20.67*D,Middle,268.},A,94.,26.,2.,1.46,Ceiling);
        Shell(M,{Plane+22.54*D,Middle,268.},A,91.,23.,.69,.72,Green);
        Shell(M,{Plane+23.13*D,Middle,268.},A,89.1,21.15,.34,.64,Exit);
        const auto K=M.Vertices.size();
        Type(M,{0.,-9.,0.},U"ВЫХОД",11.81,Light,false);
        Pen{M,{0.,33.,0.},false}.Line(2.3,Light,{{-4.,-6.},{2.,0.},{-4.,6.}});
        Pen{M,{0.,33.,0.},false}.Line(2.3,Light,{{-10.,0.},{1.,0.}});
        Yaw(M,K,{Plane+23.57*D,Middle,268.},D>0. ? 180.:0.);
    }
    Shell(M,{Plane,Middle,290.61},Axis::Top,316.,42.,2.4,1.,Trim);
    for (double D:{-1.,1.})
    {
        const double Y=Middle+D*148.;
        Shell(M,{Plane,Y,.01},Axis::Top,7.41,13.14,249.,.69,Zinc,3);
        Shell(M,{Plane,Middle+D*156.,248.},Axis::Top,5.83,43.,44.4,1.34,Trim);
        Shell(M,{Plane,Y,.014},Axis::Top,19.,26.,2.6,.83,Trim);
        for (double S:{-1.,1.})
        {
            const double X=Plane+S*8.;
            Shell(M,{X,Y+7.81*D,2.51},Axis::Top,1.72,1.72,.82,.86,Zinc,2);
        }
    }
    // Провод в гибкой оболочке и рёбра аварийного плафона.
    Tube(M,Wire,.89,9,4.,{{23.,-130.,187.},{23.,-130.,246.},{20.,-130.,255.}});
    for (double Z:{205.,236.}) Shell(M,{23.,-130.,Z},Axis::Top,2.44,2.44,2.8,1.22,Trim,3);
    Shell(M,{18.,-124.,196.},Axis::Back,12.,19.,9.11,1.81,Ceiling);
    Shell(M,{18.3,-124.,196.},Axis::Face,10.,15.,2.84,2.9,Red,6,1.15);
    for (int I=-4;I<=4;++I)
        Shell(M,{15.5,-124.,196.+I*1.38},Axis::Face,7.3,.51,.29,.21,Beacon,2);
    return M;
}

inline Mesh FriendArm()
{
    Mesh M;
    constexpr Finish Hide{0x4b3424,.54f,.009f},Pad{0x28221c,.69f,.008f},
        Cord{0x856247,.79f,.005f},Coat{0x071320,.65f,.009f},
        Seam{0x182331,.72f,.01f},Stripe{0x7e1410,.68f,.004f},Textile{0xb9b3a3,.7f,.02f};
    // Подхват снизу с обратной стороны шторы. Нуль на оси рукояти.
    Loft(M,Hide,{{1.48,0.,-.52,3.7,1.21},{2.14,.1,-.32,4.41,1.69},
        {3.2,.14,-.54,4.86,2.24},{4.8,.16,-1.2,4.51,2.33},{6.2,.1,-2.17,3.94,2.47},
        {7.7,0.,-3.36,3.71,2.36},{10.,0.,-4.73,3.38,2.91}},.018);
    for (int I=0;I<4;++I)
    {
        const double U=(I-1.5)*2.02,K=I==3 ? .8:I==0 ? .92:1.;
        Loft(M,Hide,{{-2.48*K,U,-.65,.59*K,.7},{-2.*K,U,-1.28,.86*K,.92},
            {-1.26,U,-2.16,.97*K,1.02},{-.28,U,-2.56,.98*K,1.095},{.8,U,-2.41,.9*K,.91},
            {1.55,U,-2.42,.95*K,.96},{2.61,U,-2.35,1.07*K,1.19},{4.7,U*.87,-1.94,.89,1.1}},.011,16);
        Tube(M,Cord,.066,8,.5,{{-2.06*K,U,-2.05},{-.5,U,-3.64},{1.53,U,-3.34},{3.,U,-3.38}});
    }
    Loft(M,Pad,{{1.18,2.38,2.32,.46,.45},{1.43,2.62,2.48,.89,.81},{1.63,2.9,2.62,1.06,.96},
        {2.33,3.32,2.41,1.08,1.17},{2.97,3.68,1.24,1.13,1.59},{4.1,3.55,-.42,1.29,1.93},
        {5.74,2.57,-1.4,1.04,1.41}},.017);
    Loft(M,Pad,{{6.9,0.,-2.93,3.92,3.31},{8.17,0.,-3.54,4.36,4.12},{10.,0.,-5.,4.14,3.88}},.019);
    // Манжета, заломы ткани и тканая нашивка клуба. Локоть выходит за кадр.
    Loft(M,Coat,{{8.87,0.,-5.3,4.,4.34},{9.2,0.,-5.52,4.87,5.23},{11.3,-.12,-7.42,4.7,5.56},
        {12.7,-.1,-8.3,5.65,6.87},{14.2,-.1,-9.8,6.31,7.51},{15.7,-.26,-11.23,5.9,6.66},
        {17.7,-.32,-13.94,6.84,7.63},{23.,-.1,-18.5,7.25,8.71},{29.,0.,-24.3,7.65,9.68},
        {31.,0.,-26.3,7.19,8.55},{33.,0.,-28.9,8.28,10.12},{36.,.24,-32.6,7.92,9.22},
        {39.,.8,-36.6,9.52,11.92},{45.,1.1,-43.,9.45,11.76},{47.,1.6,-46.,9.11,11.97},
        {50.,2.,-50.5,10.91,13.03},{57.,1.,-58.,11.8,14.1}},.046,32);
    for (double X:{9.51,10.3,11.19})
        Loft(M,Seam,{{X,0.,3.8-X,4.91,5.6},{X+.34,0.,3.46-X,4.94,5.64}},.016);
    Loft(M,Stripe,{{33.,0.,-28.9,8.5,10.51},{36.,.24,-32.6,8.29,9.71},
        {37.,.42,-34.,8.87,10.7}},.038,32);
    const auto Base=M.Vertices.size();
    Shell(M,{},Axis::Back,15.,6.2,1.67,.85,Seam,3,.19);
    Shell(M,{1.61,0.,0.},Axis::Back,14.1,5.5,.19,.62,Coat);
    Letter(M,{1.84,0.,0.},U"БПАН",3.42,Textile);
    for (double S:{-1.,1.})
        for (int I=-9;I<=9;++I)
            Tube(M,Cord,.044,6,0.,{{1.72,.71*I-.19,2.81*S},{1.72,.71*I+.19,2.81*S}});
    // Продольная ось нашивки следует наклону предплечья.
    constexpr double K=.7071067811865475;
    for (auto I=Base;I<M.Vertices.size();++I)
    {
        const auto Rotate=[](auto& A)
        {
            const auto Y=A[1],Z=A[2];
            A[1]=float(K*(Y-Z));A[2]=float(K*(Y+Z));
        };
        Rotate(M.Vertices[I].Position);
        Rotate(M.Vertices[I].Normal);
    }
    Yaw(M,Base,{23.,6.1,-18.54},90.);
    return M;
}
}

inline Mesh Piece(int I)
{
    if (I<0 || I>=Count) return {};
    if (I<2) return PosadkaCourtesy::Set::Piece(I);
    if (I==2) return Detail::Portal();
    if (I==3) return Detail::Sill();
    if (I==14) return Detail::FriendArm();
    return Detail::Section(I-4);
}

inline double Extension(const Take& V)
{
    if (!V.Assisted()) return 0.;
    if (V.Now!=Phase::Fall) return 1.;
    if (V.T<=2.1+1.e-6) return 0.;
    const double T=std::clamp((V.T-2.1)/.73,0.,1.);
    return T*T*(3.-2.*T);
}

inline double Bottom(const Take& V,int I)
{
    return V.Height()+Detail::LipZ+Detail::Pitch*(I-4);
}
inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Count) return false;
    if (I<4) return true;
    if (I==14) return Extension(V)>0.;
    return Bottom(V,I)<Detail::Spool;
}
inline PosadkaFirst::Point Place(const Take& V,int I)
{
    if (I<3 || I>=Count) return {};
    if (I==3) return {0.,0.,V.Height()};
    if (I==14)
    {
        const double A=1.-Extension(V);
        return {46.+28.*A,-57.-12.*A,V.Height()-1.-68.*A};
    }
    return {0.,0.,std::min(Detail::Spool,Bottom(V,I))};
}
}
