// Уличные светильники. Собираем стекло и металл из общего сечения по
// измеренной оси исходного корпуса. Все размеры в сантиметрах UE.
#pragma once
#include "P35LampSites.h"
#include <numbers>

namespace PosadkaBake::StreetLamps
{
using StreetNormals::Vec;
using StreetNormals::Site;

struct Course
{
    double X,Y,Z,Angle; // полуширины, высота, наклон нормали от горизонтали
    uint32_t RGB;
    float Rough,Metal;
};

struct Fixture
{
    std::vector<FVertex>& Vertices;
    std::vector<uint32_t>& Indices;
    Vec Center,Along,Across,Up;
    static constexpr int RimSteps=28;

    // Замкнутый профиль с нормалью по градиенту суперэллипса.
    // Вершины колец общие. На полюсах — веер без нулевых треугольников.
    void Loft(std::initializer_list<Course> Rows,int Steps,double Shape,bool CapBottom,bool CapTop) const
    {
        const auto Start=uint32_t(Vertices.size());
        const auto Power=[](double V,double K){return std::copysign(std::pow(std::abs(V),K),V);};
        const auto Point=[&](const Course& R,Vec P,Vec N)
        {
            Vertices.push_back({{float(P.X),float(P.Y),float(P.Z)},{float(N.X),float(N.Y),float(N.Z)},
                {-12.f-R.Rough,-12.f-R.Metal},{uint8_t(R.RGB>>16),uint8_t(R.RGB>>8),uint8_t(R.RGB),255}});
        };
        for (const auto& R:Rows)
        {
            const double Tilt=R.Angle*std::numbers::pi/180.;
            const uint32_t Offset=uint32_t(Vertices.size());
            for (int I=0;I<Steps;++I)
            {
                const double A=2.*std::numbers::pi*I/Steps,C=std::cos(A),S=std::sin(A);
                const auto P=Center+Along*(Power(C,Shape)*R.X)+Across*(Power(S,Shape)*R.Y)+Up*R.Z;
                const auto N=(Along*(Power(C,2.-Shape)/R.X)+Across*(Power(S,2.-Shape)/R.Y)).Unit();
                Point(R,P,N*std::cos(Tilt)+Up*std::sin(Tilt));
                if (Offset==Start) continue;
                const auto J=Offset+I,K=Offset+(I+1)%Steps;
                Indices.insert(Indices.end(),{J-Steps,J,K-Steps,K-Steps,J,K});
            }
        }
        for (bool Upper:{false,true})
        {
            if (Upper ? !CapTop : !CapBottom) continue;
            const auto& R=Upper ? *(Rows.end()-1) : *Rows.begin();
            const uint32_t Pole=uint32_t(Vertices.size()),Offset=Upper ? Start+uint32_t((Rows.size()-1)*Steps) : Start;
            Point(R,Center+Up*R.Z,Upper ? Up : Up*(-1.));
            for (int I=0;I<Steps;++I)
            {
                const uint32_t J=Offset+I,K=Offset+(I+1)%Steps;
                if (Upper) Indices.insert(Indices.end(),{Pole,K,J});
                else Indices.insert(Indices.end(),{Pole,J,K});
            }
        }
    }

    void Build(bool Glass) const
    {
        constexpr uint32_t Warm=0xffab63,Case=0x1c1f22,Seal=0x050608,Edge=0x393e43,Clip=0x646a6e;
        if (Glass)
        {
            // Цвет в вершинах нужен ночному источнику. Днём оптику
            // освещает небо, параметры стекла задаёт граф M_Street.
            Loft({{12.,5.4,-4.39,-88.,Warm,.2f,0.f},
                  {25.6,11.1,-3.4,-78.,Warm,.2f,0.f},
                  {32.3,14.,-1.55,-58.,Warm,.2f,0.f},
                  {34.24,14.84,-.41,-42.,Warm,.2f,0.f},
                  {35.3,15.41,.91,-26.,Warm,.2f,0.f},
                  {35.85,15.76,3.01,-5.,Warm,.2f,0.f}},RimSteps,.73,true,false);
            return;
        }
        Loft({{35.85,15.76,3.01,-75.,Seal,.59f,.01f},
              {36.82,16.58,3.18,-51.,Seal,.52f,.02f},
              {37.13,16.86,3.65,0.,Edge,.31f,.48f},
              {37.13,16.86,4.24,24.,Edge,.34f,.44f},
              {36.86,16.56,4.54,0.,Seal,.58f,.01f},
              {36.86,16.56,5.36,0.,Seal,.51f,.01f},
              {37.26,16.98,5.88,-24.,Edge,.32f,.49f},
              {37.06,16.86,7.13,12.,Case,.43f,.22f},
              {36.37,16.56,9.39,18.,Case,.45f,.2f},
              {35.3,16.1,11.53,27.,Case,.47f,.19f},
              {33.93,15.56,13.72,36.,Case,.47f,.19f},
              {31.87,14.9,15.8,49.,Case,.47f,.19f},
              {29.4,13.92,17.19,60.,Case,.47f,.19f},
              {26.2,12.61,18.14,69.,Case,.48f,.18f},
              {21.9,10.92,19.02,78.,Case,.47f,.19f},
              {15.1,8.83,19.51,87.,Case,.46f,.18f}},RimSteps,.73,false,true);
        // Защёлки охватывают уплотнитель, головки винтов смотрят наружу.
        for (double S:{-1.,1.}) for (double X:{-16.,16.})
        {
            const Vec Out=Across*S+Along*(X*.006);
            const Vec Face=Out.Unit(),Tangent=Face.Cross(Up);
            const Vec Mount=Center+Along*X+Across*(16.07*S);
            Fixture Latch{Vertices,Indices,Mount,Tangent,Face,Up};
            Latch.Loft({{1.14,.54,2.69,-72.,Clip,.31f,.79f},
                        {1.28,.89,3.29,0.,Clip,.31f,.79f},
                        {1.24,.9,6.79,4.,Clip,.31f,.79f},
                        {1.06,.55,7.17,74.,Edge,.37f,.72f}},8,.39,true,true);
            Fixture Screw{Vertices,Indices,Mount+Up*5.9,Tangent*(-1.),Up,Face};
            Screw.Loft({{.47,.47,.79,0.,Seal,.49f,.11f},
                        {.47,.47,1.04,27.,Edge,.24f,.84f},
                        {.34,.34,1.15,80.,Clip,.22f,.85f}},6,1.,false,true);
        }
    }
};

// Возвращаем прежний материал и его слот, чтобы не менять управление
// фонарями в PosadkaMode. Независимые объекты той же секции сохраняются.
struct Layout
{
    std::vector<Site> Lamps;
    Layout(std::string_view Name,const std::vector<FSection>& Sections)
    {
        if (!Name.starts_with("detail_")) return;
        const FSection* Case=nullptr;
        const FSection* Lens=nullptr;
        for (const auto& S:Sections)
        {
            if (S.Material==66) { if (Case) return; Case=&S; }
            if (S.Material==72) { if (Lens) return; Lens=&S; }
        }
        if (Case && Lens) Lamps=StreetNormals::Sites(*Case,*Lens);
    }
    FSection Prepare(std::string_view Name,const FSection& S,std::vector<FVertex>& Buffer,
                     std::vector<uint32_t>& Indices) const
    {
        if (Lamps.empty() || (S.Material!=66 && S.Material!=72))
            return StreetNormals::Smooth(Name,S,Buffer,Indices);
        const bool Glass=S.Material==72;
        std::vector<bool> Replaced(S.NumIndices/3);
        for (const auto& L:Lamps)
        {
            const uint32_t Offset=Glass ? L.Lens : L.Housing;
            std::fill_n(Replaced.begin()+Offset,Glass ? 40 : 58,true);
        }
        Buffer.clear();
        Indices.clear();
        std::vector<uint32_t> Used(S.NumVertices,UINT32_MAX);
        for (uint32_t K=0;K<S.NumIndices;++K)
        {
            if (Replaced[K/3]) continue;
            const auto I=S.IndexAt(K);
            if (Used[I]==UINT32_MAX)
            {
                Used[I]=uint32_t(Buffer.size());
                Buffer.push_back(S.Vertex(I));
            }
            Indices.push_back(Used[I]);
        }
        const Vec Up{0.,0.,1.};
        for (const auto& L:Lamps)
            Fixture{Buffer,Indices,L.Center,L.Axis,Up.Cross(L.Axis),Up}.Build(Glass);
        return {S.Material,uint32_t(Buffer.size()),uint32_t(Indices.size()),
            reinterpret_cast<const uint8_t*>(Buffer.data()),reinterpret_cast<const uint8_t*>(Indices.data())};
    }
};
}
