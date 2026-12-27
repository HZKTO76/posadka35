// Единая формованная оболочка от арки до арки. Размеры в сантиметрах,
// уже после привязки кузова к ступицам. Номер крепится к передней панели.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::SamaraBumpers
{
using Coachwork::Step;
using Coachwork::FrontTrim::Match;
using Coachwork::FrontTrim::Finish;
using Vintage::Point;
constexpr Finish Shadow{0x010102,.74f,.012f},Rubber{0x060708,.59f,.021f},
    Rib{0x0e1012,.48f,.031f},Steel{0x47494a,.38f,.72f},Pipe{0x818683,.26f,.83f};

inline FVertex Vertex(double X,double Y,double Z,Finish F)
{
    FVertex V{{float(X),float(Y),float(Z)},{},{},{}};
    Vintage::FinishVertex(V,F);
    return V;
}

struct Shell
{
    bool Front,Sedan;
    // Жёсткая полка вверху, профиль отбойной полосы, мягкая нижняя юбка.
    // У переднего воздухозаборника ламели формуются на дне углубления.
    struct Row {double Z,D,Slot;};
    static constexpr Row Rows[]={
        {60.51,8.54,0},{60.42,5.,0},{60.33,1.1,0},{60.28,.61,0},
        {60.22,.33,0},{59.91,.14,0},{59.54,.085,0},{56.,.01,0},
        {51.,0,0},{48.,.07,0},{47.31,.14,0},{46.97,.35,0},
        {46.83,.66,0},{46.61,.99,0},{46.29,.98,0},{46.09,.71,0},
        {45.86,.60,0},{45.41,.64,0},{44.14,.86,0},{42.15,1.02,0},
        {41.51,1.08,.11},{41.07,1.13,.53},{40.75,1.17,2.82},
        {40.52,1.21,3.04},{39.35,1.38,3.08},{39.11,1.43,2.19},
        {38.78,1.49,2.15},{38.45,1.55,3.09},{37.08,1.78,3.10},
        {36.83,1.82,2.14},{36.5,1.89,2.13},{36.18,1.95,3.13},
        {34.99,2.16,3.09},{34.65,2.21,2.85},{34.18,2.31,.54},
        {33.86,2.38,.12},{33.29,2.49,0},{31.6,2.91,0},{30.1,3.42,0},
        {29.64,3.72,0},{29.35,4.16,0},{29.28,4.67,0},{29.14,7.05,0}};
    static constexpr double FaceY[]={0,4,8,12,16,20,24,27,30,32,33,34,34.5,35,35.5,36,37,39,
                                     42,45,48,51,54,57,60,63,66,68,70};
    static constexpr int Face=int(std::size(FaceY))-1,Corner=Face+12,Side=Corner+13,End=Side+7;

    FVertex At(int I,int J,bool Band) const
    {
        const int S=I<0 ? -1 : 1,K=std::abs(I);
        const auto R=Rows[J];
        const double Tip=Front ? 206.37 : Sedan ? 212.98 : 193.06;
        const double EndX=Front ? 164.51 : 154.28;
        const double Radius=Front ? 9.66 : 10.31;
        const double Tilt=Front ? 1.54 : 1.12;
        const double Q=std::clamp(double(K-Face)/(Corner-Face),0.,1.)*std::numbers::pi*.5;
        const double Wall=std::clamp(double(K-Corner)/(Side-Corner),0.,1.);
        const double Fillet=std::clamp((K-Side)/5.,0.,1.)*std::numbers::pi*.5;
        const double A=FaceY[std::min(K,Face)];
        const double Slot=Front ? 1.-Step(33.1,35.88,A+.16*std::abs(R.Z-37.7)) : 0.;
        const double Foot=Step(30.,46.,R.Z);
        const double Narrow=Step(23.,59.,A);
        const double X0=Tip-Tilt-Radius;
        const double Tail=Front ? Step(.26,.94,Wall) : Step(0.,1.,1.-(1.-Wall)*(X0-EndX)/19.);
        const double D=R.D*(1.-.49*Wall*(1.-Foot)) + R.Slot*Slot;
        const double Curve=Radius-D;
        const double Lip=K<=Side ? 0. : 1.12*(1.-std::cos(Fillet))+.98*std::max(0,K-Side-5);
        const double X=K<=Face ? Tip-Tilt*std::pow(A/70.,2.)-D :
            K<=Corner ? X0+Curve*std::cos(Q) :
            std::lerp(X0,EndX+1.12,Wall)-1.12*std::sin(Fillet);
        const double Flare=(Front ? 2.52 : Sedan ? 1.82 : .97)*Wall*Wall;
        const double Y=K<=Face ? A : 70.+Curve*std::sin(Q)+Flare-Lip;
        const double Drop=Front ? 6.13 : 8.71;
        const double Base=Front ? R.Z+.21*Sedan : 53.34+(R.Z-60.48)*.668;
        const double Z=Base-(1.-Foot)*Tail*Drop-(Front ? 2.45 : .32)*Foot*Wall+
            (Front ? .18 : -.09)*Narrow+.31*(1.-Foot)*(1.-std::cos(Fillet));
        const auto F=J==13 || J==14 ? Shadow : J==15 ? Rib : Rubber;
        if (Band) return Vertex(Front ? X : -X,S*Y,Z,F);
        const int C=Slot>.45 && J>=22 && J<=33 ?
            (J==25 || J==26 || J==29 || J==30 ? 6 : 1) : J<12 ? 6 : 4;
        return {{float(Front ? X : -X),float(S*Y),float(Z)},{},
            {float(.5+.5*I/End),float((R.Z-29.)/32.)},
            {std::uint8_t(C),std::uint8_t(C+(C>1)),std::uint8_t(C+(C>1 ? 2 : 0)),0}};
    }

    void Build(FRefinedSection& Paint,FRefinedSection& Trim) const
    {
        const auto Strip=[&](FRefinedSection& M,int Start,int Stop)
        {
            const int Skip=!Front && Stop>21 ? 12 : 0;
            const int Height=Stop-Start-Skip;
            Vintage::Grid(M,2*End,Height,[&](double U,double V)
            {
                const int K=Start+int(std::lround(V*Height));
                const int J=K+(K>21 ? Skip : 0);
                return At(int(std::lround(2.*End*U))-End,J,&M==&Trim);
            },Front);
        };
        Strip(Paint,0,12);
        Strip(Trim,12,16);
        Strip(Paint,16,int(std::size(Rows))-1);
    }
};

// В цельном кузове UV-развёртки обоих отбойников начинаются на оси
// симметрии и идут подряд. Крылья и лонжероны имеют иные развёртки.
inline bool RemoveSheet(FRefinedSection& M,bool Torp=false,bool Sedan2=false)
{
    const auto& I=M.Indices;
    const auto At=[&](std::size_t K)->const FVertex& {return M.Vertices[I[K]];};
    const auto MatchFace=[&](std::size_t K,bool Front)
    {
        const auto [X,Y,Z]=Point(At(K));
        return Front ? X>162. && Z<=61.5 : X< -153. && Z<=(Sedan2 ? 56. : Torp ? 55.5 : 54.5);
    };
    std::size_t Start=0;
    for (;Start<I.size();Start+=3)
    {
        const auto& A=At(Start);
        if (MatchFace(Start,true) && A.Position[0]>200. && A.Position[1]==0.f &&
            A.Position[2]>((Torp || Sedan2) ? 49.f : 58.f) && A.UV[0]==0.f && A.UV[1]==1.f) break;
    }
    auto End=Start;
    for (bool Front:{true,false})
    {
        const auto First=End;
        while (End<I.size() && MatchFace(End,Front) && MatchFace(End+1,Front) && MatchFace(End+2,Front)) End+=3;
        if (End-First<1500 || At(First).UV[0]!=0.f || At(End-1).UV[0]<.94f) return false;
    }
    std::vector<bool> Remove(M.Vertices.size());
    for (auto K=Start;K<End;++K) Remove[I[K]]=true;
    return Vintage::Remove(M,[&](const FVertex& V){return Remove[&V-M.Vertices.data()];})==(End-Start)/3;
}

inline bool OriginalTrim(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X>188. && Z<58. && std::abs(Y)<76.)
        return Match(V,.43,0.) || Match(V,.36,.16) || Match(V,.38,0.) ||
            Match(V,.13,.64) || Match(V,.14,.5);
    if (X< -153. && Z>17. && Z<54.5)
        return Match(V,.52,.06) || Match(V,.53,.06) || Match(V,.41,.06) ||
            Match(V,.46,.09) || Match(V,.38,.13) || Match(V,.21,.26) ||
            (Match(V,.45,.06) && Z>40.);
    return false;
}

// Труба остаётся на каркасе при отрыве бампера. Продольный изгиб
// начинается уже за нижней кромкой юбки, перед задней поперечиной.
inline bool Exhaust(int Id,FRefinedSection& Trim)
{
    if (!Vintage::Remove(Trim,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        return X< -167. && std::abs(Y-45.)<6. && Z>36. && Z<43. &&
            (Match(V,.21,.89) || Match(V,.2,1.) || Match(V,.82,0.));
    })) return false;
    const double End=Id==13 ? -212.79 : -192.89;
    struct Ring {double D,Z,R;Finish F;};
    constexpr Ring Cut[]={{7.8,27.71,.01,Shadow},{7.69,27.71,2.19,Shadow},
        {.36,27.71,2.31,Shadow},{.11,27.71,2.36,Steel},{0.,27.71,2.52,Pipe},
        {.052,27.71,2.68,Pipe},{.24,27.71,2.78,Pipe},{3.84,27.71,2.76,Pipe},
        {8.4,27.71,2.76,Pipe},{8.87,27.71,2.67,Steel},{9.34,27.71,2.42,Steel},
        {13.,27.71,2.39,Steel},{15.3,28.11,2.39,Steel},{18.1,29.84,2.39,Steel},
        {21.28,32.46,2.39,Steel},{24.19,35.03,2.39,Steel},{27.64,37.19,2.39,Steel},
        {30.83,40.19,2.39,Steel}};
    Vintage::Grid(Trim,28,int(std::size(Cut))-1,[&](double U,double V)
    {
        const auto T=Cut[int(std::lround(V*(std::size(Cut)-1)))];
        const double A=U*2.*std::numbers::pi;
        return Vertex(End+T.D,45.+T.R*std::cos(A),T.Z+T.R*std::sin(A),T.F);
    });
    return true;
}

inline bool Apply(int Id,int Panel,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Panel<0)
    {
        if (!RemoveSheet(Paint)) return false;
    }
    else Paint={};
    Vintage::Remove(Trim,OriginalTrim);
    if (Panel<0 || Panel==2) Shell{true,Id==13}.Build(Paint,Trim);
    if (Panel<0 || Panel==3) Shell{false,Id==13}.Build(Paint,Trim);
    return true;
}
}
