// Штатные шины машин парка. Мелкий рельеф пресс-формы в той же секции MI_1.
// Размеры в сантиметрах. Плоскость колеса XZ, наружная сторона вдоль ±Y.
#pragma once
#include "P35Mesh.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string_view>

namespace PosadkaBake::Sidewall
{
inline bool Detail(int Side,const std::vector<FSection>& Source,std::vector<FVertex>& Triangles,std::string_view Size={})
{
    Triangles.clear();
    if ((Side!=1 && Side!=-1) || Source.size()!=1 || Source.front().Material!=1) return false;
    const auto& S=Source.front();
    // Высокий профиль «Классика» и низкий профиль остальных пяти машин.
    // Проверяем все опорные кольца, чтобы не нанести клеймо поверх чужого диска.
    constexpr double Depth[]={8.3125,8.925,8.75,8.6625,8.05,7.35};
    double Radius[6]{};
    for (uint32_t I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        if (V.Color[0]>7 || V.UV[0]>-12.5f || V.UV[1]!=-12.f) continue;
        for (int K=0;K<6;++K)
            if (std::abs(Side*V.Position[1]-Depth[K])<.001)
                Radius[K]=std::max(Radius[K],std::hypot(double(V.Position[0]),double(V.Position[2])));
    }
    const bool Tall=Radius[0]<21;
    constexpr double Nominal[][6]={{22.7,24.76,25.236,26.868,27.5,28.2},
                                   {19.7,23.11,23.796,26.148,27.5,28.2}};
    for (int K=0;K<6;++K)
        if (std::abs(Radius[K]-Nominal[Tall][K])>.01) return false;

    Triangles.reserve(3600*3);
    constexpr double Pi=std::numbers::pi, Step=2.*Pi/48;
    const double Inner=(Radius[0]+Radius[1])*.5;
    // Боковина исходной шины — 48 граней. Укладываем надписи на хорды,
    // иначе у середины каждой грани тонкие штрихи оказываются в воздухе.
    auto Point=[&](double T,double R,double Height)
    {
        int K=0;
        while (K<4 && R>Radius[K+1]) ++K;
        const double Y=Depth[K]+(R-Radius[K])*(Depth[K+1]-Depth[K])/(Radius[K+1]-Radius[K]);
        R*=std::cos(Step*.5)/std::cos(std::remainder(T-Step*.5,Step));
        const uint8_t Tone=Height>0 ? 7 : 3;
        return FVertex{{float(Side*R*std::sin(T)),float(Side*(Y+Height)),float(R*std::cos(T))},
                       {0,0,0},{Height>0 ? -12.60f : -12.79f,-12.f},{Tone,Tone,Tone,255}};
    };
    // Все скосы обращены наружу. В UE обход вершин по часовой стрелке.
    auto Tri=[&](FVertex A,FVertex B,FVertex C)
    {
        double U[3],V[3],N[3];
        for (int J=0;J<3;++J)
        {
            U[J]=B.Position[J]-A.Position[J];
            V[J]=C.Position[J]-A.Position[J];
        }
        for (int J=0;J<3;++J) N[J]=U[(J+1)%3]*V[(J+2)%3]-U[(J+2)%3]*V[(J+1)%3];
        if (Side*N[1]>0) std::swap(B,C);
        const auto M=(Side*N[1]>0 ? 1. : -1.)/std::hypot(N[0],N[1],N[2]);
        for(int J=0;J<3;++J) A.Normal[J]=B.Normal[J]=C.Normal[J]=float(N[J]*M);
        Triangles.insert(Triangles.end(),{A,B,C});
    };
    // Профиль шрифта учитывает более короткую боковину и сжатие
    // первой полосы в MatizRim::Bead14. Кольца рассчитываются отдельно.
    const bool Reduced=Tall && Size=="175/65 R14";
    const double End=(!Tall || Reduced) ? .16 : .08;
    const double Emboss=!Tall ? .085 : Reduced ? .094 : .110;
    const double Shift=!Tall ? .10 : Reduced ? -.05 : -.08;
    const double Radial=!Tall ? .84 : Reduced ? .98 : .96;
    // Полоса с двумя фасками. Концы открытых штрихов сходят в резину.
    auto Stroke=[&](double A,double R,double B,double Q,double Width,double H,bool Ring=false,bool Letter=false,
                    double InnerEnd=.42)
    {
        const double L=(R+Q)*.5, X=(B-A)*L, Y=Q-R, D=std::hypot(X,Y);
        const double T=-Width*.5*Y/(D*L), Z=Width*.5*X/D;
        const double Inset=Ring ? 0 : Letter ? std::min(Reduced ? .12 : .20,End*Width/D) : std::min(.32,.42*Width/D);
        // На длинных рисках и стрелках высокого профиля не даём
        // сжатию у ступицы загнуть внутренний скос поперёк штриха.
        // Наружный скос у плеча и посадка по краям остаются прежними.
        const double Start=Tall && !Reduced ? std::min(Inset,InnerEnd*Width/D) : Inset;
        auto P=Point(A-T,R-Z,-.012), M=Point(A+T,R+Z,-.012);
        auto U=Point(B-T,Q-Z,-.012), V=Point(B+T,Q+Z,-.012);
        auto E=Point(A+Start*(B-A),R+Start*Y,H), F=Point(B-Inset*(B-A),Q-Inset*Y,H);
        Tri(P,U,F); Tri(P,F,E); Tri(M,V,F); Tri(M,F,E);
        if (!Ring) { Tri(P,M,E); Tri(U,V,F); }
    };
    auto Bead=[&](double R,double Width,double H)
    {
        for (int J=0;J<48;++J) Stroke(J*Step,R,(J+1)*Step,R,Width,H,true);
    };
    Bead(Radius[0]+.12,.16,.056);
    Bead(Radius[1]-.15,.11,.025);
    Bead(Radius[2]+.12,.16,.058);
    Bead(Radius[3]-.15,.13,.048);

    // От плеча начинаются прорези самой дорожки. Риски пресс-формы
    // остаются только снаружи на боковине между клеймами.
    for (int J=0;J<12;++J)
    {
        const double T=J*Pi/6;
        for (int I=-6;I<=6;++I)
        {
            const double A=T+I*.017;
            const double Top=Radius[3]-.32-std::abs(I)*.063;
            Stroke(A,Radius[2]+.3,A+.008,Top,.17,.046,false,false,.06);
        }
        if (J%3==0) continue;
        for (int Sign:{-1,1})
            Stroke(T+Sign*.020,Inner-.41,T,Inner+.46,.20,.065,false,false,.08);
    }
    // Каждая пара цифр задаёт X от 0 до 6 и Y от 0 до 9 на клейме.
    // Пробел разделяет штрихи. Базис сохраняет читаемость с обоих бортов.
    auto Glyph=[](char Ch)->std::string_view
    {
        switch (Ch)
        {
        case '0': return "100108194958514010";
        case '1': return "073930 1050";
        case '2': return "081959686755010060";
        case '8': return "1405181959686554140310616454";
        case '3': return "081959685544 24546461501001";
        case '4': return "50590363";
        case '5': return "690905456461501001";
        case '6': return "584919080110506163541403";
        case '7': return "096920";
        case '/': return "0069";
        case 'R': return "00094958564505 3560";
        case 'T': return "0969 3930";
        case 'U': return "090110506169";
        case 'B': return "00094958564505 4564615000";
        case 'E': return "69090060 0454";
        case 'L': return "090060";
        case 'S': return "685919080615445361501001";
        default: return {};
        }
    };
    auto Stamp=[&](double Base,std::string_view Text,double Scale)
    {
        const double Up=Base==0 ? 1. : -1.;
        double X=-5.*(double(Text.size())-1.);
        for (char Ch:Text)
        {
            auto Path=Glyph(Ch);
            auto Angle=[&](int I){ return Base+Up*(X+(Path[I]-'0'-3)*1.18)*Scale/Inner; };
            auto R=[&](int I){ return Inner+Shift+Up*(Path[I+1]-'0'-4.5)*Scale*Radial; };
            for (int I=0;I+3<int(Path.size());)
            {
                if (Path[I+2]==' ') { I+=3; continue; }
                Stroke(Angle(I),R(I),Angle(I+2),R(I+2),Scale*1.91,Emboss,false,true);
                I+=2;
            }
            X+=10;
        }
    };
    Stamp(0,!Size.empty() ? Size : Tall ? "175/60 R14" : "175/40 R17",Tall ? .199 : .142);
    Stamp(Pi,"TUBELESS",Tall ? .199 : .138);
    return true;
}
}
