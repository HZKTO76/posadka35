// Площадка за ДК. Камера и зрители со стороны +X. Все размеры в см UE.
#pragma once
#include "PosadkaRow.h"
#include "PosadkaFirstDeck.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaBayLight.h"

namespace PosadkaRow
{
inline constexpr PosadkaBay::Lamp Lights[]={
    {132,77,214,-10,20,140,1160,95,74,407,1.f,.69f,.45f,true},
    {115,-137,216,0,-37,141,1410,123,61,404,.41f,.67f,1.f,false},
    {-73,-18,257,18,22,133,1640,178,32,351,.87f,.78f,.72f,true},
    {-47,149,186,-196,134,125,475,37,126,234,.96f,.27f,.15f,false},
    {-47,-149,186,-196,-134,125,590,37,126,234,.11f,.52f,.99f,false},
    {43,28,61,17,-7,150,110,107,26,202,.89f,.70f,.56f,false}
};
inline PosadkaFirst::Shot ShotAt(const Take& S)
{
    const double T=S.T;
    if (T<2.) return {{327.-31.*T,38.-11.*T,112.+9.*T},{-7.,6.,126.},56.,0};
    if (T<4.05) return {{134.-15.*(T-2.),-39.,154.},{9.,45.,157.},38.,1};
    // На обрыве остаёмся с руками и обоими лицами до выхода из окна.
    if (T<7.49) return {{216.+4.*(T-4.),11.-5.*(T-4.),148.},{10.,0.,148.},53.,2};
    if (T<10.15)
    {
        if (S.Answers()) return {{116.,38.-6.*(T-7.49),160.},{5.,-45.,157.},38.,3};
        if (S.Pick==3 && S.Hit) return {{211.-17.*(T-7.49),-31.,116.},{16.,10.,143.},58.,3};
        return {{129.,-32.,148.+4.*(T-7.49)},{7.,46.,157.},38.,3};
    }
    return {{212.+41.*(T-10.15),-33.+18.*(T-10.15),145.},{8.,0.,143.},51.,4};
}

inline PosadkaStory::Handset::Mesh Microphone()
{
    using namespace PosadkaStory::FirstDeck::Detail;
    using PosadkaStory::Handset::Mesh;
    using PosadkaStory::Handset::Axis;
    Mesh M;
    // Беспроводной динамический микрофон. Ноль в хвате, решётка на +X.
    M.Part({},Axis::Back,0.,0.,10,{
        {-8.,1.27,-90.,Rubber},{-7.8,1.55,-12.,Rubber},{-6.9,1.57,0.,Rubber},
        {-6.8,1.58,0.,Amber},{-6.48,1.59,0.,Amber},{-6.43,1.59,0.,Ebony},
        {6.7,1.7,0.,Ebony},{6.8,1.8,-27.,Trim},{7.1,1.8,0.,Trim},
        {7.2,1.7,32.,Lip},{8.5,1.62,0.,Lip},{8.55,1.61,90.,Lip}});
    M.Part({11.,0.,0.},Axis::Back,0.,0.,11,{
        {-2.6,1.45,-60.,Wire},{-2.35,1.83,-44.,Steel},{-1.9,2.14,-32.,Wire},
        {-.75,2.58,-15.,Wire},{-.23,2.66,-5.,Wire},{-.19,2.75,-50.,Nickel},
        {.2,2.75,0.,Nickel},{.24,2.66,50.,Wire},{.83,2.55,17.,Wire},
        {1.63,2.14,38.,Wire},{2.2,1.54,57.,Wire},{2.62,.72,74.,Wire},{2.71,.14,86.,Wire}});
    for (int I=-9;I<=10;++I)
    {
        if (!I) continue;
        const double X=.235*I,R=std::sqrt(2.68*2.68-X*X);
        Shell(M,{11.+X,0.,0.},Axis::Back,R*2.,R*2.,.053,R,Trim,9,.019);
    }
    Shell(M,{4.,0.,1.62},Axis::Top,2.8,.87,.22,.36,Panel);
    Shell(M,{4.5,0.,1.82},Axis::Top,.83,.55,.14,.18,Nickel);
    return M;
}

inline PosadkaStory::Handset::Mesh Platform()
{
    using namespace PosadkaStory::FirstDeck::Detail;
    using PosadkaStory::Handset::Mesh;
    using PosadkaStory::Handset::Axis;
    using PosadkaStory::Handset::Finish;
    Mesh M;
    constexpr Finish Denim{0x0c1523,.93f,.0f},Curtain{0x200c13,.92f,0.f};
    for (int I=-14;I<=14;++I)
    {
        const unsigned K=14+unsigned((I+21)*41%13);
        const Finish Plank{K*65536+(K-5)*256+K-10,.68f,.02f};
        Shell(M,{-5.,22.*I,-4.6},Axis::Top,392.,21.85,4.6,.78,Plank,3,.17);
        for (double X:{-118.,103.}) for (double Y:{-8.,8.})
            Shell(M,{X,22.*I+Y,-.08},Axis::Top,.86,.86,.11,.43,Trim,3,.03);
    }
    // Две кулисы, настоящий провис ткани и разный шаг складок.
    constexpr int Steps=350;
    for (int J=0;J<=16;++J) for (int I=0;I<=Steps;++I)
    {
        const double Z=J*21.,Y=2.*I-350.,A=.205*Y+.44*std::sin(.065*Y)+Z*.002;
        const double Wave=std::sin(A)+.21*std::sin(2.*A);
        const double Slope=7.*(.205+.0286*std::cos(.065*Y))*(std::cos(A)+.42*std::cos(2.*A));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({-196.+7.*Wave,Y,Z-.5},Unit({1.,-Slope,-.014*std::cos(A)}),Y<0. ? Denim:Curtain);
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Steps-2,K-1,K,K-Steps-2,K,K-Steps-1});
    }
    for (int Side:{-1,1})
    {
        // Два басовых кабинета на туровых ящиках, канты и замки.
        const double Y=Side*141.;
        Shell(M,{-103.,Y,24.},Axis::Back,62.,48.,59.,2.6,Bakelite);
        for (double Z:{4.,42.}) Shell(M,{-104.,Y,Z},Axis::Back,63.,2.1,61.,.72,Steel);
        for (double V:{-18.,18.})
        {
            Shell(M,{-44.,Y+V,30.},Axis::Back,7.7,11.,1.,.87,Trim);
            Shell(M,{-43.,Y+V,31.},Axis::Back,4.,6.,.82,.6,Nickel);
        }
        Shell(M,{-100.,Y,109.},Axis::Back,56.,122.,54.,2.,Ebony);
        for (double Z:{77.,125.})
        {
            M.Part({-46.,Y,Z},Axis::Back,0.,0.,14,{
                {0.,21.6,-90.,Wire},{1.2,22.4,0.,Wire},{2.1,21.7,64.,Rubber},
                {2.7,19.3,86.,Foam},{2.1,17.9,106.,Foam},{.3,7.5,99.,Panel},
                {.58,7.,63.,Felt},{1.36,5.2,74.,Felt},{2.,1.,84.,Felt}});
            for (int I=0;I<10;++I)
            {
                const double A=2.*Pi*I/10.;
                Shell(M,{-44.09,Y+20.9*std::cos(A),Z+20.9*std::sin(A)},Axis::Back,1.,1.,.34,.5,Steel,3);
            }
        }
        Shell(M,{-46.,Y,157.},Axis::Back,41.,14.,.82,2.,Lip);
        Shell(M,{-45.2,Y,157.},Axis::Back,38.,11.,.54,2.,Felt);
        Tube(M,Rubber,.82,9,3.,{{-48.,Y,6.},{-24.,Y,1.},{-12.,Y+Side*12.,1.},{-20.,Y+Side*34.,1.},{-133.,Y+Side*31.,1.}});
    }
    return M;
}
}
