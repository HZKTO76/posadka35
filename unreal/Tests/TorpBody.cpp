// Папки готовых панелей 2114 (torp), 2110, 2111, 2112, 2115 или 2170 (partner) после запекания.
// Проверяются именно поставляемые панели, без повторной формовки в тесте.
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include "../Source/Posadka35/PosadkaSamaraParts.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

namespace
{
using namespace PosadkaBake;

struct Vec
{
    double X,Y,Z;
    Vec operator-(Vec P) const {return {X-P.X,Y-P.Y,Z-P.Z};}
    double Dot(Vec P) const {return X*P.X+Y*P.Y+Z*P.Z;}
    Vec Cross(Vec P) const {return {Y*P.Z-Z*P.Y,Z*P.X-X*P.Z,X*P.Y-Y*P.X};}
};
Vec Read(const float* P) {return {P[0],P[1],P[2]};}

struct Span
{
    double Low=1000.,High=-1000.;
    void Add(double D) {Low=std::min(Low,D); High=std::max(High,D);}
    double Size() const {return High-Low;}
};

bool Near(double A,double B) {return std::abs(A-B)<=.05;} // полмиллиметра

struct Lamp
{
    double Area=0.,Y=0.,Z=0.;
    void Add(double Lateral,double Height,double Weight)
    {
        Area+=Weight;
        Y+=Lateral*Weight;
        Z+=Height*Weight;
    }
    void Check(double ExpectedY,double ExpectedZ) const
    {
        assert(Area>0.);
        assert(Near(Y/Area,ExpectedY) && Near(Z/Area,ExpectedZ));
    }
};

struct Model
{
    Span Length,Body,Mirrors,Height,Stop,Plate,Flap[2],Repeater[2];
    Span GlassX,GlassY,GlassZ,RearGlassPanel,Quarter[2];
    Lamp Front[2],Tail[2],Fog[2],Brake;
    Span PlateX,PlateY,PlateZ,Parcel;
    bool PlateBlocked=false;
    unsigned Triangles=0,Defects=0;
    unsigned GlassEdges[2]{};
    double WorstBend[2]{};

    void Section(int Panel,const FSection& Part)
    {
        for (unsigned I=0;I<Part.NumVertices;++I)
        {
            const auto V=Part.Vertex(I);
            const auto N=Read(V.Normal);
            assert(std::abs(N.Dot(N)-1.)<1.e-5);
            const auto [X,Y,Z]=Read(V.Position);
            Length.Add(X);
            Height.Add(Z);
            // Исключаем из ширины только корпуса зеркал на передних дверях.
            if ((Panel==10 || Panel==11) && Part.Material==1 && X>58. && X<85. && Z>91. && Z<115.)
                Mirrors.Add(Y);
            else Body.Add(Y);
            if (Panel==14 && Part.Material==4) Stop.Add(Y);
            if (!Panel && Part.Material==1 && X< -125. && X> -149. && Z>=96. && Z<=102. &&
                std::abs(V.UV[0]+12.5f)<.001f && std::abs(V.UV[1]+12.f)<.001f)
                Parcel.Add(Y);
            if (Part.Material==2 && X< -60. && Z>94.)
            {
                if (N.X<-.3 && std::abs(N.Y)<.5) RearGlassPanel.Add(Panel);
                if (Panel==14)
                {
                    GlassX.Add(X);
                    GlassY.Add(Y);
                    GlassZ.Add(Z);
                }
                if (Panel==0 && std::abs(N.Y)>.6) Quarter[Y>0.].Add(X);
            }
            if (Panel==0 && Part.Material==1 && X< -144. && std::abs(Y)>58. && Z<15.)
                Flap[Y>0.].Add(Z);
            if ((Panel==8 || Panel==9) && Part.Material==1 && Z>56.)
                Repeater[Panel-8].Add(X);
            if (Part.Material==18 && X<0.)
            {
                Plate.Add(Panel);
                PlateX.Add(X);
                PlateY.Add(Y);
                PlateZ.Add(Z);
            }
        }
        unsigned Flat=0,Inverted=0;
        using Corner=std::array<long,3>;
        const auto Weld=[](Vec P)
        {
            return Corner{std::lround(1000.*P.X),std::lround(1000.*P.Y),std::lround(1000.*P.Z)};
        };
        std::map<std::pair<Corner,Corner>,Vec> Glass;
        for (unsigned K=0;K<Part.NumIndices;K+=3)
        {
            ++Triangles;
            const auto A=Part.Vertex(Part.IndexAt(K)),B=Part.Vertex(Part.IndexAt(K+1)),
                       C=Part.Vertex(Part.IndexAt(K+2));
            const auto P=Read(A.Position),Q=Read(B.Position),R=Read(C.Position);
            // В P35M используется порядок индексов UE. Каждая нормаль
            // должна быть направлена наружу, даже вдоль узкого скругления.
            const auto Face=(R-P).Cross(Q-P);
            const double TwiceArea=std::sqrt(Face.Dot(Face));
            if (TwiceArea<=1.e-8) {++Flat; continue;}
            if (Face.Dot(Read(A.Normal))<=0. || Face.Dot(Read(B.Normal))<=0. ||
                Face.Dot(Read(C.Normal))<=0.) ++Inverted;
            // У шва UV индексы вершин различаются. Изгиб на общем ребре
            // измеряем по плоскостям граней, без сглаженных нормалей.
            if (Part.Material==2 && (Panel==0 || Panel==14) && std::abs(Face.Y)<.6*TwiceArea)
            {
                const int Rear=(P.X+Q.X+R.X)<0.;
                const Vec N{Face.X/TwiceArea,Face.Y/TwiceArea,Face.Z/TwiceArea};
                const Corner Rim[]={Weld(P),Weld(Q),Weld(R)};
                for (int J=0;J<3;++J)
                {
                    const auto Key=std::minmax(Rim[J],Rim[(J+1)%3]);
                    const auto [It,Added]=Glass.emplace(Key,N);
                    if (Added) continue;
                    const auto Cosine=std::clamp(N.Dot(It->second),-1.,1.);
                    WorstBend[Rear]=std::max(WorstBend[Rear],std::acos(Cosine)*180./std::acos(-1.));
                    ++GlassEdges[Rear];
                }
            }
            // В проекции номера не должно остаться ни куска старого
            // фартука, ни загиба нижней кромки двери. Луч смотрит по +X.
            if ((Part.Material==1 || Part.Material==21) && std::min({P.X,Q.X,R.X})<-205.01 &&
                std::min({P.Z,Q.Z,R.Z})<58.96 && std::max({P.Z,Q.Z,R.Z})>47.82 &&
                std::min({P.Y,Q.Y,R.Y})<25.97 && std::max({P.Y,Q.Y,R.Y})>-25.97 &&
                std::abs(Face.X)>1.e-8)
            {
                for (double Z=47.83;Z<58.96 && !PlateBlocked;Z+=.25)
                    for (double Y=-25.96;Y<25.97;Y+=.25)
                    {
                        const Vec D{0.,Y-P.Y,Z-P.Z};
                        const double U=(R-P).Cross(D).X/Face.X,V=D.Cross(Q-P).X/Face.X;
                        if (U>=0. && V>=0. && U+V<=1. && P.X+U*(Q.X-P.X)+V*(R.X-P.X)<-205.01)
                            PlateBlocked=true;
                    }
            }
            if (Part.Material!=3 && Part.Material!=4) continue;
            const double Y=(P.Y+Q.Y+R.Y)/3.,Z=(P.Z+Q.Z+R.Z)/3.;
            const int Side=Y>0. ? 1 : 0;
            if (Part.Material==3 && Panel==2) Fog[Side].Add(Y,Z,TwiceArea*.5);
            else if (Part.Material==3)
            {
                assert(Panel==5+Side);
                Front[Side].Add(Y,Z,TwiceArea*.5);
            }
            else if (Panel==0) Tail[Side].Add(Y,Z,TwiceArea*.5);
            else
            {
                assert(Panel==14);
                Brake.Add(Y,Z,TwiceArea*.5);
            }
        }
        if (Flat || Inverted)
            std::cerr<<"panel_"<<Panel<<" MI_"<<Part.Material<<" degenerate "<<Flat
                     <<" inverted "<<Inverted<<'\n';
        Defects+=Flat+Inverted;
    }

    void Check(int Style,int Id) const
    {
        const bool Sedan=Id==PosadkaLineup::Fifteen;
        const bool Ten=PosadkaLineup::TenFamily(Id);
        const bool Hatch=Id==PosadkaLineup::Twelve;
        const bool Wagon=Id==PosadkaLineup::Eleven;
        const bool Priora=Id==PosadkaLineup::Priora;
        const auto Layout=PosadkaLineup::Layout(Id);
        if (!Ten)
        {
            assert(GlassEdges[0]>2000 && GlassEdges[1]>1600);
            assert(WorstBend[0]<(Sedan ? 3. : 2.) && WorstBend[1]<(Sedan ? 3.5 : 1.5));
        }
        std::cout<<(Priora ? "2170 " : Wagon ? "2111 " : Hatch ? "2112 " : Ten ? "2110 " : Sedan ? "2115 " : "2114 ")<<Triangles<<" triangles, "<<Length.Size()<<" x "<<Body.Size()
                 <<" x "<<Height.High<<" cm, mirrors "<<Mirrors.Size()<<" cm"<<std::endl;
        // Передний сплиттер «Спринта» выступает относительно базовой
        // машины на 19,5 мм вперёд и примерно на 5 мм с каждого борта.
        const double Lip=!Ten && Style==2 ? 1.95 : 0.,Edge=!Ten && Style==2 ? .51 : 0.;
        const double HalfBody=Ten ? 84. : 82.5+Edge,HalfWidth=Priora ? 97. : Ten ? 93.75 : 98.5;
        assert(Near(Length.Low,Priora ? -218.4 : Wagon ? -215. : Hatch ? -203.5 : Ten ? -213. : Sedan ? -218. : -197.2) && Near(Length.High,Priora ? 216.6 : Ten ? 213.5 : 215.+Lip));
        assert(Near(Length.Size(),(Priora ? 435. : Wagon ? 428.5 : Hatch ? 417. : Ten ? 426.5 : Sedan ? 433. : 412.2)+Lip));
        assert(Plate.Low==((Priora || Wagon) ? 14 : Sedan || Ten ? 3 : 14) && Plate.High==Plate.Low);
        assert(Near(Body.Low,-HalfBody) && Near(Body.High,HalfBody) && Near(Body.Size(),2.*HalfBody));
        assert(Near(Mirrors.Low,-HalfWidth) && Near(Mirrors.High,HalfWidth) && Near(Mirrors.Size(),2.*HalfWidth));
        assert(Near(Height.High,Wagon ? 146. : Hatch ? 143.5 : Sedan || Ten ? 142. : 140.2));
        assert(Near(std::max(-Length.Low,Length.High-Lip),Layout.Parked.X) && Near(Body.High-Edge,Layout.Parked.Y));
        assert(Near(Height.High,2.*Layout.Parked.Z));
        assert(Near(Length.Size()-Lip,2.*(Layout.Extent.X+3.)));
        assert(Near(Body.Size()-2.*Edge,2.*(Layout.Extent.Y+2.)));
        assert(Near(Length.High-Lip+3.,Layout.Light.X) && Near(Length.Low-3.,Layout.Tail.X));
        for (int Side:{0,1})
        {
            const double S=Side ? 1. : -1.;
            const auto F=PosadkaLineup::Hub(Side,Id),R=PosadkaLineup::Hub(Side+2,Id);
            assert(Near(F.X,Ten ? 130.6 : 129.) && Near(R.X,Ten ? -118.6 : -117.) && Near(F.X-R.X,Ten ? 249.2 : 246.));
            assert(Near(F.X-R.X,100.*PosadkaLineup::Cars[Id].Spec.Base));
            assert(Near(F.Y,S*(Priora ? 70.5 : 70.)) && Near(R.Y,S*(Priora ? 69. : 68.5)) && Near(F.Z,28.08) && Near(R.Z,28.08));
            if (Sedan)
            {
                assert(Near(Flap[Side].Low,10.1));
                assert(Near(Repeater[Side].Low,91.61) && Near(Repeater[Side].High,100.39));
            }
            if (Priora)
            {
                // У 2170 площадь отражателей включает дальний свет, а у
                // спортивного варианта ещё и кольцо вокруг ближнего.
                Front[Side].Check(S*(Style==2 ? 65.26 : 61.98),Style==2 ? 63.81 : 63.48);
                Tail[Side].Check(S*65.86,67.80);
                const auto Mount=PosadkaSamara::FogPosition(Id,Style);
                assert(PosadkaSamara::HasFog(Id,Style) && Near(Mount.Y,42.4) && Near(Mount.Z,29.45));
                Fog[Side].Check(S*42.444,29.375);
                continue;
            }
            Front[Side].Check(S*(Ten ? 54.17 : 46.08),Ten ? 65.23 : 62.66);
            Tail[Side].Check(S*(Ten ? 69.19 : Sedan ? 56.63 : 50.35),Wagon ? 66.50 : Ten ? 61. : Sedan ? 67.24 : 70.36);
            Front[Side].Check(S*Layout.Light.Y,Layout.Light.Z);
            Tail[Side].Check(S*Layout.Tail.Y,Layout.Tail.Z);
            const auto Mount=PosadkaSamara::FogPosition(Id,Style);
            assert(PosadkaSamara::HasFog(Id,Style)==(Ten || Style==1));
            if (Ten || Style==1) Fog[Side].Check(S*Mount.Y,Mount.Z);
            else assert(!Fog[Side].Area);
        }
        if (Priora)
        {
            assert(RearGlassPanel.Low==0. && RearGlassPanel.High==0.);
            // Внутренняя полка не должна прорезать боковину под стойкой.
            assert(Parcel.Low< -72. && Parcel.Low> -73. && Parcel.High>72. && Parcel.High<73.);
            assert(Near(PlateX.Low,-209.13) && Near(PlateX.High,-209.13));
            assert(Near(PlateY.Size(),52.) && Near(PlateZ.Low,63.21) && Near(PlateZ.High,74.41));
            assert(GlassEdges[0]>8500 && GlassEdges[1]>9900);
            assert(WorstBend[0]<.75 && WorstBend[1]<.3);
        }
        if (Hatch)
        {
            // На каркасе после снятия пятой двери остаются только боковые стёкла.
            assert(RearGlassPanel.Low==14 && RearGlassPanel.High==14);
            assert(Near(GlassX.Low,-180.07) && Near(GlassX.High,-123.06));
            assert(Near(GlassZ.Low,102.18) && Near(GlassZ.High,137.82));
            assert(Near(GlassY.Size(),139.) && Near(GlassY.High,-GlassY.Low));
            assert(Quarter[0].Size()>82. && Near(Quarter[0].Size(),Quarter[1].Size()));
        }
        if (Wagon)
        {
            assert(!PlateBlocked && Near(PlateX.Low,-205.) && Near(PlateX.High,-205.));
            assert(Near(PlateY.Size(),52.) && Near(PlateZ.Low,47.79) && Near(PlateZ.High,58.99));
            assert(RearGlassPanel.Low==14 && RearGlassPanel.High==14);
            assert(Near(GlassX.Low,-201.55) && Near(GlassX.High,-167.89));
            assert(Near(GlassZ.Low,98.92) && Near(GlassZ.High,137.65));
            assert(Near(GlassY.Size(),127.8) && Near(GlassY.High,-GlassY.Low));
            assert(Quarter[0].Size()>67. && Near(Quarter[0].Size(),Quarter[1].Size()));
        }
        // Стоп-сигнал спойлера учитывается отдельно от двух задних блоков.
        if (Ten && !Hatch && !Wagon) assert(!Brake.Area && Stop.Low>Stop.High);
        else
        {
            Brake.Check(0.,Wagon ? 138.27 : Hatch ? 116.32 : Sedan ? 102.945 : 104.52);
            const double Half=Wagon ? 12.1 : Sedan ? 12.6 : 12.73;
            assert(Near(Stop.Low,-Half) && Near(Stop.High,Half));
        }
        assert(Defects==0);
    }
};
}

// Можно передать только штатный кузов или все три каталога в порядке
// 000, 111, 222. У --paired к трём деталям обвеса добавляется сменная пара фар.
int main(int argc,char** argv)
{
    const bool Priora=argc>1 && std::string(argv[1])=="--priora";
    const bool Ten=argc>1 && std::string(argv[1])=="--ten";
    const bool Hatch=argc>1 && std::string(argv[1])=="--twelve";
    const bool Wagon=argc>1 && std::string(argv[1])=="--eleven";
    if (Priora || Ten || Hatch || Wagon) { ++argv; --argc; }
    const bool Paired=argc>1 && std::string(argv[1])=="--paired";
    if (Paired)
    {
        assert((Priora || Ten || Hatch || Wagon) && argc==5);
        ++argv;
        --argc;
    }
    assert(argc==2 || argc==4);
    const bool Sedan=std::filesystem::exists(std::filesystem::path(argv[1])/"partner_0.p35");
    const std::string Prefix=Sedan ? "partner_" : "torp_";
    Model Cars[3];
    for (int Panel=0;Panel<15;++Panel)
    {
        std::vector<std::uint8_t> Files[3];
        for (int Style=0;Style<argc-1;++Style)
        {
            const auto File=std::filesystem::path(argv[Style+1])/(Prefix+std::to_string(Panel)+".p35");
            std::ifstream In(File,std::ios::binary);
            assert(In);
            auto& Bytes=Files[Style];
            Bytes.assign(std::istreambuf_iterator<char>(In),{});
            for (int Old=0;Old<Style;++Old)
                assert((Bytes!=Files[Old])==(PosadkaSamara::ForPanel(Panel)!=nullptr ||
                    (Paired && (Panel==5 || Panel==6 || (Priora && Panel==14)))));
            std::vector<FSection> Parts;
            assert(!Parse(Bytes,Parts));
            for (const auto& Part:Parts) Cars[Style].Section(Panel,Part);
        }
    }
    for (int Style=0;Style<argc-1;++Style) Cars[Style].Check(Style,Priora ? PosadkaLineup::Priora : Wagon ? PosadkaLineup::Eleven : Hatch ? PosadkaLineup::Twelve : Ten ? PosadkaLineup::Ten : Sedan ? PosadkaLineup::Fifteen : PosadkaLineup::Torp);
}
