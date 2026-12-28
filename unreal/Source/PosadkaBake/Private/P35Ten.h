#pragma once
#include "P35TenBody.h"
#include "P35TenSide.h"
#include "P35SamaraShell.h"
#include "P35TorpBumpers.h"
#include "P35TenBumpers.h"
#include "P35TenFront.h"
#include "P35TenTail.h"
#include "P35TenWindow.h"
#include "P35PrioraFront.h"
#include "P35PrioraBumper.h"
#include "P35PrioraTail.h"
#include "P35PrioraSide.h"

namespace PosadkaBake::Ten
{
using namespace TenBody;

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,bool Hatch=false,bool Wagon=false,bool Priora=false)
{
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Mat)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Mat) return &Storage[I];
        return nullptr;
    };
    if (Panel==14 && !Wagon && !Priora)
    {
        if (!Find(18)) return false;
        const auto I=Find(18)-Storage.data();
        Parts.erase(Parts.begin()+I);
        Storage.erase(Storage.begin()+I);
    }
    if ((Panel==3 && !Wagon && !Priora) || Panel==2)
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(Panel==3 ? 18 : 3));
    }
    auto* Paint=Find(21);
    auto* Trim=Find(1);
    if (!Trim) return false;
    if (Panel<0)
    {
        if (!Paint || !SamaraBumpers::RemoveSheet(*Paint,false,true)) return false;
        Vintage::Remove(*Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return SamaraBumpers::OriginalTrim(V) ||
                (X< -154. && Z<=56. && (Match(V,.52,.06) || Match(V,.24,.82)));
        });
    }
    if (Panel==2 || Panel==3)
    {
        if (!Paint) return false;
        *Paint={}; *Trim={};
    }
    if (Panel<=0)
    {
        Vintage::Remove(*Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return X< -180. && std::abs(Y-45.)<6. && Z<31. &&
                (Match(V,.21,.89) || Match(V,.82,0.) || Match(V,.2,1.));
        });
    }
    const bool Side=Panel<=0 || (Panel>=8 && Panel<=13);
    if (Side)
    {
        if (!Paint || (Panel<=0 && !SamaraDoors::InsidePost(*Trim,true))) return false;
        Vintage::Remove(*Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return SamaraDoors::OriginalMirror(V,true) || FactoryDetails::Fixture(V,false)!=0 ||
                SamaraDoors::OriginalSeal(V,false) || (Match(V,.50,0.) && V.Color[0]==4 &&
                 std::abs(Y)>79. && Z>41. && Z<55. && X>=-82. && X<=94.);
        });
        for (int S:{-1,1})
        {
            const SamaraDoors::Opening Frame{14,S,WindowFrame::Profiles[4]};
            if (Panel<=0)
            {
                if (!Hatch && !Wagon) SamaraDoors::Seal(*Trim,Frame,2);
                SamaraDoors::Post(*Trim,Frame);
            }
            for (int J=0;J<2;++J)
            {
                if (Panel>=0 && Panel!=10+2*J+(S>0)) continue;
                SamaraDoors::Seal(*Trim,Frame,J);
                if (!J) SamaraDoors::Mirror(*Trim,Frame,Priora);
            }
        }
    }
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material==18) continue;
        for (auto& V:Storage[I].Vertices)
        {
            const bool Inside=Parts[I].Material==1;
            // Пол, обшивка ниши и подушка дивана огибают шину и
            // при полном ходе колеса. Выше арки сохраняем ширину салона.
            if (!SamaraShell::FitLiner(V,Inside,true,.80,[Inside,Priora](V3 P){ return Form(P,Inside,Priora); })) return false;
            // Внутренняя полка донора выходила сквозь крыло под стойкой.
            // Заворачиваем её под лист с обеих сторон, сохраняя толщину.
            if (Priora && Inside && Panel<=0 && Match(V,.50,0.) && V.Position[0]<-111.f &&
                V.Position[0]>-159.f && V.Position[2]>88.f && V.Position[2]<107.f)
            {
                if (!Vintage::Transform(V,[](V3 P)
                {
                    const double T=Step(111.,125.,-P.X)*(1.-Step(149.,159.,-P.X))*
                        Step(88.,96.,P.Z)*(1.-Step(102.,107.,P.Z));
                    const double D=std::abs(P.Y)-72.15;
                    P.Y-=std::copysign(.45*T*(D+std::hypot(D,.36)),P.Y);
                    return P;
                })) return false;
            }
            // Усилители остаются за съёмными бамперами и нишей номера.
            if (Inside && (Panel==4 || Panel<0) && V.Position[2]<49.f &&
                (Match(V,.47,.69) || Match(V,.44,.65) || Match(V,.38,.71)))
            {
                if (V.Position[0]< -165.f) V.Position[0]+=4.9f;
                if (V.Position[0]>176.f) V.Position[0]-=9.f;
            }
            // Нижний конец отбортовки задней стойки уходит под
            // полку. У донорского седана здесь был открытый торец.
            if (Parts[I].Material==21 && Panel<=0 && V.UV[0]>.985f &&
                V.Position[0]<-142.f && V.Position[0]>-158.f &&
                std::abs(V.Position[1])>64.f && V.Position[2]>96.f)
            {
                if (!Vintage::Transform(V,[](V3 P)
                {
                    P.Z-=1.69*Step(142.,152.,-P.X)*Step(96.,100.,P.Z);
                    return P;
                })) return false;
            }
            if (Parts[I].Material==21 && V.Position[0]<-205.5f && V.Position[2]<54.f)
            {
                const double T=(1.-Step(38.,51.,std::abs(V.Position[1])))*(1.-Step(48.,54.,V.Position[2]));
                V.Position[0]+=float((-205.5-V.Position[0])*.98*T);
            }
        }
    }
    if (Panel<=0)
    {
        const auto Start=Trim->Vertices.size();
        TorpBumpers::Exhaust(*Trim);
        for (auto I=Start;I<Trim->Vertices.size();++I)
        {
            Trim->Vertices[I].Position[0]-=Wagon ? 18.3f : 16.3f;
            Trim->Vertices[I].Position[1]-=6.5f;
            Trim->Vertices[I].Position[2]+=1.f;
        }
    }
    if (Side && !Handles(Panel,*Paint,*Trim)) return false;
    if (Priora)
    {
        if (Side && !PrioraSide::Build(Panel,*Paint,*Trim)) return false;
        if (Panel<0 || Panel==14)
        {
            auto* Number=Find(18);
            if (!Number) return false;
            *Number={};
        }
        if (!PrioraFront::Apply(Panel,Parts,Storage) || !PrioraTail::Apply(Panel,Parts,Storage)) return false;
    }
    else
    {
        if (Side && !TenSide::Apply(Panel,*Paint,*Trim)) return false;
        if (!TenFront::Apply(Panel,Parts,Storage) || (!Wagon && !TenTail::Apply(Panel,Parts,Storage,Hatch))) return false;
    }
    if (Panel<=0)
    {
        auto* Window=Find(2);
        if (!Window || !TenWindow::Prepare(Hatch,Wagon,*Paint,*Trim,*Window,Priora)) return false;
        if (Priora) PrioraSide::Fillet(*Paint);
        TorpBody::FinishFaces(*Window,1.e-8);
    }
    // В сборном меше трафика демонтируем старую корму до установки
    // бампера, иначе подрезается и его новый погрузочный порог.
    if (Wagon && Panel<=0)
    {
        Vintage::Remove(*Paint,[](const FVertex& V)
        {
            // Старый нижний пояс закрывал часть таблички на двери.
            return TenBoot::PriorPanel(V) || (V.Position[0]<-174.f && V.Position[2]<55.f);
        });
        Vintage::Remove(*Trim,TenBoot::PriorTrim);
        for (auto& V:Paint->Vertices)
        {
            TenBoot::Flank(V);
            if (V.Position[0]<-148.f && V.Position[2]>50.f)
                V.Position[0]-=float(2.*Step(148.,173.54,-V.Position[0]));
        }
    }
    if (Panel<0 || Panel==2 || Panel==3)
    {
        if (!Find(21)) return false;
        if (Priora)
        {
            if (Panel!=3)
            {
                auto* Plate=Find(18);
                auto* Lamps=Find(3);
                if (!Plate || !Lamps) return false;
                if (Panel==2) { *Plate={}; *Lamps={}; }
                if (!PrioraBumper::Build(*Paint,*Trim,*Plate,*Lamps)) return false;
            }
            if (Panel!=2 && !PrioraTail::Bumper(*Paint,*Trim)) return false;
        }
        else if (Wagon)
        {
            auto* Number=Find(18);
            if (Panel!=3)
            {
                if (!Number) return false;
                *Number={};
                TenBumpers::Bumper{true}.Build(*Paint,*Trim,Number,Find(3));
            }
            if (Panel!=2) TenBumpers::Bumper{false,0,true}.Build(*Paint,*Trim,nullptr);
        }
        else if (!TenBumpers::Build(Panel,*Paint,*Trim,Find(18),Find(3))) return false;
    }
    // После изгиба задней полки две точки внутреннего канта могут
    // отличаться лишь на один шаг float. Отбрасываем нулевые фаски.
    TorpBody::FinishFaces(*Find(1),1.e-8);
    if (auto* Skin=Find(21)) TorpBody::FinishFaces(*Skin);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
