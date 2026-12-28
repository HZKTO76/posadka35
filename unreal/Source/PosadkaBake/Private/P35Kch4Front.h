// Front of the Kch4-276 memorial. Units in mm above the plinth.
// X to the right in the front elevation, T towards the coupler.
// Measurements and design estimates are separated in Kch4Mechanism.md.
#pragma once
#include "P35Mesh.h"
#include <numbers>
#include <algorithm>

namespace PosadkaBake::KharovskLocomotive::Front
{
constexpr double Pi=std::numbers::pi;
struct Point
{
    double X,T,Z;
    Point operator+(Point P) const {return {X+P.X,T+P.T,Z+P.Z};}
    Point operator-(Point P) const {return {X-P.X,T-P.T,Z-P.Z};}
    Point operator*(double A) const {return {X*A,T*A,Z*A};}
    double Length() const {return std::hypot(X,T,Z);}
    Point Cross(Point Q) const {return {T*Q.Z-Z*Q.T,Z*Q.X-X*Q.Z,X*Q.T-T*Q.X};}
    Point Unit() const {return *this*(1./Length());}
};
struct Paint {uint8_t R,G,B;};
constexpr Paint Red{150,5,8},White{199,196,181},Rim{164,4,7},Black{10,11,12},Iron{24,25,27},
                Yellow{184,119,24},Steel{63,60,53},Edge{36,34,32};
constexpr Point Right{1,0,0},Up{0,0,1},Out{0,1,0},Box{0,0,1900};
constexpr unsigned Sides=80;
struct Writer
{
    std::vector<FVertex>& V;
    std::vector<uint32_t>& I;
    const double C=std::cos(Pi-3.131),S=std::sin(Pi-3.131);
    uint32_t Put(Point P,Point N,double U,double W,Paint Colour)
    {
        V.push_back({{float(7630.+.1*(-C*P.X+S*P.T)),float(7240.+.1*(-S*P.X-C*P.T)),
                      float(180.13241+.1*P.Z)},
                     {float(-C*N.X+S*N.T),float(-S*N.X-C*N.T),float(N.Z)},
                     {float(.001*U),float(.001*W)},{Colour.R,Colour.G,Colour.B,255}});
        return uint32_t(V.size()-1);
    }
    void Quad(uint32_t A,uint32_t B,uint32_t D,uint32_t E)
    {
        I.insert(I.end(),{A,B,D,A,D,E});
    }
    void Flat(Point A,Point B,Point D,Point E,Paint Colour)
    {
        const Point N=(D-A).Cross(B-A).Unit();
        const double U=(B-A).Length(),W=(E-A).Length();
        const auto K=Put(A,N,0,0,Colour);
        Put(B,N,U,0,Colour);Put(D,N,U,W,Colour);Put(E,N,0,W,Colour);
        Quad(K,K+1,K+2,K+3);
    }
    // Lathe a single strip with continuous radial normals. Axial coordinate
    // is measured from O, and R1=0 closes the end with a fan.
    void Turn(Point O,Point D,Point U,double H0,double R0,double H1,double R1,Paint Colour,unsigned Count)
    {
        const Point W=U.Cross(D);
        const double A=H1-H0,B=R0-R1,L=std::hypot(A,B);
        const auto Start=uint32_t(V.size());
        for (unsigned J=0;J<=Count;++J)
        {
            const double Phi=2.*Pi*J/Count;
            const Point Q=U*std::sin(Phi)+W*std::cos(Phi);
            const Point N=(Q*A+D*B)*(1./L);
            Put(O+D*H0+Q*R0,N,Phi*R0,0,Colour);
            if (R1>0.)
            {
                Put(O+D*H1+Q*R1,N,Phi*R0,L,Colour);
                if (J) {const uint32_t K=Start+2*J;Quad(K-2,K-1,K+1,K);}
            }
        }
        if (!R1)
        {
            const auto Id=Put(O+D*H1,D,Pi*R0,L,Colour);
            for (unsigned J=0;J<Count;++J) I.insert(I.end(),{Start+J,Id,Start+J+1});
        }
    }
    void Plate(Point P,double R,double Depth,Paint Colour,unsigned Count=16)
    {
        Turn(P,Out,Right,0,R,Depth,R,Colour,Count);
        Turn(P,Out,Right,Depth,R,Depth,0,Colour,Count);
    }

    // Extrude a convex outline, or one star-shaped about O, in the XZ plane.
    // The back lies on the supporting plate unless both faces are requested.
    void Pad(Point O,std::span<const Point> Path,double Depth,Paint Colour,bool Back=false,bool Top=true)
    {
        for (size_t J=0;J<Path.size();++J)
        {
            const Point P=Path[J],Q=Path[(J+1)%Path.size()];
            const Point A=O+P,B=O+Q,H=Out*Depth;
            Flat(A,A+H,B+H,B,Colour);
            for (unsigned K=Top ? 0u : 1u;K<=(Back ? 1u : 0u);++K)
            {
                const Point N=Out*(K ? -1. : 1.),T=H*(K ? 0. : 1.);
                const uint32_t Base=Put(O+T,N,0,0,Colour);
                Put(A+T,N,P.X,P.Z,Colour);
                Put(B+T,N,Q.X,Q.Z,Colour);
                I.insert(I.end(),{Base,Base+2-K,Base+1+K});
            }
        }
    }
    void Strap(Point O,double Angle,double X,double Z,double H,Paint Colour,bool Back=false,bool Top=true)
    {
        const Point A=Right*std::cos(Angle)-Up*std::sin(Angle);
        const Point B=Right*std::sin(Angle)+Up*std::cos(Angle);
        const double F=4.;
        const Point Path[]={A*(X-F)+B*Z,A*X+B*(Z-F),A*X-B*(Z-F),A*(X-F)-B*Z,
                            A*(F-X)-B*Z,A*(-X)+B*(F-Z),A*(-X)+B*(Z-F),A*(F-X)+B*Z};
        Pad(O,Path,H,Colour,Back,Top);
    }
    void Cover()
    {
        auto Strip=[&](double A,double B,double D,double E,Paint Tint)
        {
            Turn(Box,Out,Right,A,B,D,E,Tint,Sides);
        };
        // Outer red annulus, paint roll, gasket, pressed door.
        Strip(3698,660,3710,658,Rim);
        Strip(3710,658,3715,651,Red);
        Strip(3715,651,3715,561,Rim);
        Strip(3715,561,3715,550,Black);
        Strip(3715,550,3723,545,White);
        Strip(3723,545,3728,529,White);
        Strip(3728,529,3728,0,White);
        Point Star[10];
        for (int J=0;J<10;++J)
        {
            const double A=J*Pi/5,R=J%2 ? 148. : 370.;
            Star[J]={R*std::sin(A),0,R*std::cos(A)};
        }
        Pad(Box+Point{0,3728,95},Star,7,Red);
        for (int J=0;J<8;++J)
        {
            if (J==6) continue;
            const double A=(J*45.+2.5)*Pi/180.;
            const Point R{std::sin(A),0,std::cos(A)};
            // A short base stands on the outer flat, bridging the seal.
            Strap(Box+R*604+Out*3715,A,19,30,16,Steel,false,false);
            Strap(Box+R*596+Out*3731,A,24,68,14,White,true);
            Plate(Box+R*607+Out*3745,11,9,Iron,6);
        }
        for (double Z:{-245.,254.})
        {
            Strap(Box+Point{385,3728,Z},0.,60,26,17,White);
            Plate(Box+Point{390,3745,Z},10,6,Steel,8);
        }
        // Bent grab handle, touching its two circular seats.
        for (double Z:{-120.,155.})
        {
            Plate(Box+Point{-409,3728,Z},22,7,White);
            Plate(Box+Point{-409,3735,Z},11,42,Steel);
        }
        Turn(Box+Point{-409,3788,0},Up,Right*(-1.),-131,11,166,11,White,16);
    }

    void Drum(double T,double Base,double R,double Top,double Lip,Paint Colour)
    {
        const Point O{0,T,0};
        const Point X=Right*(-1.);
        // The foot follows the crown of the barrel rather than starting
        // as a floating horizontal disc on a round surface.
        const auto Start=uint32_t(V.size());
        constexpr unsigned N=40;
        // Clip each chord of the foot at every longitudinal seam
        // of the shell so the whole lower edge lies on a shell face.
        for (unsigned J=0;J<N;++J)
        {
            const auto At=[&](unsigned K) -> Point
            {
                const double A=2.*Pi*K/N;
                return {-R*std::sin(A),R*std::cos(A),0};
            };
            const Point A=At(J),B=At(J+1);
            std::vector<double> Cuts{0.};
            for (int L=-int(Sides)/4;L<=int(Sides)/4;++L)
            {
                const double Q=(Base*std::sin(2.*Pi*L/Sides)-A.X)/(B.X-A.X);
                if (Q>1.e-5 && Q<1.-1.e-5) Cuts.push_back(Q);
            }
            if (J+1==N) Cuts.push_back(1.);
            std::sort(Cuts.begin(),Cuts.end());
            for (double Q:Cuts)
            {
                const Point P=A+(B-A)*Q;
                const double Arc=std::asin(std::abs(P.X)/Base)*Sides/(2.*Pi);
                const double Mid=(std::floor(Arc)+.5)*2.*Pi/Sides;
                const double Z=Box.Z+(Base*std::cos(Pi/Sides)-std::abs(P.X)*std::sin(Mid))/std::cos(Mid);
                const double U=2.*Pi*(J+Q)*R/N;
                const auto K=Put(O+P+Up*Z,P.Unit(),U,0,Black);
                Put(O+P+Up*(Box.Z+Base+38),P.Unit(),U,Box.Z+Base+38-Z,Black);
                if (K!=Start) Quad(K-2,K-1,K+1,K);
            }
        }
        Turn(O,Up,X,Box.Z+Base+38,R,Box.Z+Base+54,R-18,Iron,N);
        Turn(O,Up,X,Box.Z+Base+54,R-18,Top-25,Lip,Colour,N);
        Turn(O,Up,X,Top-25,Lip,Top-20,Lip+6,Edge,N);
        Turn(O,Up,X,Top-20,Lip+6,Top-5,Lip+6,Iron,N);
        Turn(O,Up,X,Top-5,Lip+6,Top,Lip,Edge,N);
        if (T>2900.)
        {
            Turn(O,Up,X,Top,Lip,Top,Lip-20,Iron,N);
            Turn(O,Up,X,Top,Lip-20,Top-170,Lip-20,Black,N);
            Turn(O,Up,X,Top-170,Lip-20,Top-170,0,{3,3,4},N);
        }
        else Turn(O,Up,X,Top,Lip,Top,0,Iron,N);
    }
    // Match the 80-sided shell along a saddle instead of hiding a
    // rectangular support deep inside it. The bottom rests on the frame.
    void Saddle(double T,double R)
    {
        const auto At=[&](int J,double D,bool Bottom)
        {
            const double A=2.*Pi*J/Sides;
            return Point{R*std::sin(A),T+D,Bottom ? 810. : Box.Z-R*std::cos(A)};
        };
        for (int J=-8;J<8;++J)
        {
            Flat(At(J,50,true),At(J+1,50,true),At(J+1,50,false),At(J,50,false),Black);
            Flat(At(J+1,-50,true),At(J,-50,true),At(J,-50,false),At(J+1,-50,false),Iron);
        }
        for (int K:{-1,1})
        {
            const int J=8*K;
            Flat(At(J,50*K,true),At(J,-50*K,true),At(J,-50*K,false),At(J,50*K,false),Black);
        }
    }
    // Side decks, stanchions and insulated lines. Their outer width
    // follows the ledges visible either side of the smokebox in 2005.
    void Decks()
    {
        for (double D:{-1.,1.})
        {
            const Point O{764*D,-1150,1530};
            const Point Ledge[]={{-136,0,17},{136,0,17},{136,0,-17},{-136,0,-17}};
            Pad(O,Ledge,4810,Iron);
            // Four open vertical faces. The cylinder block under the front
            // post stands 10 mm above the top surface of the frame.
            const auto Post=[&](Point At,double X,double Y,double Height)
            {
                const Point Foot[]={{-X,-Y,0},{X,-Y,0},{X,Y,0},{-X,Y,0}};
                for (int J=0;J<4;++J)
                {
                    const Point A=At+Foot[J],B=At+Foot[(J+1)%4];
                    Flat(A,A+Up*Height,B+Up*Height,B,Black);
                }
            };
            for (double T:{-570.,1240.,2550.,3520.})
            {
                const double Z=T>2900. ? 820. : 810.;
                Post({734*D,T+28,Z},25,28,1513.-Z);
            }
            for (double End:{530.,2050.,3630.,4600.})
            {
                const Point Foot{680*D,-1150.+End+17.,1547};
                Post(Foot,8,11,558);
                Flat(Foot+Point{-8,-11,558},Foot+Point{-8,11,558},
                     Foot+Point{8,11,558},Foot+Point{8,-11,558},Steel);
                for (double H:{356.,558.})
                {
                    const Point Peg{688*D,Foot.T,O.Z+H};
                    const Point Across=Right*D;
                    // End the peg on the chord halfway between two
                    // vertices of the sleeve, not inside the metal.
                    const double A=Pi/16.;
                    const Point Axis=(Across*std::cos(A)+Up*std::sin(A));
                    const Point Centre=Peg+Across*37.-Axis*(22.*std::cos(A));
                    const Point Tip=Centre+Up*(3.)-Across*(3.*std::tan(A));
                    const Point Low=Centre-Up*(3.)+Across*(3.*std::tan(A));
                    const Point A0=Peg+Up*(Tip.Z-Peg.Z),B0=Peg+Up*(Low.Z-Peg.Z);
                    const Point P[]={A0,Tip,Low,B0};
                    for (int J=0;J<4;J+=2)
                    {
                        const Point L=P[J],R=P[J+1];
                        Flat(L+Out*(7*D),R+Out*(7*D),R-Out*(7*D),L-Out*(7*D),Steel);
                    }
                    for (double K:{-1.,1.})
                    {
                        const Point Offset=Out*(K*7.);
                        if (D*K>0.) Flat(A0+Offset,B0+Offset,Low+Offset,Tip+Offset,Steel);
                        else Flat(A0+Offset,Tip+Offset,Low+Offset,B0+Offset,Steel);
                    }
                }
            }
            for (double H:{356.,558.})
            {
                const Point Axis=O+Up*H-Right*(D*39.);
                double T=0.;
                for (double End:{530.,2050.,3630.,4600.})
                {
                    Turn(Axis,Out,Right,T,16,End,16,Iron,16);
                    Turn(Axis,Out,Right,End,16,End,22,Steel,16);
                    Turn(Axis,Out,Right,End,22,End+34,22,Edge,16);
                    Turn(Axis,Out,Right,End+34,22,End+34,16,Iron,16);
                    T=End+34;
                }
                Turn(Axis,Out,Right,T,16,4720,16,Iron,16);
                Turn(Axis,Out,Right,4720,16,4720,0,Steel,16);
            }
        }
    }
    void Boiler()
    {
        auto Strip=[&](double A,double B,double D,double E,Paint Tint)
        {
            Turn(Box,Out,Right,A,B,D,E,Tint,Sides);
        };
        double T=-1150.;
        for (double Band:{-620.,830.,2180.})
        {
            Strip(T,620,Band-24,620,Black);
            Strip(Band-24,620,Band-18,628,Edge);
            Strip(Band-18,628,Band+18,628,Iron);
            Strip(Band+18,628,Band+24,620,Edge);
            T=Band+24;
        }
        Strip(T,620,2695,620,Black);
        Strip(2695,620,2695,648,Iron);
        Strip(2695,648,2707,660,Edge);
        Strip(2707,660,3698,660,{14,15,17});
        Decks();
        Saddle(3440,660);
        Saddle(2490,620);
        Saddle(1200,620);
        Saddle(-350,620);
        Drum(3195,660,189,3330,217,Black);
        Drum(1610,620,284,2894,260,Black);
        Drum(182,620,226,2830,211,Black);
    }
    // A vertical oval link. Alternate planes to let the next link
    // pass through the eye, with clearance between their inner radii.
    void Link(Point O,Point Horizontal)
    {
        constexpr unsigned Rings=24,N=10;
        const auto Start=uint32_t(V.size());
        const Point W=Horizontal.Cross(Up);
        for (unsigned J=0;J<=Rings;++J)
        {
            const double A=2.*Pi*J/Rings;
            const Point P=O+Horizontal*(35*std::cos(A))+Up*(57*std::sin(A));
            const Point R=(Horizontal*(57*std::cos(A))+Up*(35*std::sin(A))).Unit();
            for (unsigned K=0;K<=N;++K)
            {
                const double B=2.*Pi*K/N;
                const Point Normal=R*std::cos(B)+W*std::sin(B);
                Put(P+Normal*9,Normal,A*46,B*9,Iron);
                const auto Q=Start+J*(N+1)+K;
                if (J && K) Quad(Q-N-2,Q-N-1,Q,Q-1);
            }
        }
    }
    void Buffer()
    {
        // Fan centre lies above the two returns. Leave out the rear
        // surface in contact with the chassis (Z=650..810).
        const Point Shape[]={{708,0,141},{836,0,93},{836,0,-39},{607,0,-39},
            {578,0,-280},{-578,0,-280},{-607,0,-39},{-836,0,-39},{-836,0,93},{-708,0,141}};
        const Point O{0,3800,511};
        Pad(O+Up*55,Shape,146,Yellow);

        Flat(O+Point{836,0,16},O+Point{-836,0,16},O+Point{-836,0,139},O+Point{836,0,139},Yellow);
        Flat(O+Point{578,0,-225},O+Point{-578,0,-225},O+Point{-607,0,16},O+Point{607,0,16},Yellow);
        // Dark cross member above the yellow casting.
        const Point Tie[]={{-706,0,40},{706,0,40},{706,0,-62},{-706,0,-62}};
        Pad(O+Up*259,Tie,130,Black);
        const Point Centre=O+Out*146;
        for (double X:{-1.,1.})
        {
            Strap(Centre+Right*(X*421)-Up*139,0.,50,174,30,Yellow);
            const Point Leg=Centre+Right*(X*421);
            Flat(Leg+Point{-50,0,-225},Leg+Point{50,0,-225},Leg+Point{46,0,-313},Leg+Point{-46,0,-313},Yellow);
            for (double Z:{-248.,-74.})
                Plate(Centre+Point{421*X,30,Z},16,12,Steel,6);
            Plate(Centre+Point{515*X,0,102},44,26,Black);
            Plate(Centre+Point{515*X,26,102},25,28,Iron);
            Turn(Centre+Point{515*X,54,102},Out,Right,0,11,50,11,Steel,16);
            Turn(Centre+Point{515*X,104,102},Out,Right,0,11,0,24,Iron,16);
            Plate(Centre+Point{515*X,104,102},24,8,Iron);
            Link(Centre+Point{515*X,78,65.1},Right);
            Link(Centre+Point{515*X,78,-28.9},Out);
            Link(Centre+Point{515*X,78,-122.9},Right);
        }
        const Point Head=Centre+Up*55;
        Turn(Head,Out,Right,0,152,99,152,Black,48);
        Turn(Head,Out,Right,99,152,114,168,Iron,48);
        Turn(Head,Out,Right,114,168,139,168,Black,48);
        Turn(Head,Out,Right,139,168,155,154,Iron,48);
        Turn(Head,Out,Right,155,154,155,0,Black,48);
    }
};

inline bool Build(uint32_t Section,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    if (Section!=6 && Section!=10) return true;
    const bool Door=Section==6;
    if (I.size()<3*(Door ? 10078u : 2432u)) return false;
    std::vector<uint32_t> Kept,Map(V.size(),UINT32_MAX);
    std::vector<FVertex> New;
    for (size_t J=0;J<I.size();++J)
    {
        const size_t F=J/3;
        if (Door ? ((F>=10034 && F<10036) || (F>=10062 && F<10078)) :
            ((F>=962 && F<1046) || (F>=1058 && F<1154) || (F>=2422 && F<2432))) continue;
        const uint32_t K=I[J];
        if (Map[K]==UINT32_MAX)
        {
            Map[K]=uint32_t(New.size());
            New.push_back(V[K]);
        }
        Kept.push_back(Map[K]);
    }
    V.swap(New);
    I.swap(Kept);
    Writer W{V,I};
    if (Door) {W.Cover();W.Buffer();}
    else W.Boiler();
    return true;
}
}
