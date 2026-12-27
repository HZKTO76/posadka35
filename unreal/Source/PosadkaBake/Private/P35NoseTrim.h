// Жёсткие окантовки и ламели штатных блоков фар и решёток.
// Каждая деталь остаётся на собственном отрывном элементе кузова.
#pragma once
#include "P35Refine.h"

namespace PosadkaBake::Coachwork
{
inline bool Shape(int Model,FVertex& V);

namespace FrontTrim
{
constexpr double Ends[]={208.,206.,200.,207.,216.,212.,216.};
constexpr double Widths[]={83.,81.,82.5,83.,84.,85.,85.};

struct Finish
{
    unsigned RGB;
    float Rough,Metal;
};
inline constexpr Finish Chrome{0xabb6c0,.19f,.92f},Aluminium{0x666f74,.25f,.86f},
    Rubber{0x030304,.46f,.02f},Blade{0x0c0e10,.34f,.27f},Glass{0x96998c,.19f,.35f},
    Amber{0xe94905,.21f,.15f},Smoked{0x30373d,.27f,.64f};

inline bool Match(const FVertex& V,double U,double W)
{
    return std::abs(V.UV[0]+12.+U)<.001 && std::abs(V.UV[1]+12.+W)<.001;
}

// 2106. У исходной модели некрашеная полоса лежит внутри секции эмали.
// Выделяем только переднюю полосу и сохраняем все сечения, в том числе
// промежуточные узлы сгущённой сетки. Задний бампер обрабатывается отдельно.
inline bool ClassicBumper(std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    auto Paint=Parts.size(),Surface=Parts.size();
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material==17) Paint=I;
        if (Parts[I].Material==1) Surface=I;
    }
    if (Paint==Parts.size()) return true;
    auto& Shell=Storage[Paint];
    const auto Band=[](const FVertex& V)
    {
        const auto* C=V.Color;
        return C[0]==199 && C[1]==201 && C[2]==204 && !C[3] &&
            V.Position[0]>160 && V.Position[2]>38 && V.Position[2]<53;
    };
    if (std::none_of(Shell.Vertices.begin(),Shell.Vertices.end(),Band)) return true;
    if (Surface==Parts.size()) return false;
    auto& Hardware=Storage[Surface];
    FRefinedSection Kept;
    std::vector<std::uint32_t> Remap(Shell.Vertices.size(),UINT32_MAX);
    unsigned ChromeCount=0,RubberCount=0;
    for (std::size_t I=0;I<Shell.Indices.size();I+=3)
    {
        const auto* Tri=Shell.Indices.data()+I;
        const bool Transfer=Band(Shell.Vertices[Tri[0]]);
        for (int J=1;J<3;++J) if (Transfer!=Band(Shell.Vertices[Tri[J]])) return false;
        if (!Transfer)
        {
            for (int J=0;J<3;++J)
            {
                auto& Index=Remap[Tri[J]];
                if (Index==UINT32_MAX)
                {
                    Index=std::uint32_t(Kept.Vertices.size());
                    Kept.Vertices.push_back(Shell.Vertices[Tri[J]]);
                }
                Kept.Indices.push_back(Index);
            }
            continue;
        }
        // U=0,5 — сквозной шов штатной развёртки на обоих углах.
        // У границы отдельные вершины, шейдер не смешивает лак и резину.
        const bool End=Shell.Vertices[Tri[0]].UV[0]>=.5f &&
            Shell.Vertices[Tri[1]].UV[0]>=.5f && Shell.Vertices[Tri[2]].UV[0]>=.5f;
        const auto F=End ? Rubber : Chrome;
        ++(End ? RubberCount : ChromeCount);
        // У гнутого профиля нормали и обход изначально смотрят внутрь.
        for (int J:{0,2,1})
        {
            auto V=Shell.Vertices[Tri[J]];
            for (auto& N:V.Normal) N=-N;
            V.UV[0]=-12.f-F.Rough;
            V.UV[1]=-12.f-F.Metal;
            V.Color[0]=std::uint8_t(F.RGB>>16);
            V.Color[1]=std::uint8_t(F.RGB>>8);
            V.Color[2]=std::uint8_t(F.RGB);
            V.Color[3]=255;
            Hardware.Indices.push_back(std::uint32_t(Hardware.Vertices.size()));
            Hardware.Vertices.push_back(V);
        }
    }
    if (!ChromeCount || !RubberCount) return false;
    if (!Kept.Indices.empty()) Shell=std::move(Kept);
    else
    {
        Storage.erase(Storage.begin()+Paint);
        Parts.erase(Parts.begin()+Paint);
    }
    return true;
}

struct Builder
{
    int Model;
    FRefinedSection& Mesh;
    bool Valid=true;

    // Координаты известной маски передка до общей формовки. Глубина
    // отсчитывается от внешней плоскости панели в каждой точке параболы.
    FVertex Point(double Y,double Z,double Depth,Finish F)
    {
        const double Taper=Model<=1 ? .975 : .945;
        const double X=Ends[Model]-(Model<=1 ? .05 : .16)*(Z-50.)-
            (Model<=1 ? 2.8 : 8.5)*std::pow(Y/(Widths[Model]*Taper),2)+Depth;
        FVertex V{{float(X),float(Y),float(Z)},{1,0,0},{-12.f-F.Rough,-12.f-F.Metal},
            {std::uint8_t(F.RGB>>16),std::uint8_t(F.RGB>>8),std::uint8_t(F.RGB),255}};
        Valid&=Shape(Model,V);
        return V;
    }

    // Две грани скруглённого канта с общей линией блика. Разбиение вдоль
    // изгиба маски позволяет деформировать планку вместе с панелью при ударе.
    void Rail(double Y0,double Z0,double Y1,double Z1,double Width,double Depth,Finish F)
    {
        const double Length=std::hypot(Y1-Y0,Z1-Z0);
        const double DY=.5*Width*(Z0-Z1)/Length,DZ=.5*Width*(Y1-Y0)/Length;
        const int Steps=int(std::ceil(Length/3.5));
        FVertex Last[3]{};
        for (int I=0;I<=Steps;++I)
        {
            FVertex Row[3];
            const double T=double(I)/Steps;
            for (int J=0;J<3;++J)
                Row[J]=Point(std::lerp(Y0,Y1,T)+(J-1)*DY,std::lerp(Z0,Z1,T)+(J-1)*DZ,
                    Depth-(J==1 ? 0. : std::min(.19,.32*Width)),F);
            if (I) for (int J=0;J<2;++J)
            {
                const auto* A=Last[J].Position;
                const auto* B=Last[J+1].Position;
                const auto* C=Row[J].Position;
                double N[3];
                for (int K=0;K<3;++K)
                {
                    const int U=(K+1)%3,V=(K+2)%3;
                    N[K]=(C[U]-A[U])*(B[V]-A[V])-(C[V]-A[V])*(B[U]-A[U]);
                }
                const double L=std::hypot(N[0],N[1],N[2]);
                if (!(L>1.e-6)) { Valid=false; return; }
                const auto First=std::uint32_t(Mesh.Vertices.size());
                for (auto P:{Last[J],Last[J+1],Row[J],Row[J+1]})
                {
                    for (int K=0;K<3;++K) P.Normal[K]=float(N[K]/L);
                    Mesh.Vertices.push_back(P);
                }
                Mesh.Indices.insert(Mesh.Indices.end(),{First,First+1,First+2,First+2,First+1,First+3});
            }
            std::copy_n(Row,3,Last);
        }
    }

    void Grille()
    {
        if (Model==1)
        {
            // Частокол узких полированных рёбер «шестёрки» с тёмной
            // поперечной обрешёткой за ними и полированным внешним кантом.
            for (int K=-16;K<=16;++K) Rail(2.22*K,58.9,2.22*K,75.1,.47,.91,Chrome);
            for (double Z:{58.86,75.14}) Rail(-37.4,Z,37.4,Z,.71,.94,Chrome);
            return;
        }

        constexpr double Half[]={35.1,0.,27.3,23.,26.9,27.8,27.8};
        constexpr double Bottom[]={58.5,0.,50.8,56.2,55.9,58.1,56.9};
        constexpr double Height[]={18.,0.,10.,8.6,10.9,14.7,10.9};
        const double W=Half[Model],Low=Bottom[Model],High=Low+Height[Model];
        if (Model==0 || Model==2)
        {
            const int Count=Model ? 3 : 6;
            for (int K=0;K<Count;++K)
            {
                const double Z=std::lerp(Low+1.3,High-1.3,double(K)/(Count-1));
                Rail(-W,Z,W,Z,Model ? .92 : .71,.72,Model ? Smoked : Blade);
            }
            for (double Z:{Low+.18,High-.18}) Rail(-W,Z,W,Z,.50,.74,Rubber);
        }
        else if (Model==3)
        {
            Rail(-W,Low+.5,W,Low+.5,.93,.86,Rubber);
            Rail(-W,High-.5,W,High-.5,1.1,.86,Blade);
        }
        else if (Model==5)
        {
            // Две раздельные хромированные накладки заходят под медальон.
            for (int S:{-1,1})
            {
                Rail(3.48*S,65.1,(W-1.)*S,66.1,2.35,1.12,Chrome);
                Rail(3.48*S,64.1,(W-1.)*S,65.1,.28,1.16,Aluminium);
            }
            Rail(-W,Low+.5,W,Low+.5,.83,.87,Blade);
        }
        else
        {
            // У Приоры непрерывная светлая трапеция обрамляет чёрные
            // горизонтальные лопатки. Сама трапеция получается в Nose.
            for (int K=1;K<=4;++K) Rail(-W,Low+2.*K,W,Low+2.*K,.71,.47,Blade);
            Rail(-W,Low+.32,W,Low+.32,.65,.94,Aluminium);
            Rail(-W,High-.57,W,High-.57,1.15,.95,Chrome);
            for (int S:{-1,1}) Rail(S*W,Low,S*W,High,.72,1.,Chrome);
        }
    }

    void Lamp(int S)
    {
        if (Model==1)
        {
            // Белая секция габарита рядом с отдельным янтарным указателем.
            Rail(40.*S,55.,66.45*S,55.,4.44,.36,Rubber);
            Rail(40.6*S,55.,51.46*S,55.,3.21,.68,Glass);
            for (int K=1;K<=11;++K) Rail((40.65+.9*K)*S,53.56,(40.65+.9*K)*S,56.44,.19,.79,Chrome);
            for (double Z:{58.48,75.52}) Rail(37.75*S,Z,69.25*S,Z,.49,.76,Aluminium);
            return;
        }
        if (!Model)
        {
            for (double Z:{58.72,76.28}) Rail(35.54*S,Z,65.3*S,Z,.46,.55,Rubber);
            return;
        }
        if (Model==2 || Model==3)
        {
            const double Y=Model==2 ? 55.4 : 57.;
            const double Z=Model==2 ? 51.9 : 57.3;
            const double H=Model==2 ? 8.6 : 7.2;
            for (int K=1;K<=6;++K)
            {
                const double R=S*(Y+K*(Model==2 ? .70 : .54));
                Rail(R,Z,R,Z+H,.16,.43,Amber);
            }
            Rail(S*(Y-.52),Z-.35,S*(Y-.52),Z+H+.35,.35,.56,Smoked);
            return;
        }
        // Узкий край с вертикальными фасетками. У Приоры сигнал поднят в
        // верхнюю часть отражателя, у Гранты янтарный рассеиватель сбоку.
        const double Start=Model==4 ? 57.77 : 58.72;
        const double Z0=Model==4 ? 56.65 : Model==5 ? 58.91 : 57.65;
        const double Z1=Model==4 ? 66.86 : Model==5 ? 72.9 : 67.86;
        for (int I=0;I<7;++I)
        {
            const double R=S*(Start+.26+.54*I);
            Rail(R,Z0,R,Z1,.56,-.18,I%2 ? Aluminium : Chrome);
        }
        Rail(S*(Start-.29),Z0-.14,S*(Start-.29),Z1+.14,.49,.61,Aluminium);
    }
};
}

inline bool DressFront(int Model,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Model<0 || Model>6 || Storage.size()!=Parts.size()) return false;
    if (Model==1 && !FrontTrim::ClassicBumper(Parts,Storage)) return false;
    for (std::size_t I=0;I<Storage.size();++I)
    {
        if (Parts[I].Material!=1) continue;
        auto& Piece=Storage[I];
        unsigned Grille=0,Head[2]{};
        for (auto& V:Piece.Vertices)
        {
            const double X=V.Position[0],Y=std::abs(V.Position[1]),Z=V.Position[2];
            if (X<FrontTrim::Ends[Model]-32. || Z<48. || Z>84.) continue;
            if (Y<42. && FrontTrim::Match(V,.31,.48) && (V.Color[0]==38 || V.Color[0]==235))
                ++Grille;
            if (Y>27. && Y<76. && (Model ? FrontTrim::Match(V,.17,.85) && V.Color[0]==173 :
                                                FrontTrim::Match(V,.16,.41) && V.Color[0]==196))
                ++Head[V.Position[1]>0];
        }
        FrontTrim::Builder B{Model,Piece};
        if (Grille>=24)
        {
            if (Model==1 || Model==3 || Model==5)
                for (auto& V:Piece.Vertices)
                    if (V.Position[0]>FrontTrim::Ends[Model]-14. && std::abs(V.Position[1])<42. &&
                        V.Position[2]>50. && V.Position[2]<78. &&
                        (FrontTrim::Match(V,.31,.48) || FrontTrim::Match(V,.28,.84) ||
                         (Model==1 && FrontTrim::Match(V,.4,.6))))
                        V.Color[0]=V.Color[1]=V.Color[2]=Model==1 ? 9 : 6;
            B.Grille();
        }
        for (int Side:{-1,1}) if (Head[Side>0]>=72) B.Lamp(Side);
        if (!B.Valid) return false;
    }
    return true;
}
}
