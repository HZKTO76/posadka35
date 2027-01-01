// Контроль видеоряда бокса вместе с часами аудио. Отсчёты и пороги в мс.
#include "PosadkaBogScreen.h"
#include "PosadkaSummitStage.h"
#include "PosadkaPlayout.h"
#include <cassert>
#include <cstdio>

int main()
{
    namespace X=PosadkaSummit;
    namespace B=PosadkaBog;
    struct Prop {PosadkaFirst::Point P;};
    int Tris=0;
    for (int J=0;J<B::Count;++J)
    {
        const auto Mesh=B::Part(J);
        assert(!Mesh.Vertices.empty() && !Mesh.Indices.empty() && Mesh.Indices.size()%3==0);
        for (auto K:Mesh.Indices) assert(K<Mesh.Vertices.size());
        Tris+=int(Mesh.Indices.size()/3);
        if (J<B::Background) continue;
        for (const auto& Vertex:Mesh.Vertices)
        {
            const auto* P=Vertex.Position;
            assert(P[0]<26.f && P[0]>25.8f && std::abs(P[1])+(J==B::Needle ? 24.:0.)<26.65);
            assert(P[2]>100.f && P[2]<130.f && Vertex.Normal[0]==-1.f);
        }
    }
    std::puts("hz,cue,frames,total_triangles,max_parts,move_mm,play_ms,save_ms,roma_ms,case_ms");
    for (int Hz:{30,60,120}) for (int Id=41;Id<=44;++Id)
    {
        X::Take V;
        V.DealMade=true;V.Pick=1;V.Feed=Id>41;V.Known=Id>=43;V.Protocol=Id==44;
        V.Cut(X::Phase::Stairs);
        assert(X::Pieces(V)==X::Splash+PosadkaTape::Count);
        for (int J=0;J<B::Count;++J) assert(!X::Visible(V,X::Splash+J));
        V.T=9.-1./Hz;
        assert(V.Advance(1./Hz,0,false,false) && V.AtBog() && V.Cue()==Id);
        PosadkaPlayout::Tail Tail;
        Tail.Arm(V.Duration());
        int Frame=0,Peak=0,Last=0,Times[]{-1,-1,-1,-1};
        double Max=0.,Y=-25.;
        for (;;)
        {
            const int Ms=int(std::lround(V.BogTime()*1000.));
            const int Cut=X::Camera(V).Cut;
            assert(Cut>=1119 && Cut<=1121 && (!Last || Cut==Last || Cut==Last+1));
            Last=Cut;
            int Parts=0;
            for (int I=0;I<X::Pieces(V);++I)
            {
                if (!X::Visible(V,I)) continue;
                const int J=I-X::Splash;
                assert(J>=0 && J<B::Count);
                ++Parts;
                if (J>=B::Playing && Times[J-B::Playing]<0) Times[J-B::Playing]=Ms;
                if (J==B::Needle)
                {
                    const auto P=B::Motion<Prop>(V,J).P;
                    assert(P.Y>=-24. && P.Y<=24. && P.Y>Y && X::Moves(V,I));
                    Y=P.Y;
                }
                if (J==B::Driver) Max=std::max(Max,10.*std::abs(B::Motion<Prop>(V,J).P.X));
            }
            assert(B::Visible(V,B::Offline)==!V.Feed && B::Visible(V,B::Track)==V.Feed);
            assert(B::Visible(V,B::Needle)==(V.Feed && Ms>=500 && Ms<4800));
            assert(B::Visible(V,B::Playing)==B::Visible(V,B::Needle));
            assert(B::Visible(V,B::Stored)==(Id>=42 && Ms>=4800));
            assert(B::Visible(V,B::Read)==(Id>=43 && Ms>=5100));
            assert(B::Visible(V,B::Sent)==(Id>=44 && Ms>=5500));
            Peak=std::max(Peak,Parts);
            if (V.Now==X::Phase::LastFrame) break;
            V.Advance(Tail.Step(V.T,1.f/Hz),0,true,false);
            ++Frame;
            assert(Frame<7*Hz && V.AtBog());
        }
        assert(Last==1121 && Frame==6*Hz+int(std::ceil(.08*Hz)));
        assert(Max<=1.8 && (V.Feed ? Max>.5:Max==0.));
        std::printf("%d,%d,%d,%d,%d,%.3f,%d,%d,%d,%d\n",Hz,Id,Frame,Tris,Peak,Max,Times[0],Times[1],Times[2],Times[3]);
    }
}
