// UtugButtons DATA UTUG [--measure]. Та же походка, руление и 14 планов №37, что в UtugSeam.
// В каждой позе проверяем ткань, обе пуговицы и все дубли по швам UV.
#define P35_SEAM_LIBRARY
#include "UtugSeam.cpp"

namespace
{
struct Buttons
{
    using Face=Suit::Face;
    using Triangle=Suit::Triangle;
    struct Pair {int A,B;float Rest;};
    struct Box
    {
        Vec Lo,Hi;
        bool Overlap(const Box& B) const
        {
            return Lo.X<=B.Hi.X && Lo.Y<=B.Hi.Y && Lo.Z<=B.Hi.Z &&
                   B.Lo.X<=Hi.X && B.Lo.Y<=Hi.Y && B.Lo.Z<=Hi.Z;
        }
    };
    struct Patch { Face F; int Layer; Box Bounds; };
    Suit& Mesh;
    std::vector<Patch> Parts;
    std::vector<int> Disk[2],Weld;
    std::vector<Pair> Pairs[2];
    int Probes=0,Frames=0,CapHits=0,SelfHits=0,Flips=0,BackHits=0,ClothHits=0,Pierced=0;
    std::map<std::pair<int,int>,int> Hits;
    float Error[2]{},Separation=1.e6f;

    // Индексы всей сетки Body, включая разрезы UV вдали от основной группы.
    static int Which(int I)
    {
        if ((I>=6985 && I<=7129) || I==13712) return 0;
        if ((I>=7130 && I<=7275) || (I>=13713 && I<=13715)) return 1;
        return -1;
    }
    explicit Buttons(Suit& M):Mesh(M),Weld(M.Points.size(),-1)
    {
        const auto& V=M.Cloth.Rest;
        // Крышки — отдельные связные области до сварки UV. Не определять
        // их принадлежность по положению в движении или цвету материала.
        std::vector<bool> Cap(V.size());
        Cap[6985]=Cap[7182]=true;
        bool Again=true;
        while (Again)
        {
            Again=false;
            for (const auto& F:M.Faces)
                if (Cap[F.A] || Cap[F.B] || Cap[F.C])
                    for (int K:{F.A,F.B,F.C})
                        if (!Cap[K]) {Cap[K]=true;Again=true;}
        }
        if (std::count(Cap.begin(),Cap.end(),true)!=157) throw std::runtime_error("Button cap topology");
        std::map<std::array<float,3>,int> Nodes;
        for (int I=6985;I<13738;++I)
        {
            const auto At=V[I].P;
            Weld[I]=Nodes.emplace(std::array<float,3>{At.X,At.Y,At.Z},I).first->second;
            if (Which(I)>=0) Disk[Which(I)].push_back(I);
        }
        for (int D:{0,1})
            for (int A:Disk[D]) for (int B:Disk[D]) if (A<B)
                Pairs[D].push_back({A,B,1000.f*std::sqrt((V[A].P+V[B].P*(-1)).Size2())});
        int Count[4]{};
        for (auto F:M.Faces)
        {
            const int D=Which(F.A);
            if (D!=Which(F.B) || D!=Which(F.C)) throw std::runtime_error("Mixed button");
            const int L=D<0 ? -1:2*D+int(Cap[F.A]);
            if (L>=0) ++Count[L];
            Parts.push_back({F,L,{}});
        }
        if (Count[0]!=75 || Count[1]!=145 || Count[2]!=109 || Count[3]!=119)
            throw std::runtime_error("Unexpected button triangles");
    }
    void Check(const float* Bones,bool Probe=true,int=0)
    {
        Probes+=Probe;
        ++Frames;
        auto& X=Mesh.Points;
        auto& N=Mesh.Normals;
        R::Skin(Mesh.Cloth,Bones,0.f,[&](size_t I,Vec At,Vec Normal,Vec)
        {
            if (!At.Valid(300.f) || !Normal.Valid(1.01f)) throw std::runtime_error("Invalid vertex");
            X[I]=At; N[I]=Normal;
        });
        Vec Center[2]{};
        for (int D:{0,1})
        {
            for (int A:Disk[D]) Center[D]=Center[D]+X[A]*(1.f/float(Disk[D].size()));
            for (auto Q:Pairs[D])
            {
                const float Current=10.f*std::sqrt((X[Q.A]+X[Q.B]*(-1)).Size2());
                Error[D]=std::max(Error[D],std::abs(Current-Q.Rest));
            }
        }
        // Непересекающиеся интервалы проекций отделяют даже копланарные крышки.
        const Vec Axis=(Center[1]+Center[0]*(-1)).Unit();
        float Top=-1.e6f,Bottom=1.e6f;
        for (int I:Disk[0]) Top=std::max(Top,X[I].Dot(Axis));
        for (int I:Disk[1]) Bottom=std::min(Bottom,X[I].Dot(Axis));
        Separation=std::min(Separation,10.f*(Bottom-Top));

        int Turned=0,Cap=0,Back=0,Self=0,Fabric=0;
        const auto Tri=[&](const Face& F){return Triangle{X[F.A],X[F.B],X[F.C]};};
        for (auto& S:Parts)
        {
            const auto& F=S.F;
            const auto [A,B,C]=Tri(F);
            S.Bounds={{std::min({A.X,B.X,C.X}),std::min({A.Y,B.Y,C.Y}),std::min({A.Z,B.Z,C.Z})},
                      {std::max({A.X,B.X,C.X}),std::max({A.Y,B.Y,C.Y}),std::max({A.Z,B.Z,C.Z})}};
            if (S.Layer>=0 && Cross(B+A*(-1),C+A*(-1)).Dot(N[F.A]+N[F.B]+N[F.C])>=0.f) ++Turned;
        }
        std::sort(Parts.begin(),Parts.end(),[](auto& A,auto& B){return A.Bounds.Lo.X<B.Bounds.Lo.X;});
        for (auto I=Parts.begin();I!=Parts.end();++I)
            for (auto J=I+1;J!=Parts.end() && J->Bounds.Lo.X<=I->Bounds.Hi.X;++J)
            {
                if (!I->Bounds.Overlap(J->Bounds)) continue;
                const bool BothCloth=I->Layer<0 && J->Layer<0;
                const bool Inside=I->Layer>=0 && J->Layer>=0;
                if (Inside || BothCloth)
                {
                    const auto& A=I->F;
                    const auto& B=J->F;
                    const auto Shared=[&](int K)
                    {
                        return Weld[K]==Weld[B.A] || Weld[K]==Weld[B.B] || Weld[K]==Weld[B.C];
                    };
                    if (Shared(A.A) || Shared(A.B) || Shared(A.C)) continue;
                }
                if (!Suit::Pierce(Tri(I->F),Tri(J->F))) continue;
                if (BothCloth)
                {
                    ++Fabric;
                    ++Hits[std::minmax(I->F.Id,J->F.Id)];
                }
                else if (Inside) ++Self;
                else if (std::max(I->Layer,J->Layer)%2) ++Cap;
                else ++Back; // Тыльная сторона пришита к ткани.
            }
        ClothHits=std::max(ClothHits,Fabric);
        Pierced+=Fabric>0;
        Flips=std::max(Flips,Turned);
        CapHits=std::max(CapHits,Cap);
        BackHits=std::max(BackHits,Back);
        SelfHits=std::max(SelfHits,Self);
    }
    bool Report(int Hz,const char* Name,bool Measure) const
    {
        if (Measure && Pierced)
        {
            std::fprintf(stderr,"%d %s",Hz,Name);
            for (auto [Ids,N]:Hits) std::fprintf(stderr," %d/%d:%d",Ids.first,Ids.second,N);
            std::fputc('\n',stderr);
        }
        std::printf("%d,%s,%d,%.6f,%.6f,%d,%d,%d,%d,%.4f,%d,%d\n",Hz,Name,Frames,Error[0],Error[1],Flips,
                    CapHits,SelfHits,BackHits,Separation,Pierced,ClothHits);
        return Frames>0 && std::max(Error[0],Error[1])<.002f && Separation>0.f &&
               !Flips && !CapHits && !SelfHits && !Pierced;
    }
};
}

int main(int argc,char** argv)
{
    const bool Measure=argc==4 && std::string_view(argv[3])=="--measure";
    if (argc!=3 && !Measure) return 2;
    Library G;
    R::Model Pilot;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    if (!G.SupportsFootIK()) return 2;
    Suit Mesh(Pilot,true);
    std::puts("hz,phase,frames,lower_error_mm,upper_error_mm,max_flips,max_cap_pairs,max_self_pairs,max_back_pairs,min_axis_gap_mm,cloth_frames,max_cloth_pairs");
    return RunSeam<Buttons>(Mesh,G,Pilot,Measure);
}
