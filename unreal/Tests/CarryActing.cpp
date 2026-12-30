// Tests/CarryActing.sh supplies the stage code and simulated UE services.
#include "CarryStage/Mimic.h"
#include "KrosPortrait.inl"
#include <iomanip>

namespace
{
using namespace PosadkaRig;
namespace Acting=PosadkaCarry::Acting;
using Skeleton=std::array<float,27*12>;

struct Actor
{
    FKrosPortrait Cast;
    UProceduralMeshComponent Mesh;
    bool Witness;

    explicit Actor(bool Utug) : Witness(Utug) { assert(Cast.Prepare(&Mesh,Witness)); }
    float Clock(float T) const { return Witness ? T : T+Acting::FriendOffset; }
    void Show(float T) { assert(Cast.Show(&Mesh,Witness,Clock(T),false)); }

    Skeleton Original(float Time) const
    {
        Skeleton Bones{};
        std::copy_n(Cast.Bones,Bones.size(),Bones.data());
        Cast.Model.Gaze(Bones.data(),Clock(Time),2,!Witness);
        if (!Witness) assert(PosadkaCarry::Look(Cast.Model,Bones.data()));
        return Bones;
    }

    float Error(const float* Bones) const
    {
        float Sum=0;
        const auto& Rig=Cast.Model;
        for (int I=0;I<2;++I)
        {
            const auto& Globe=Rig.Parts[Eyes].Rest;
            const auto& V=Globe[I*(Globe.size()/2)];
            const auto Eye=Bone(Bones,V);
            const auto Centre=Rig.Centers[I];
            const auto Live=Eye.Point(Centre);
            const auto Pivot=Witness ? PosadkaCarry::Step::Read(Bones,4).Point(Centre) : Centre;
            assert((Live+Pivot*(-1)).Size2()<1.e-12f);
            const auto F=Eye.Rotate({0,0,1}),R=Eye.Rotate({1,0,0}),U=Eye.Rotate({0,1,0});
            assert(std::abs(PosadkaCarry::Step::Cross(R,U).Dot(F)-1)<.00001f);
            const auto Aim=(Acting::Partner(Witness)+Live.UE(-100)).Unit();
            const auto Look=Eye.Rotate(V.P+Centre*(-1)).UE().Unit();
            Sum+=std::acos(std::clamp(Aim.Dot(Look),-1.f,1.f))*28.64788976f;
        }
        return Sum;
    }

    // Replace only the moving sections in the final key of the current pair.
    // Keep the original material, hair, suit, teeth and carry contact vertices.
    void Save(const fs::path& Dir,float Time,bool Previous) const
    {
        const auto Name=Witness ? "after-utug.bin" : "after-kasper.bin";
        fs::create_directories(Dir);
        const auto Dest=Dir/Name;
        fs::copy_file(carry/"Poses"/Name,Dest,fs::copy_options::overwrite_existing);
        std::fstream Out(Dest,std::ios::binary|std::ios::in|std::ios::out);
        char Magic[4];
        Out.read(Magic,4);
        assert(Out && !std::memcmp(Magic,"WALK",4));
        if (Witness)
        {
            auto Standing=Original(Time);
            assert(PosadkaCarry::At(Time).Apply(Standing.data()));
            Out.seekp(4);
            Skin(Cast.Model.Parts[Body],Standing.data(),0,[&](size_t Id,Vec P,Vec N,Vec)
            {
                const auto D=KrosVector(P)-Mesh.vertices[Body][Id];
                assert(FVector::DotProduct(D,D)<1.e-8);
                Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
                Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
            });
        }
        else Out.seekp(std::streamoff(4+24*Mesh.vertices[Body].size()));
        const auto Base=Original(Time);
        const auto* Bones=Previous ? Base.data() : Cast.Bones;
        const float T=Clock(Time);
        const float Lid=Previous ? (Witness ? Blink(T):PosadkaKasper::Blink(T)) : Cast.Closed;
        for (auto LayerId:{Face,Lashes,Eyes})
        {
            const auto& Part=Cast.Model.Parts[LayerId];
            Skin(Part,(Witness || LayerId==Eyes) ? Bones : nullptr,Lid,[&](size_t Id,Vec P,Vec N,Vec)
            {
                if (!Previous)
                {
                    const auto D=KrosVector(P)-Mesh.vertices[LayerId][Id];
                    assert(FVector::DotProduct(D,D)<1.e-8);
                }
                if (!Witness)
                {
                    P=PosadkaCarry::Place(P,true);
                    N=PosadkaCarry::Place(N,false);
                }
                Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
                Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
            });
        }
        assert(Out.flush());
    }
};

template<class Buffer>
void Same(const Buffer& A,const Buffer& B)
{
    assert(A.size()==B.size() && !std::memcmp(A.data(),B.data(),sizeof(A[0])*A.size()));
}

void CheckSmile(const Section& Original,bool Witness)
{
    auto FacePart=Original;
    Acting::Smile Patch;
    Patch.Prepare(FacePart,Witness);
    const auto Area=[](const Section& S,size_t K)
    {
        const auto P=[&](size_t I){return S.Rest[S.Index[K+I]].P;};
        return PosadkaCarry::Step::Cross(P(1)+P(0)*(-1),P(2)+P(0)*(-1));
    };
    for (int I=-10;I<=20;++I)
    {
        Patch.Apply(FacePart,I*.05f);
        for (const auto& Key:Original.Blink)
            assert((FacePart.Rest[Key.Id].P+Original.Rest[Key.Id].P*(-1)).Size2()==0);
        for (size_t J=0;J<Original.Rest.size();++J)
        {
            const auto& V=FacePart.Rest[J];
            if (Witness && std::abs(V.P.X)<=.020f)
                assert(!std::memcmp(&V,&Original.Rest[J],sizeof(V)));
            assert(std::abs(V.N.Dot(V.T))<.0011f && std::abs(V.N.Size2()-1.f)<.0011f);
        }
        for (size_t J=0;J<Original.Index.size();J+=3)
        {
            const auto Before=Area(Original,J);
            if (Before.Size2()>1.e-22f) assert(Area(FacePart,J).Dot(Before)>.70f*Before.Size2());
        }
    }
    Patch.Apply(FacePart,0);
    Same(Original.Rest,FacePart.Rest);
}

void Run(int Hz)
{
    Actor U(true),K(false);
    const auto Rest=U.Cast.Model.Parts[Face];
    const auto FriendRest=K.Cast.Model.Parts[Face];
    if (Hz==30)
    {
        CheckSmile(Rest,true);
        CheckSmile(FriendRest,false);
        // Guard against uncorrected portrait vertices and double neutralisation.
        TArray<uint8> Data;
        Model Base;
        assert(FFileHelper::LoadFileToArray(Data,"utug.rig") && Base.Load(Data.GetData(),Data.Num()));
        PosadkaFace::Patch Neutral;
        auto& Raw=Base.Parts[Face];
        Neutral.Prepare(Raw,true);
        assert(Neutral.Apply(Raw,0,0));
        Same(Raw.Rest,Rest.Rest);
        Same(Raw.Blink,Rest.Blink);
    }
    const auto Start=U.Mesh.vertices[Body];
    const auto FriendBody=K.Mesh.vertices[Body];
    U.Show(PosadkaCarry::WalkEnd);
    const auto Standing=U.Mesh.vertices[Body];
    const int Changes=U.Mesh.bodyUpdates;
    for (int Tick=9*Hz/2;Tick<12*Hz;++Tick)
    {
        const float T=float(Tick)/Hz;
        U.Show(T);
        K.Show(T);
        const float DeltaU=U.Error(U.Original(T).data())-U.Error(U.Cast.Bones);
        const float DeltaK=K.Error(K.Original(T).data())-K.Error(K.Cast.Bones);
        assert(DeltaU>=-.001f && DeltaK>=-.001f);
        if (T>=7.39f && T<=7.60f) assert(DeltaU==0 && DeltaK>13);
        if (T>=7.80f && T<=10.15f) assert(DeltaU>16 && DeltaK>13);
        if (T>=10.7f) assert(DeltaU==0 && DeltaK==0);
        if (Tick%(Hz/30)) continue;
        Same(U.Mesh.vertices[Body],Standing);
        Same(K.Mesh.vertices[Body],FriendBody);
        float Peak=0;
        for (size_t I=0;I<Rest.Rest.size();++I)
            Peak=std::max(Peak,std::abs(U.Cast.Model.Parts[Face].Rest[I].P.Y-Rest.Rest[I].P.Y)*1000.f);
        if (T>=8.56f && T<=9.33f) assert(Peak>2.6f && Peak<3.6f);
        float Reply=0;
        for (size_t I=0;I<FriendRest.Rest.size();++I)
            Reply=std::max(Reply,(K.Cast.Model.Parts[Face].Rest[I].P.Y-FriendRest.Rest[I].P.Y)*1000.f);
        if (T<8.59f || T>=10.39f) assert(Reply==0);
        if (T>=9.09f && T<=9.52f) assert(Reply>1.15f && Reply<1.51f && DeltaK>13);
        std::cout<<Hz<<','<<Tick<<','<<T<<','<<DeltaU<<','<<DeltaK<<','<<U.Cast.Closed
                 <<','<<K.Cast.Closed<<','<<Peak<<','<<Reply<<'\n';
    }
    assert(U.Mesh.bodyUpdates==Changes && K.Mesh.bodyUpdates==0);
    Same(U.Cast.Model.Parts[Face].Rest,Rest.Rest);
    Same(K.Cast.Model.Parts[Face].Rest,FriendRest.Rest);
    K.Show(9.18f);
    const auto Answer=K.Mesh.vertices[Face];
    K.Show(0);
    Same(K.Cast.Model.Parts[Face].Rest,FriendRest.Rest);
    K.Show(9.18f);
    Same(K.Mesh.vertices[Face],Answer);
    // A replay during the response must rebuild the initial crouch on the same actor.
    U.Show(8.96f);
    const auto Live=U.Mesh.vertices;
    U.Show(0);
    Same(U.Mesh.vertices[Body],Start);
    U.Show(8.96f);
    for (int I=0;I<Glasses;++I) Same(U.Mesh.vertices[I],Live[I]);
}
}

int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    carry=argv[1];
    if (argc==4)
    {
        float Time=std::stof(argv[3]);
        assert(Time>=PosadkaCarry::WalkEnd && Time<PosadkaCarry::Duration);
        for (bool Witness:{true,false})
        {
            Actor A(Witness);
            A.Show(PosadkaCarry::WalkEnd);
            A.Save(fs::path(argv[2])/"before",Time,true);
            A.Show(Time);
            A.Save(fs::path(argv[2])/"after",Time,false);
        }
    }
    std::cout<<"hz,frame,time,utug_toward_deg,kasper_toward_deg,utug_lids,kasper_lids,smile_mm,kasper_smile_mm\n"
             <<std::setprecision(8);
    for (int Hz:{30,60,120}) Run(Hz);
}
