// node tools/test/unreal-style.mjs ./MatizShop [unreal/Content/PosadkaData --trace]
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaFleetOrbit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaLacquerPanel.h"

namespace
{
using namespace PosadkaStyle;
constexpr int Model=PosadkaLineup::Matiz;

void Init(FleetWheels& F,const Catalog& Source)
{
    const auto Center=[](int K)
    {
        const auto Hub=PosadkaLineup::Hub(K,Model);
        return PosadkaOrbit::Vec{Hub.Y,Hub.Z,Hub.X}*.01;
    };
    assert(F.Init(Source,PosadkaLineup::Cars[Model].Base,Center(1),Center(3),false,true));
}
void BodyColors(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source);
    auto& C=F.Menu;
    assert(C.CompactBody && !Source.CompactBody);
    for (int I=0;I<4;++I) C.WheelLacquer[I]={0x702727+I,{30+I,40,70}};
    const auto Wheels=C.WheelLacquer;
    const int Stock=PosadkaLineup::Cars[Model].RGB;
    PosadkaLacquer::Mix Saved;
    PosadkaLacquer::Studio Studio;
    constexpr int Shades[]={0xf5b2c6,0xde8499,0xeb679c,0xed569f,0xd33170,0xb50b19};
    for (int I=0;I<6;++I)
    {
        Studio.OpenFleet(C,Saved,Stock);
        assert(Studio.Active && Studio.Zone==0 && !Studio.Pending());
        auto& Body=Studio.Page();
        assert(Body.CompactBody && Body.ColorCount()==42 && Body.Original==Saved);
        Body.Palette=true;
        // Седьмой ряд доступен мышью и с клавиатуры. Следом идут покрытия.
        const auto Hit=PosadkaLacquer::Panel{1280,720,78.f+55*I,381}.Pick(Studio);
        assert(Hit.Act==PosadkaLacquer::Action::Color && Hit.Index==36+I);
        assert(Body.Swatch(Hit.Index).RGB==Shades[I]);
        Body.Sample(30+I);
        Body.Step(0,1);
        assert(Body.Focus==Hit.Index && Body.RGB()==Shades[I]);
        Body.Step(0,1);
        assert(Body.Focus==42+I/3);
        Body.Reset();
        Body.Sample(Hit.Index);
        assert(Body.RGB()==Shades[I] && Studio.VisibleWheels()==Wheels);
        for (int Zone=1;Zone<=4;++Zone)
        {
            Studio.Select(Zone);
            auto& Rim=Studio.Page();
            assert(!Rim.CompactBody && Rim.ColorCount()==36);
            Rim.Sample(Hit.Index);
            assert(Rim.Draft==Wheels[Zone-1] && Studio.VisibleWheels()==Wheels);
        }
        Studio.Select(0);
        assert(Body.Focus==Hit.Index && Body.RGB()==Shades[I]);
        assert(Studio.ApplyFleet(C,Saved,Stock));
        assert(Saved.Tint==Shades[I] && Saved.Surface[0]==-1 && C.WheelLacquer==Wheels);
    }
    Studio.Open(Source);
    assert(Studio.Active && !Studio.Page().CompactBody && Studio.Page().ColorCount()==36);
}

void Sets(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source);
    auto& C=F.Menu;
    assert(C.Slots.size()==15 && C.Points().size()==8);
    Card UI{1280,720,225,530};
    UI.VehicleIndex=Model;
    UI.CanPaintBody=true;
    const auto Open=UI.Pick(C);
    assert(Open.Command==Action::Open && Open.Row==C.SectionOf("kit"));
    C.Do(Action::OpenWheels);
    C.Do(Action::Rear);
    C.Pick(7);
    C.Do(Action::Apply);
    C.WheelLacquer[3].Tint=0x702727;
    C.Close();
    F.Commit();
    const auto Before=C.Installed;
    const auto Paint=C.WheelLacquer;
    const auto V2=F.Encode();
    assert(V2.starts_with("P35WHEELS 2\n"));
    C.Do(Open.Command,Open.Row);
    assert(C.Index==0);
    UI.X=335;
    UI.Y=678;
    const auto Roof=UI.Pick(C);
    assert(Roof.Command==Action::Open && Roof.Row==C.SectionOf("roofRails"));
    UI.X=387;
    const auto Lights=UI.Pick(C);
    assert(Lights.Command==Action::Open && Lights.Row==C.SectionOf("headlight"));
    UI.X=455;
    const auto Eyes=UI.Pick(C);
    assert(Eyes.Command==Action::Open && Eyes.Row==C.SectionOf("lashes"));
    UI.X=525;
    const auto Print=UI.Pick(C);
    assert(Print.Command==Action::Open && Print.Row==C.SectionOf("vinyl"));
    UI.X=1160;
    UI.Y=41;
    const auto Reset=UI.Pick(C);
    assert(Reset.Command==Action::PickOption && Reset.Row==0);
    for (int I=1;I<=4;++I)
    {
        C.Pick(I);
        assert(C.Pending());
        assert(C.Visible().at("fbumper")== (I==4 ? 5 : I) && C.Visible().at("rbumper")==I);
        assert(C.Visible().at("spoiler")== (I==4 ? 3 : std::min(I,2)));
        for (auto Key:{"vinyl","headlight","lashes","roofRails"}) assert(C.Visible().at(Key)==0);
        C.Comparing=true;
        assert(C.Visible()==Before && C.VisibleWheels()==Paint);
        C.Comparing=false;
        C.Do(Reset.Command,Reset.Row);
        assert(!C.Pending() && C.Visible()==Before && C.VisibleWheels()==Paint);
    }
    for (int A=0;A<6;++A)
    for (int B=0;B<5;++B)
    for (int D=0;D<4;++D)
    for (int R=0;R<2;++R)
    for (int H=0;H<2;++H)
    for (int L=0;L<5;++L)
    for (int V=0;V<3;++V)
    {
        const PosadkaMatiz::Setup Values{A,B,D,R,H,V,L};
        for (std::size_t K=0;K<Values.size();++K)
        {
            const auto& P=PosadkaMatiz::Parts[K];
            C.Focus(C.SectionOf(P.Id));
            assert(C.Detail().Dist>0);
            C.Pick(Values[K]);
            F.PreviewStock();
            const int Style=K==4 ? PosadkaMatiz::LampStyle(H,0) :
                            K==6 ? PosadkaMatiz::LampStyle(0,L) : Values[K];
            assert(C.Selected().Mesh==PosadkaMatiz::Asset(P.Panel,Style));
            C.Do(Action::Apply);
            F.Commit();
        }
        C.Focus(Open.Row);
        const int Expected=A==5 && B==4 && D==3 ? 4 : (A==B && B<=3 && std::min(B,2)==D ? A : -1);
        assert(C.Index==Expected);
        const auto& Live=C.Visible();
        using namespace PosadkaMatiz;
        const int Lamp=LampStyle(H,L);
        assert(DarkLamp(Lamp)==bool(H) && LashType(Lamp)==L);
        for (int Panel:{5,6}) assert(InstalledAsset(Panel,Live)==Asset(Panel,Lamp));
        assert(InstalledAsset(0,Live)==Asset(0,R+2*(B==4)));
        for (int Panel:{1,8,9})
            assert(InstalledAsset(Panel,Live)==Asset(Panel,A==5 ? 3+(V==2) : V));
        for (int Panel=10;Panel<=13;++Panel)
            assert(InstalledAsset(Panel,Live)==Asset(Panel,V));
        assert(!C.Pending() && C.VisibleWheels()==Paint);
        const auto Saved=F.Encode();
        assert(Saved.size()<=FleetWheels::MaxBytes);
        FleetWheels Copy;
        assert(Copy.Restore(Saved) && Copy.Encode()==Saved);
        Init(Copy,Source);
        assert(Copy.Menu.Installed==C.Installed && Copy.Menu.WheelLacquer==Paint);
        if (A || B || D || R || H || V || L)
        {
            assert(Saved.starts_with("P35WHEELS 3\n"));
            auto Bad=Saved;
            Bad[Bad.find("m150 ")+5]='9';
            assert(!Copy.Restore(Bad) && !Copy.Restore(Saved+"0") && Copy.Encode()==Saved);
        }
        C.Pick(0);
        auto Standard=Before;
        Standard.at("roofRails")=R;
        Standard.at("headlight")=H;
        Standard.at("lashes")=L;
        Standard.at("vinyl")=V;
        assert(C.Visible()==Standard && C.VisibleWheels()==Paint);
        C.Close();
        assert(Copy.Restore(V2) && Copy.Menu.Visible()==Before && Copy.Menu.VisibleWheels()==Paint);
    }
    // Вначале устанавливаем реснички, затем проверяем реальную смену
    // комплекта, примерку другой оптики, откат и повторный вход в бокс.
    for (int L=1;L<=4;++L)
    {
        C.Do(Eyes.Command,Eyes.Row);
        C.Pick(L);
        C.Do(Action::Apply);
        F.Commit();
        for (int Kit:{1,2,3,4,0})
        {
            C.Do(Open.Command,Open.Row);
            C.Pick(Kit);
            assert(C.Visible().at("lashes")==L);
            C.Do(Action::Apply);
            C.Do(Lights.Command,Lights.Row);
            C.Do(Action::NextOption);
            assert(C.Visible().at("lashes")==L);
            C.Do(Action::Apply);
            F.Commit();
            const auto Previous=C.Installed;
            C.Do(Eyes.Command,Eyes.Row);
            C.Pick(0);
            assert(C.Visible().at("lashes")==0);
            C.Comparing=true;
            assert(C.Visible()==Previous);
            C.Close();
            F.Commit();
            FleetWheels Restored;
            assert(Restored.Restore(F.Encode()));
            Init(Restored,Source);
            assert(Restored.Menu.Installed==Previous && Previous.at("lashes")==L);
        }
    }
    for (int Row:{Open.Row,Roof.Row,Print.Row,Lights.Row,Eyes.Row})
    {
        C.Focus(Row);
        C.Pick(0);
        C.Do(Action::Apply);
        F.Commit();
    }
    assert(F.Encode()==V2);
}

// Вход с метки переднего бампера. У панели есть время проявиться,
// пока машина смещается вправо и возвращается в конечную композицию.
void BumperShot(const Catalog& Source)
{
    FleetWheels F;
    Init(F,Source);
    auto& C=F.Menu;
    for (int Hz:{30,60,144})
    {
        C.Close();
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Model,true);
        PosadkaRail::Cursor P;
        assert(P.Focus(C,PosadkaRail::Bumper,false));
        Rig.Look(P.ViewFor(C));
        Rig.Tick(2.);
        C.Focus(P.Section);
        Rig.ShowCard(true,.12,true);
        Rig.Look(C.View());
        Reveal Intro;
        double Peak=0, Last=.5;
        for (int I=1;I<=Hz;++I)
        {
            const auto Frame=Rig.Tick(1./Hz);
            Intro.Tick(1./Hz,C,false);
            const auto Marks=PosadkaPins::Project(C.Points(),Frame,1280,720,P.Section,-1,false,Model);
            const auto It=std::find_if(Marks.begin(),Marks.end(),[&](const auto& M){return M.Section==P.Section;});
            assert(It!=Marks.end());
            const double X=It->X/1280.;
            assert(std::abs(X-Last)<.055);
            if (I==Hz/2) assert(Rig.Flying() && Intro.Part.Alpha==1 && X>.74);
            Peak=std::max(Peak,X);
            Last=X;
        }
        assert(!Rig.Flying() && Last>.74 && Last<.78 && Peak>Last+.06 && Peak<.85);
        const auto AtRest=Rig.Tick(0);
        C.Do(Action::NextOption);
        Rig.ShowCard(true);
        Rig.Look(C.View());
        const auto After=Rig.Tick(.45);
        assert((After.Target-AtRest.Target).Length()<1e-6 && !Rig.Flying());
    }
}
void Pins(const Catalog& Source)
{
    using namespace PosadkaRail;
    FleetWheels F;
    Init(F,Source);
    auto& C=F.Menu;
    C.PinMode=true;
    for (const bool Side:{false,true})
    for (int Width:{1280,1680,2560})
    {
        Cursor P;
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Model,true);
        const auto Check=[&](Node N)
        {
            assert(P.Index==N);
            Rig.Look(P.ViewFor(C));
            auto Shot=Rig.Tick(2.,Width/720.,true);
            auto Marks=PosadkaPins::Project(C.Points(),Shot,Width,720,P.Section,P.Axle,false,Model);
            P.Animate(Marks,2.,Rig);
            assert(P.ShowLabel && P.Selected>=0);
            assert(PosadkaPins::Pick(Marks,P.X,P.Y)==P.Selected);
            auto Free=PosadkaPins::Project(C.Points(),Shot,Width,720,-1,-1,false,Model);
            assert(std::any_of(Free.begin(),Free.end(),[&](const auto& M)
                { return M.Section==P.Section && M.Axle==P.Axle; }));
        };
        assert(P.Focus(C,Kit,Side));
        Check(Kit);
        const int Across=Side ? 1 : 0;
        for (auto [Dir,N]:{std::pair{3,Headlight},{3,Bumper},{Across,FrontRim},{Across,Skirt},{Across,RearRim},
                           {Across,RearBumper},{2,Spoiler},{Across,RearRim},{Across,Skirt},{Across,FrontRim},
                           {Across,Bumper},{2,Headlight},{2,Kit}})
        {
            assert(P.Step(C,Dir));
            Check(N);
        }
    }
}
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stamps;
    const auto Source=PosadkaFixture::Read(Stamps);
    if (Argc==2 && std::string_view(Argv[1])=="--trace")
    {
        FleetWheels F;
        Init(F,Source);
        auto& C=F.Menu;
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Model,true);
        int I=0;
        for (const char* Id:{"kit","fbumper","rbumper","spoiler"})
        {
            C.Focus(C.SectionOf(Id));
            C.Pick(2);
            Rig.ShowCard(true);
            Rig.Look(C.View());
            const auto S=Rig.Tick(2.,16./9.,true);
            std::cout<<I++<<" "<<S.Eye.X<<" "<<S.Eye.Y<<" "<<S.Eye.Z<<" "<<S.Target.X<<" "
                     <<S.Target.Y<<" "<<S.Target.Z<<" "<<S.Fov<<"\n";
        }
        return 0;
    }
    BodyColors(Source);
    Sets(Source);
    Pins(Source);
    BumperShot(Source);
    std::cout<<"M150 OK, 6 body shades, 4 independent rim zones, 7200 builds, 4 lash styles with both lenses and every kit, 2 sides, 3 aspect ratios, comparison and v2/v3 profiles\n";
}
