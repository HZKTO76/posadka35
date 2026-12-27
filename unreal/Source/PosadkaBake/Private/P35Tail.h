// Посадка внутренней обивки у фонарей и нижнего края заднего стекла.
// Координаты P35M в сантиметрах, до общей формовки и привязки к полю удара.
#pragma once
#include "P35Mesh.h"
#include "P35RearLamp.h"
#include <algorithm>
#include <cmath>

namespace PosadkaBake::Tail
{
inline void Seat(int Model,FVertex& V)
{
    const float X=V.Position[0],Y=std::abs(V.Position[1]),Z=V.Position[2];
    if (Z<50.f || Z>104.f) return;
    const auto* C=V.Color;
    // Нижнее кольцо задней стойки универсала входит в полку крыла.
    if (Model==0 && C[0]==0 && C[1]==0 && C[2]==1 && C[3]==0 &&
        X<-199.f && Y>71.f && Z>93.f && Z<96.6f && V.UV[0]==1.f)
    {
        V.Position[1]+=std::copysign(.46f,V.Position[1]);
        V.Position[2]-=1.7f;
    }
    if (C[3]!=255) return;

    // Тонкий молдинг на 2104 и 2106 висел в 1–2 мм от листа.
    // Поджимаем весь пояс, включая его отрезки на дверях.
    if (Y>77.f && Z>70.f && Z<75.f && std::abs(V.UV[0]+12.27f)<.001f &&
        ((Model==0 && C[0]==6 && C[1]==6 && C[2]==6 && std::abs(V.UV[1]+12.f)<.001f) ||
         (Model==1 && C[0]==173 && C[1]==181 && C[2]==189 && std::abs(V.UV[1]+12.9f)<.001f)))
    {
        V.Position[1]-=std::copysign(.32f,V.Position[1]);
        return;
    }
    if (X>-180.f) return;
    if (Model==0)
    {
        // У 2104 край стекла на высоте 96,5, а металл двери кончается
        // на 95. Продлеваем стекло вдоль его касательной за кромку металла.
        // Одинаково работает на пятой двери, в мастерской и на полном кузове.
        if (X<-195.f && Y<73.f && Z>=96.49f && C[0]==1 && C[1]==1 && C[2]==1 &&
            V.Normal[0]<-.85f && V.UV[0]>=0 && V.UV[0]<=1 && V.UV[1]>.83333f)
        {
            const float Drop=3.2f*(Z-104.f)/7.5f;
            V.Position[0]-=Drop*V.Normal[2]/V.Normal[0];
            V.Position[2]+=Drop;
        }
        return;
    }

    if (Model<1 || Model>6) return;

    // Отбортовка крышки. У экспортированных машин два открытых контура
    // находятся на одной высоте и расходятся по X на 23–29 мм.
    // Подворачиваем внешний лист вниз до нахлёста на торцевую панель.
    constexpr float Edge[]={0,90.1f,88.1f,90.1f,92.1f,98.1f,93.1f};
    constexpr float Half[]={0,206,200,207,216,212,216};
    constexpr float Gap[]={0,2.41f,2.29f,2.41f,2.53f,2.89f,2.59f};
    const float U=V.UV[0],T=V.UV[1];
    const float H=Z-Edge[Model];
    if (C[0]==255 && C[1]==255 && C[2]==255 && X<-Half[Model]+14.f && H>=-.01f &&
        T>=0 && T<.25f && U>.02f && U<.98f && V.Normal[0]<-.04f &&
        std::abs(Y-std::pow(std::abs(1.f-2.f*U),.85f)*80.f)<6.f && (H>0.1f || T==0))
    {
        const float Dist=Gap[Model]-.43f;
        const float P=1.f-4.f*T;
        const float F=std::clamp((66.f-Y)/9.f,0.f,1.f);
        const float Weight=P*P*(3.f-2.f*P)*F*F*(3.f-2.f*F);
        V.Position[0]+=Dist*Weight;
        V.Position[2]-=.9f*Weight;
    }

    // Пластиковый короб был шире плафона и торчал сквозь крыло.
    // Вписываем прямоугольный короб в посадочное место и задаём
    // тот же наклон, что у отражателя. Оба борта зеркальны.
    if (X<=-Half[Model]+10.01f && Y>=33.f && Y<=69.1f &&
        C[0]==3 && C[1]==3 && C[2]==3 &&
        std::abs(V.UV[0]+12.35f)<.001f && std::abs(V.UV[1]+12.f)<.001f)
    {
        struct Housing { float Start,Width,Base,Inset,Sweep; };
        constexpr Housing Lamps[]={{},{45,24,66,.38f,1.10f},{35.5f,28,69,1.28f,3.41f},
            {36,28,69,1.31f,3.40f},{34,31,71,1.22f,3.66f},{49,20,64,2.20f,2.74f},
            {35,31,71,1.27f,3.65f}};
        const auto& L=Lamps[Model];
        const float S=(Y-L.Start)/L.Width;
        V.Position[0]+=L.Inset+S*L.Sweep+.06f*(Z-L.Base);
        V.Position[1]=std::copysign(.945f*Y,V.Position[1]);
        V.Normal[1]=(V.Normal[1]-V.Normal[0]*std::copysign(L.Sweep/L.Width,V.Position[1]))/.945f;
        V.Normal[2]-=V.Normal[0]*.06f;
    }

    // За крышкой 2190 усилитель багажника задевал угол панели
    // возле верхнего края вертикального фонаря.
    if (Model==5 && Y<=44.3f && Z<=96.3f && C[0]==9 && C[1]==10 && C[2]==11 &&
        std::abs(V.UV[0]+12.81f)<.001f && std::abs(V.UV[1]+12.04f)<.001f)
        V.Position[0]+=1.15f;

    // Последние 15 см боковой обивки 2190 уходят под верхний скос крыла.
    // Иначе её угол виден над плафоном даже при закрытом багажнике.
    if (Model==5 && X<-188.f && C[0]==7 && C[1]==6 && C[2]==6 &&
        std::abs(V.UV[0]+12.94f)<.001f && std::abs(V.UV[1]+12.01f)<.001f)
    {
        V.Position[0]+=.17f*(-188.f-X);
        V.Normal[0]/=.83f;
    }

    // За рассеивателем фонаря оставляем углубление под отражатель.
    // При сжатии багажника вмятина не должна выдавливать чёрную
    // непрозрачную подложку наружу сквозь световую секцию.
    if (Y>=31.f && Y<68.f &&
        C[0]==2 && C[1]==2 && C[2]==2 && V.Normal[0]<-.94f &&
        std::abs(V.UV[0]+12.45f)<.001f && std::abs(V.UV[1]+12.f)<.001f)
    {
        constexpr float Bottom[]={0,65.4f,68.4f,68.4f,70.4f,63.4f,70.4f};
        constexpr float Top[]={0,80.6f,83.6f,83.6f,85.1f,95.6f,85.1f};
        const float Lower=Z-Bottom[Model],Upper=Top[Model]-Z;
        const float Border=Lower<Upper ? Lower : Upper;
        if (Border>0.f)
        {
            const float R=Border<4.f ? .25f*Border : 1.f;
            const float Depth=Model==1 ? 4.5f : 3.2f;
            V.Position[0]+=Depth*R*R*(3.f-2.f*R);
            V.Normal[2]-=V.Normal[0]*Depth*(Lower<Upper ? 1.5f : -1.5f)*R*(1.f-R);
        }
    }

    // У переднеприводных моделей торец багажника выпуклый. Плоские
    // боковые опоры пробивали его возле наружного верхнего угла фонаря.
    // Уводим всю опору внутрь, не смещая ни рассеиватель, ни крышку.
    if (Y>=31.f && Y<=68.1f && Z<=98.6f &&
        C[0]==9 && C[1]==10 && C[2]==11 &&
        std::abs(V.UV[0]+12.59f)<.001f && std::abs(V.UV[1]+12.13f)<.001f)
        V.Position[0]+=Model==1 ? 1.5f : 3.1f;
}

// Одна деформация для линзы, уплотнения и листа вокруг проёма. Переход
// начинается за аркой и не заходит на плоскую площадку номерного знака.
struct Shift { double X,Y,Z; };
inline Shift Wrap(int Model,double X,double Y,double Z)
{
    const auto S=[](double L,double H,double P)
    {
        const double T=std::clamp((P-L)/(H-L),0.,1.);
        return T*T*(3.-2.*T);
    };
    const auto& A=Optics::Openings[Model];
    const double End=S(A.Half-39.,A.Half-9.,-X), Out=std::abs(Y);
    const bool Saloon=Model==4 || Model==6;
    const double Upper=Model==2 || Model==3 ? 98. : 111.;
    const double V=End*S(Saloon ? 55. : 45.,A.Low,Z)*(1.-S(A.High,Upper,Z));
    const double Shoulder=S(28.,A.Inner,Out)*(1.-(Saloon ? S(58.,92.,Out) : S(67.,86.,Out)));
    const double Tip=S(A.Inner,A.Outer,Out);
    const double T=S(A.Low,A.High,Z);
    const double Sign=Y<0 ? -1. : 1.;
    double Roll=0,Span=0,Lift=0;
    if (Model==1)
    {
        // 2106. Широкий низкий блок между номером и углом крыла.
        Span=-4.2+7.3*Tip;
        Lift=-.45-.9*T;
        Roll=.52*Tip;
    }
    else if (Model==2 || Model==3)
    {
        // Обе «Самары» имеют общий широкий фонарь до самого угла.
        // На 2114 сильнее выражено скругление торца под спойлером.
        Span=7.4*Tip;
        Lift=-2.9+2.5*T+.35*Tip;
        Roll=(Model==2 ? 1.4 : 2.6)*Tip*Tip;
    }
    else if (Model==5)
    {
        // 2190. Скошенная верхушка высокой секции над плечом крыла.
        Span=Tip*(6.1-4.7*T*T)+1.6*(1.-Tip)*T;
        Lift=-1.2-3.9*Tip*T;
        Roll=2.9*Tip*Tip;
    }
    else
    {
        // 2170. Нижняя кромка уходит наружу и вниз к углу бампера,
        // верхняя заворачивается раньше. Профиль одинаков у версии ДПС.
        Span=Tip*(8.2-5.7*T)+(1.-Tip)*(2.1-1.65*T);
        Lift=-(6.9+1.2*Tip)*(1.-T)+(1.3-2.4*Tip)*T;
        Roll=3.05*Tip*Tip;
    }
    const double Weight=V*Shoulder*(Saloon ? .86 : 1.);
    return {Weight*Roll,Sign*Weight*Span,Weight*Lift};
}

inline void Fit(int Model,FVertex& V)
{
    Seat(Model,V);
    if (Model<1 || Model>6) return;
    const auto [X,Y,Z]=V.Position;
    if (X>39.-Optics::Openings[Model].Half || std::abs(Y)<28. || Z<45. || Z>111.) return;
    const auto P=Wrap(Model,X,Y,Z);
    V.Position[0]+=float(P.X);
    V.Position[1]+=float(P.Y);
    V.Position[2]+=float(P.Z);
    // Кофакторы якобиана. Не теряем блики на выпуклых отражателях.
    constexpr double H=.01;
    const auto I=Wrap(Model,X+H,Y,Z),J=Wrap(Model,X,Y+H,Z),K=Wrap(Model,X,Y,Z+H);
    const auto Cross=[](Shift U,Shift W)
    {
        return Shift{U.Y*W.Z-U.Z*W.Y,U.Z*W.X-U.X*W.Z,U.X*W.Y-U.Y*W.X};
    };
    const Shift A{H+I.X-P.X,I.Y-P.Y,I.Z-P.Z},B{J.X-P.X,H+J.Y-P.Y,J.Z-P.Z},C{K.X-P.X,K.Y-P.Y,H+K.Z-P.Z};
    const auto U=Cross(B,C),W=Cross(C,A),Q=Cross(A,B);
    const auto [L,M,N]=V.Normal;
    V.Normal[0]=float((L*U.X+M*W.X+N*Q.X)/(H*H));
    V.Normal[1]=float((L*U.Y+M*W.Y+N*Q.Y)/(H*H));
    V.Normal[2]=float((L*U.Z+M*W.Z+N*Q.Z)/(H*H));
}
}
