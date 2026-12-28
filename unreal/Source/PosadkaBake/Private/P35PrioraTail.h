#pragma once
#include "P35PrioraRearLamps.h"

namespace PosadkaBake::PrioraTail
{
struct Fascia
{
    int Style;
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    struct Row {double H,D;};
    // Наружный пояс, скруглённая ступенька над катафотами и подворот.
    static constexpr Row Course[]={{55.98,12.62},{55.96,10.36},{55.9,8.3},{55.83,6.18},
        {55.68,4.75},{55.44,3.66},{55.05,2.61},{54.48,1.82},{53.72,1.09},
        {52.91,.64},{52.08,.35},{51.,.16},{49.,.05},{47.,0.},{45.,.05},{43.,.19},
        {41.82,.32},{41.28,.43},{40.92,.62},{40.57,.96},{40.3,1.39},{40.12,1.59},
        {39.79,1.64},{39.49,1.61},{38.91,1.59},{38.15,1.65},{37.45,1.78},{36.45,1.98},
        {35.42,2.24},{34.34,2.57},{33.28,2.92},{32.27,3.28},{31.27,3.71},{30.29,4.21},
        {29.65,4.6},{29.24,5.02},{28.93,5.55},{28.62,6.13},{28.15,6.66},{27.47,7.19},
        {26.48,7.87},{25.46,8.63},{24.52,9.51},{23.72,10.61},{23.15,12.21},{23.07,14.31}};
    static constexpr int Centre=62,Curve=88,Wheel=110,End=117,Bottom=int(std::size(Course))-1;

    V3 PointAt(double T,double Z,double D) const
    {
        const double I=std::abs(T),A=std::min(I,double(Centre));
        const double Q=A/Centre;
        const double Ang=.5*std::numbers::pi*std::clamp((I-Centre)/(Curve-Centre),0.,1.);
        const double U=std::clamp((I-Curve)/(Wheel-Curve),0.,1.);
        const double Fold=.5*std::numbers::pi*std::clamp((I-Wheel)/5.,0.,1.);
        const double Height=std::clamp((Z-22.)/34.,0.,1.);
        const double LowerPart=(1.-Step(23.,31.,Z))*(1.-Step(.12,.93,U));
        const double Drop=Style==2 ? 5.14 : Style ? 2.42 : 0.;
        const double Hole=std::abs(T-35.5);
        const double Relief=1.-Step(3.1,6.95,Hole);
        const double Flange=(1.-Step(50.7,56.5,I))*Step(50.,55.,Z);
        Z-=.3*Q*Q+.64*std::sin(Ang)+U*(.15+2.23*(1.-Height))+1.85*Flange;
        Z+=LowerPart*((4.31+Drop)*Relief-Drop);
        D-=(Style==2 ? 6.04 : Style ? 3.12 : 0.)*LowerPart;
        if (Style==2) D+=3.*LowerPart*(1.-Step(23.,34.,A));
        const double FoldStart=.31+.36*Step(24.,42.,Z);
        const double Deep=std::lerp(D*(1.-.64*U),.77+.38*(1.-Height),Step(FoldStart,1.,U));
        const double WheelX=118.6+std::sqrt(35.48*35.48-(Z-28.08)*(Z-28.08))+.28;
        const double CentreX=218.4-7.57-26.3;
        const double X=I<=Centre ? 218.4-7.57*Q*Q-Deep :
            I<=Curve ? CentreX+(26.3-Deep)*std::cos(Ang) :
            std::lerp(CentreX,WheelX+.83,U)-.83*std::sin(Fold);
        const double Y=I<=Centre ? A : Centre+(22.-Deep)*std::sin(Ang)-
            .86*(1.-std::cos(Fold))-.79*std::max(0.,I-Wheel-5.)-.28*U;
        return {-X,std::copysign(Y,T),Z};
    }

    V3 Surface(double T,double H,double D=0.) const
    {
        int J=1;
        while (J<Bottom && H<Course[J].H) ++J;
        const auto A=Course[J-1],B=Course[J];
        const double V=(H-A.H)/(B.H-A.H);
        return PointAt(T,H,std::lerp(A.D,B.D,V)-D);
    }

    void Reflector(int S) const
    {
        // Катафоты заворачиваются на боковину. Параметр края задан
        // на поверхности самого бампера, включая наклон нижнего пояса.
        const auto P=[&](double X,double Y,double Out,Finish F)
        {
            const double H=34.94+2.35*Y;
            const double T=56.18+9.27*X+.32*Y+.15*X*Y;
            return Metal(Surface(S*T,H,Out),F);
        };
        struct Ring {double W,D;Finish F;};
        constexpr Ring Frame[]={{1.13,-.65,Black},{1.13,.1,Band},{1.08,.23,Black},
            {1.03,.23,Wine},{1.,.22,Wine}};
        Grid(Trim,56,4,[&](double U,double V)
        {
            const auto R=Frame[std::lround(V*4.)];
            const double A=2.*std::numbers::pi*U;
            return P(R.W*Round(std::cos(A),.347),R.W*Round(std::sin(A),.347),R.D,R.F);
        },S>0);
        Grid(Trim,56,8,[&](double U,double V)
        {
            const double A=2.*std::numbers::pi*U,R=1.-.992*V;
            const bool Bright=(std::lround(U*56.)+std::lround(V*8.))%2!=0;
            return P(R*Round(std::cos(A),.347),R*Round(std::sin(A),.347),
                     .22+.15*V+(Bright ? .017 : 0.),Bright ? Finish{0x8e0404,.19f,.09f} : Wine);
        },S>0);
    }

    void Build() const
    {
        const auto Strip=[&](int I0,int I1,int J0,int J1,bool Dark)
        {
            Grid(Dark ? Trim : Paint,I1-I0,J1-J0,[&](double U,double V)
            {
                const int I=I0+int(std::lround(U*(I1-I0))),J=J0+int(std::lround(V*(J1-J0)));
                const auto R=Course[J];
                const auto P=PointAt(I,R.H,R.D);
                if (Dark) return Metal(P,(J<36 || J>43) ? Black : Band);
                return Enamel(P,.5+.5*I/End,double(J)/Bottom);
            });
        };
        if (Style==0) Strip(-End,End,0,Bottom,false);
        else
        {
            constexpr int EdgeIndex=37;
            Strip(-End,End,0,EdgeIndex,false);
            Strip(-End,End,EdgeIndex,Style==1 ? 39 : 41,true);
            if (Style==1) Strip(-End,End,39,Bottom,false);
            else
            {
                Strip(-End,-29,41,Bottom,false);
                Strip(-29,29,41,Bottom,true);
                Strip(29,End,41,Bottom,false);
                for (int I:{-2,-1,0,1,2})
                {
                    Grid(Trim,8,5,[&](double U,double V)
                    {
                        constexpr double W[]={-.41,-.41,-.34,-.22,0.,.22,.34,.41,.41};
                        constexpr double D[]={-1.1,1.,1.9,2.3,2.42,2.3,1.9,1.,-1.1};
                        const auto K=std::lround(U*8.);
                        const double T=11.17*I+W[K],H=27.63-4.45*V;
                        auto P=Surface(T,H,std::lerp(-.49+.04*D[K],D[K],Step(0.,.75,V)));
                        P.Z-=1.13*V;
                        return Metal(P,Band);
                    });
                }
            }
        }
        for (int S:{-1,1}) Reflector(S);
    }
};

inline bool Bumper(FRefinedSection& Paint,FRefinedSection& Trim,int Style=0)
{
    if (Style<0 || Style>2) return false;
    Fascia{Style,Paint,Trim}.Build();
    TorpBody::FinishFaces(Paint);
    TorpBody::FinishFaces(Trim);
    return true;
}
inline bool Spoiler(FRefinedSection& Paint,FRefinedSection& Trim,int Style=0)
{
    return TenAero::Build(Style,Paint,Trim);
}
inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Style=0)
{
    if (Panel!=-1 && Panel!=0 && Panel!=14) return true;
    if (Parts.size()!=Storage.size()) return false;
    auto Find=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return &Storage[I];
        return nullptr;
    };
    auto* Paint=Find(21);
    auto* Trim=Find(1);
    if (!Paint || !Trim) return false;
    Shell{*Paint,*Trim}.Build(Panel);
    if (Panel<=0)
    {
        auto* Light=Find(4);
        auto* Glass=Find(5);
        if (!Light || !Glass) return false;
        Vintage::Remove(*Glass,[](const FVertex& V){return V.Position[0]<-173.f;});
        *Light={};
        for (int S:{-1,1}) Lamp{S,*Trim,*Light,*Glass}.Build();
        TorpBody::FinishFaces(*Light);
        TorpBody::FinishFaces(*Glass);
    }
    if (Panel!=0)
    {
        auto* Plate=Find(18);
        if (!Plate) return false;
        Number(*Trim,*Plate);
        Hardware(*Trim);
        if (Style && !Spoiler(*Paint,*Trim,Style)) return false;
    }
    TorpBody::FinishFaces(*Paint);
    TorpBody::FinishFaces(*Trim);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
