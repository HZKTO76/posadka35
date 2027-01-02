// Опора каждой ноги в мире. Точка компонента в см UE, поза в метрах P35G.
// Две короткие пробы земли передаёт игра. В тестах их заменяет профиль дороги.
#pragma once
#include "PosadkaLeg.h"
#include "PosadkaLocomotion.h"
#include "PosadkaFooting.h"

namespace PosadkaLocomotion
{
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Cross;
using PosadkaRig::Vec;

struct Floor
{
    float Height=0; // отклонение от плоскости под капсулой, м
    Vec Normal{0,1,0};
    bool Hit=true; // нулевой перепад допустим и на реальной дороге
};

inline Vec Ankle(int Side){return {Side ? -.095f:.095f,.08f,0};}

inline Vec Rotate(Vec V,float Yaw)
{
    const float C=std::cos(Yaw),S=std::sin(Yaw);
    return {C*V.X-S*V.Z,V.Y,C*V.Z+S*V.X};
}

inline float Support(float Phase,int Side,float Run)
{
    // У бега опора короче, а обе ноги могут находиться в воздухе.
    float P=Phase-.5f*Side;
    P-=std::floor(P);
    const float First=.125f-.085f*Run,Last=.47f-.23f*Run;
    return Smooth((P-First)/(.065f-.03f*Run))*Smooth((Last-P)/.073f);
}

class Feet
{
    struct Shoe
    {
        double X=0,Y=0,Yaw=0;
        float Height=0;
        Vec Toe{};
        Vec Normal{0,1,0};
        bool Held=false;
        Vec Fixed{}; // цель ограничителя до инерции свободной ноги
        float SwingZ=0,LastLift=0;
        float Lip=0,RestLift=0; // перепад под краем ботинка и его часть в стойке
        float Gap=1.f;
        float Allowance=0; // запас смещения внутрь на текущей опоре, м
    } Pair[2];
    Root Previous;
    bool HasPrevious=false;
    float Pivot=0,StopTime=1,Steady=0;
    int SupportSide=0;
    bool Moving=false;
    static constexpr float Rad=.01745329252f;

    // После старта поперёк бордюра пятка может попасть на верхнюю
    // площадку раньше лодыжки. В стойке оцениваем край между двумя
    // пробами. Первые шаги уточняют, осталась ли площадка под ногой.
    struct Curb
    {
        Vec Side{},Normal{};
        double X=0,Y=0,Z=0;
        // После затухания общей поправки перекат носка может ещё идти.
        static constexpr float RollTime=.12f,Duration=.44f+RollTime;
        static constexpr float Precision=.00008f;
        float Half=0,Life=0,RiseAtEdge=0;

        // В неподвижной стойке уточняем границу двух площадок делением
        // пополам. Обе высоты уже известны по пробам под лодыжками.
        Floor Banks[2]{};
        int Upper=0;
        float Uncertain=-1,Recovery=1;
        // Ищем две точки ребра на расстоянии 26 см друг от друга.
        // Если оба первых луча пришлись на одну площадку, сохраняем
        // обычный поперечный поиск между лодыжками.
        struct Bracket
        {
            float Left=0,Right=0;
            float Mid() const {return .5f*(Left+Right);}
            float Width() const {return Right-Left;}
            void Limit(int I,float X)
            {
                if (I==0) Right=X;
                else Left=X;
            }
        } CentreCut,Front,Rear;
        static constexpr float ScanOffset=.13f;
        int Pass=0;
        bool Split=false,Recheck=false;
        float Settling=0;
        bool DiagonalReady() const {return Split && Pass>=6;}
        float Uncertainty() const {return Split ? std::max(Front.Width(),Rear.Width()):CentreCut.Width();}

        template<class Trace>
        void Probe(const State& S,const Vec* Goal,Floor* F,Trace& Sample)
        {
            if (Life==Duration && S.Current==Mode::Rest && S.Dt>0 && S.Distance==0 &&
                S.YawStep==0 && Uncertainty()>Precision)
            {
                // Проецируем пробу на уровень под лодыжкой. Уточняем сечение
                // только если точка лежит на одной из двух известных плоскостей.
                const Vec Middle=(Goal[0]+Goal[1])*.5f;
                const auto Measure=[&](Bracket& Cut,float Offset)
                {
                    const Vec Q{Pass<2 ? CentreCut.Mid():Cut.Mid(),Middle.Y,Middle.Z+Offset};
                    const Floor Mid=Sample(Q);
                    if (!(Mid.Hit && std::abs(Mid.Height)<=.185f && Mid.Normal.Y>=.75f &&
                          Mid.Normal.Valid(1.01f))) return -1;
                    for(int I:{0,1})
                    {
                        const Vec V=Goal[I]+Q*(-1.f);
                        const float H=Mid.Height-(V.X*Mid.Normal.X+V.Z*Mid.Normal.Z)/Mid.Normal.Y;
                        if (Mid.Normal.Dot(Banks[I].Normal)<.995f || std::abs(H-Banks[I].Height)>=.005f) continue;
                        Cut.Limit(I,Q.X);
                        ++Pass;
                        F[I]={H,Mid.Normal};
                        return I;
                    }
                    return -1;
                };
                const bool Scan=Pass==0 || Split;
                const bool Ahead=Pass%2==0;
                auto& First=Scan ? (Ahead ? Front:Rear):CentreCut;
                const float Offset=Ahead ? ScanOffset:-ScanOffset;
                const int I=Measure(First,Scan ? Offset:0.f);
                if (I<0)
                {
                    // Промах или новая поверхность между стопами.
                    F[Upper]=Sample(Goal[Upper]);
                    F[1-Upper].Hit=false;
                    return;
                }
                // На диагонали тратим второй луч на другое сечение.
                // Оба попадания на одной стороне дают оценку второй
                // площадки из прошлого кадра только на один такт.
                if (Scan && !Recheck)
                {
                    const int J=Measure(Ahead ? Rear:Front,-Offset);
                    if (J<0) F[1-I].Hit=false;
                    if (Pass==2)
                    {
                        Split=I!=J;
                        if (!Split) CentreCut.Limit(I,CentreCut.Mid());
                    }
                    if (I==J)
                    {
                        F[1-I]=Banks[1-I];
                        Recheck=true;
                    }
                }
                else
                {
                    Recheck=false;
                    F[1-I]=Sample(Goal[1-I]);
                }
                return;
            }
            for(int I:{0,1}) F[I]=Sample(Goal[I]);
        }

        struct Patch
        {
            Vec Axis{},N{};
            float LeadIn=0,BlendWidth=.012f;
            float Offset=0,Top=0,Weight=0,Foot[2]{},Pitch[2]{},SideLift[2]{};
            float Plane(Vec P,float Base,int I) const
            {
                if (Weight==0.f) return Base;
                const float D=P.Dot(Axis)+Offset;
                const float Raised=Top-P.X*N.X-P.Z*N.Z;
                // Наискось край подошвы может выйти на уступ за один такт.
                // Часть высоты набираем заранее в полосе перед гранью.
                float Mask=Smooth((D+Precision)/Precision);
                if (LeadIn>0.f) Mask+=LeadIn*(1.f-Mask)*Smooth((D+BlendWidth)/BlendWidth);
                return Base+std::max(0.f,Raised-Base)*Foot[I]*Mask;
            }
        };
        Patch Read(const State& S,const Vec* Goal,const Floor* F,bool Travel,float Gap,
                   const Axes* Boot,float Transfer)
        {
            const bool Missing=!F[0].Hit || !F[1].Hit;
            if ((!Travel && (Missing || Uncertain>=0.f)) || (!F[0].Hit && !F[1].Hit))
            {
                *this=Curb{};
                return {};
            }
            // На короткой остановке у кромки сохраняем затухание.
            // Новый образец берём только после полной остановки.
            if (S.Air>0.f || S.Current==Mode::Pivot) {Life=0;return {};}
            if (Life<=0.f && Travel) return {};
            const float Angle=float(S.At.Yaw)*Rad;
            // Если остановились посреди первого шага, новая ось плеч
            // уже поперёк исходной кромки. Храним её направление, пока
            // пробы подтверждают разные уровни под ногами.
            const bool Straddle=std::abs(F[0].Height-F[1].Height)>.035f;
            const bool Keep=Life>0.f && Life<Duration && Straddle;
            if (!Travel && S.Current==Mode::Rest && !Keep)
            {
                const bool Refine=Life==Duration && S.Distance==0 && S.YawStep==0;
                Life=0; Uncertain=-1; Recovery=1.f;
                const Vec D{Goal[0].X-Goal[1].X,0,Goal[0].Z-Goal[1].Z};
                const float Rise=F[0].Height-F[1].Height;
                const int H=Rise<0;
                if (std::abs(Rise)>.185f || D.X<.14f || std::abs(D.Z)>.6f*D.X || std::abs(Rise)<.04f) return {};
                // На общем склоне высоты различны, но нормали объясняют перепад.
                float Step=Rise;
                for (int I:{0,1})
                {
                    const float Grade=D.Dot(F[I].Normal)/F[I].Normal.Y;
                    if (std::abs(Rise+Grade)<.018f) return {};
                    Step+=.5f*Grade;
                }
                if (std::abs(Step)<.03f) return {};
                const Vec P=Rotate(Goal[H],Angle);
                Side=Rotate({H ? -1.f:1.f,0,0},Angle);
                Normal=Rotate(F[H].Normal,Angle);
                X=S.At.X+100.*P.Z;
                Y=S.At.Y-100.*P.X;
                // Храним высоту в мире без текущего зазора капсулы.
                Z=S.At.Z+100.*(F[H].Height-Gap);
                if (!Refine || H!=Upper || std::abs(F[0].Height-Banks[0].Height)>.005f ||
                    std::abs(F[1].Height-Banks[1].Height)>.005f)
                {
                    CentreCut={Goal[1].X,Goal[0].X};
                    const float Middle=CentreCut.Mid();
                    // При 45° и поперечном смещении 3 см искомая точка
                    // может выйти за лодыжку. Оставляем ширину подошвы.
                    Front=Rear={Middle-.19f,Middle+.19f};
                    Pass=0;
                    Recheck=false; Settling=0;
                    Split=false;
                }
                for(int I:{0,1}) Banks[I]=F[I];
                Upper=H;
                const float Centre=.5f*(Goal[0].X+Goal[1].X);
                float EdgeX=Centre>=CentreCut.Left && Centre<=CentreCut.Right ? Centre:CentreCut.Mid();
                float Slant=0;
                if (DiagonalReady())
                {
                    EdgeX=.5f*(Front.Mid()+Rear.Mid());
                    Slant=(Rear.Mid()-Front.Mid())/(2.f*ScanOffset);
                    const float Sign=H ? -1.f:1.f;
                    Side=Rotate(Vec{Sign,0,Slant*Sign}.Unit(),Angle);
                }
                const auto Level=[&](int I)
                {
                    const Vec V{EdgeX-Goal[I].X,0,.5f*(Goal[1-I].Z-Goal[I].Z)};
                    return F[I].Height-V.Dot(F[I].Normal)/F[I].Normal.Y;
                };
                RiseAtEdge=std::clamp(Level(H)-Level(1-H),0.f,.12f);
                const float Fore=Goal[H].Z-.5f*(Goal[0].Z+Goal[1].Z);
                Half=std::abs(Goal[H].X-EdgeX+Slant*Fore)/std::sqrt(1.f+Slant*Slant);
                Life=Duration;
                if (!DiagonalReady()) return {};
            }
            if (Travel) Life=std::max(0.f,Life-S.Dt);
            if (Life==0.f) return {};
            const Vec Base{float(S.At.Y-Y)*.01f,0,float(X-S.At.X)*.01f};
            Patch Surface;
            Surface.Axis=Rotate(Side,-Angle);
            Surface.N=Rotate(Normal,-Angle)*(1.f/Normal.Y);
            Surface.Top=float(Z-S.At.Z)*.01f+Base.Dot(Normal)/Normal.Y;
            bool Confirmed=false;
            for(int I:{0,1})
            {
                if (!F[I].Hit) continue;
                const Vec P{Goal[I].X,0,Goal[I].Z};
                const float D=P.Dot(Surface.Axis)-Base.Dot(Side);
                const float Below=Surface.Top+Gap-P.Dot(Surface.N)-F[I].Height;
                if (D+Half>0.f && std::abs(Below)<.012f) Confirmed=true;
                if (Below>.03f && D+Half>.03f) {Life=0; return {};}
            }
            // При промахе не достраиваем пол за пределом тротуара.
            // Возвращаем опору только по новому попаданию в ту же верхнюю
            // плоскость. Иначе через 75 мс окончательно забываем край.
            if (Confirmed) Uncertain=-1;
            else if (Missing || Uncertain>=0.f)
            {
                Recovery=0;
                Uncertain=std::max(0.f,Uncertain)+S.Dt;
                if (Uncertain>.075f) Life=0;
                return {};
            }
            Recovery=std::min(1.f,Recovery+S.Dt/.05f);
            Surface.Offset=-Base.Dot(Side)+Half;
            // Вдоль бордюра следуем площадке ещё часть шага. Когда
            // уходим поперёк, быстрее переходим к текущим пробам.
            const float Distance=std::sqrt(Base.Size2());
            const float Across=Smooth((std::abs(Surface.Offset)-.08f)/.18f);
            const float Fade=.24f-.12f*Across;
            const float Weight=Smooth((Life-RollTime-.12f*Across)/Fade);
            Surface.Weight=Recovery*Weight*Smooth((.80f-.22f*Across-Distance)/.20f);
            // Подошва может пересечь край на 18 см раньше лодыжки.
            // Вдоль подтверждённой грани отдельно учитываем носок и пятку.
            const bool Diagonal=DiagonalReady();
            if (Diagonal)
            {
                // До завершения замеров учитываем точность двух сечений.
                // На ходу оставляем верхнюю плоскость под отставшей пяткой,
                // даже когда центр капсулы уже отошёл от косой грани.
                Surface.LeadIn=Travel ? .35f:1.f;
                // Ошибка середины не больше половины интервала поиска.
                if (!Travel) Surface.BlendWidth=std::clamp(.5f*Uncertainty(),Precision,.012f);
                Surface.Weight=Recovery*Smooth(Life/.14f)*Smooth((1.f-Distance)/.18f);
            }
            const float Along=Diagonal ? Surface.Weight:Recovery*Smooth((.09f-std::abs(Surface.Offset))/.04f)*Smooth(Life/.15f)
                *Smooth((1.f-Distance)/.20f);
            const float Age=Duration-Life;
            const float Start=Smooth(Age/.035f)*Smooth((.14f-Age)/.065f);
            const float Late=Smooth((Age-.21f)/.1f);
            // Смещение вдоль начального направления. Вперёд вдоль края
            // пятка проходит над площадкой до смены уровня под лодыжкой.
            const float Progress=(Side.Z*Base.X-Side.X*Base.Z)*(Upper ? -1.f:1.f);
            const float Follow=Along*Smooth((Progress-.08f)/.15f);
            for(int I:{0,1})
            {
                const float D=Goal[I].Dot(Surface.Axis)+Surface.Offset;
                const float Direction=Boot[I].Z.Dot(Surface.Axis);
                const float Forward=Smooth((Direction-.13f)/.44f);
                const float Catch=Along*Forward;
                const float Back=Smooth((-Direction-.40f)/.42f);
                const float Reach=Smooth((D+.155f)/.095f)*Smooth((-D+.01f)/.07f);
                // У лодыжки в стойке высота 8 см. Если клип уже поднял
                // её ещё на 4 см, не дублируем подъём пятки над краем.
                const float LowHeel=Smooth((.12f-Goal[I].Y)/.04f);
                const float HeelLift=Along*Late*Back*Reach*RiseAtEdge*.85f*LowHeel;
                const float AcrossToe=Smooth((D+.32f)/.105f)*Smooth(-D/.115f);
                const float Lateral=1.f-Smooth(std::abs(Direction)/.67f);
                // При боковом старте через высокий край разгружаем стопу
                // до контакта. За один шаг таз компенсирует не более 7 см.
                Surface.SideLift[I]=Start*Along*Lateral*Smooth((-D+.005f)/.035f)
                    *Smooth((D+.14f)/.055f)*std::clamp(1.25f*(RiseAtEdge-.07f),0.f,.026f)*Transfer;
                // Плечо переката от пятки до носка 26 см. При движении
                // в обратную сторону приподнимаем пятку, оставляя носок.
                const float ToePitch=Catch*AcrossToe*std::min(.42f,4.2f*RiseAtEdge);
                Surface.Pitch[I]=(ToePitch-HeelLift/.26f)*Transfer;
                const float Heel=Along*Late*Back*Smooth((-D-.01f)/.025f)*Smooth((D+.14f)/.06f);
                const float Lead=Follow*Smooth((-Direction-.30f)/.3f)*Smooth((.28f-D)/.08f)*Smooth((D+.14f)/.06f);
                Surface.Foot[I]=Diagonal ? Surface.Weight:std::max({Surface.Weight*Smooth((D+.175f)/.083f),Catch,Heel,Lead});
            }
            if (!Travel && Diagonal && Life==Duration)
            {
                // Нагрузку набираем равномерно по времени, вдогонку за ней
                // сглаживаем подъём ноги в RestLift. На паузе обе величины стоят.
                constexpr float SettleTime=.135f;
                Settling=std::min(SettleTime,Settling+S.Dt);
                const float Warm=Settling/SettleTime;
                for (float& V : Surface.Foot) V=Warm;
            }
            Surface.Weight=std::max({Surface.Weight,Surface.Foot[0],Surface.Foot[1]});
            return Surface;
        }
    } Edge;

    static Axes Map(Axes A,const auto& Fn){return {Fn(A.X),Fn(A.Y),Fn(A.Z)};}

    // Кратчайшее вращение между направлениями. Сохраняет исходную
    // скрутку бедра и голени, в том числе на выпрямленной ноге.
    static Axes Aim(Axes Original,Vec Up)
    {
        const Vec Axis=Cross(Original.Y,Up);
        const float Scale=1.f/std::max(.01f,1.f+Original.Y.Dot(Up));
        return Map(Original,[&](Vec V){return V+Cross(Axis,V)+Cross(Axis,Cross(Axis,V))*Scale;});
    }

    // Одна нога уже нагружена, а капсула успела развернуться за кадр.
    // Считаем движение лодыжки в мире, включая поворот вокруг таза.
    // Порог ниже в опоре и плавно растёт при отрыве на 7–21 мм.
    void Brake(const State& S,int I,float BendStep,float Width,Vec& A) const
    {
        if (!HasPrevious || S.Dt<=0.f || S.Amplitude>=1.f || S.Run>=.96f) return;
        const auto& P=Pair[I];
        const Vec Delta{float(S.At.Y-Previous.Y)*.01f,0,float(Previous.X-S.At.X)*.01f};
        const float Angle=float(std::remainder(Previous.Yaw-S.At.Yaw,360.))*Rad;
        const Vec Drift=Rotate(Delta,-float(S.At.Yaw)*Rad);
        const Vec Stationary=Drift+Rotate(P.Fixed,Angle);
        const Vec Shift{Stationary.X-A.X,0,Stationary.Z-A.Z};
        const float Length=std::sqrt(Shift.Size2());
        const float Grip=Smooth((.021f-P.Gap)/.014f)*(1.f-S.Air);
        // При реверсе капсула уже движется назад, хотя шаг ещё длинный.
        // Drift направлен к прошлой опоре. При 2 м/с заднего хода включаем
        // до 70 % торможения, переход на короткий шаг довершает перенос веса.
        const float Reverse=.70f*Grip*Smooth(Drift.Z/(2.f*S.Dt));
        const float Weight=std::max(Smooth((1.f-S.Amplitude)/.08f),Reverse)*Smooth((.9f-S.Run)/.4f);
        // Скорости в м/с. Мягкое ограничение x/(1+x^8)^(1/8) сохраняет
        // малые перемещения. Максимальная поправка до разведения ног 16 см.
        const float Cap=(5.8f-3.35f*Grip*Weight+1.3f*(1.f-Weight)+2.f*S.Run)*S.Dt;
        const float Ratio=Length/std::max(Cap,1.e-6f);
        const float Fourth=Ratio*Ratio*Ratio*Ratio;
        const float Retain=1.f-1.f/std::sqrt(std::sqrt(std::sqrt(1.f+Fourth*Fourth)));
        const float Mix=Smooth((1.f-S.Amplitude)/.008f)*Smooth((.96f-S.Run)/.36f);
        A=A+Shift*(Mix*std::min(Retain,.16f/std::max(Length,.001f)));
        const float Limit=Width+.011f*BendStep*BendStep;
        A.X=I ? std::clamp(A.X,-.32f,-Limit):std::clamp(A.X,Limit,.32f);
    }

    // Фаза переноса непрерывна через границу цикла (.25 .. 1.25).
    // Возвращаем запас подъёма пятки для сгиба колена после отрыва.
    float SwingFoot(const State& S,int I,Vec& A)
    {
        auto& P=Pair[I];
        if (HasPrevious && S.Dt==0.f) {A.X=P.Fixed.X;A.Z=P.Fixed.Z;}
        P.Fixed=A;
        float Phase=S.Phase-.5f*I;
        Phase-=std::floor(Phase-.25f);
        const float Assist=Smooth((1.f-S.Amplitude)/.03f)*(1.f-S.Run)*(1.f-S.Air);
        // Когда шаг снова удлиняется, ботинок догоняет клип на излёте.
        // Сглаживаем только продольный вынос над землёй (время 9 мс).
        // К касанию полностью возвращаем исходное положение пятки.
        if (HasPrevious && S.Dt==0.f) A.Z=P.SwingZ;
        else if (HasPrevious && S.Speed>1.f && Assist>0.f && Phase>.88f && Phase<1.08f)
        {
            const float Ease=Smooth((Phase-.88f)/.10f)*Smooth((1.08f-Phase)/.085f);
            const float Free=Smooth((P.Gap-.021f)/.014f)*Smooth((S.Amplitude-.87f)/.07f);
            const float Offset=(P.SwingZ-A.Z)*std::exp(-S.Dt/.009f);
            A.Z+=Ease*Assist*Free*Smooth((A.Z-.15f)/.16f)*std::clamp(Offset,-.042f,.042f);
        }
        P.SwingZ=A.Z;
        // Только у вытянутой сзади ноги на установившемся шаге.
        const float Release=Smooth((Phase-.59f)/.07f)*Smooth((.825f-Phase)/.15f);
        return .015f*Assist*Release*Smooth((Steady-.34f)/.16f)
            *Smooth((S.StepWeight-.50f)/.25f)*Smooth((-A.Z-.26f)/.13f);
    }

    static void Solve(float* B,int Side,Vec Goal,Axes Boot)
    {
        const int K=13+Side*4;
        const Vec A=Ankle(Side),H{A.X,.94f,0},Knee{A.X,.50f,0},Toe{A.X,.035f,.12f};
        const Axes Upper=Axes::Read(Get(B,K)),Lower=Axes::Read(Get(B,K+1));
        const Axes Old=Axes::Read(Get(B,K+2)),Tip=Axes::Read(Get(B,K+3));
        PosadkaLeg::Leg(B,Side,Goal,Boot,{Side ? -.065f:.065f,0,1});
        for (int J:{K,K+1})
        {
            const Vec Bind=J==K ? H:Knee;
            const auto Joint=Get(B,J);
            Aim(J==K ? Upper:Lower,Axes::Read(Joint).Y).Put(B,J,Bind,Joint.Point(Bind));
        }
        // Сохраняем перекат носка из текущего клипа относительно ботинка.
        const auto Relative=[&](Vec V)
        {
            return Boot.X*Old.X.Dot(V)+Boot.Y*Old.Y.Dot(V)+Boot.Z*Old.Z.Dot(V);
        };
        Map(Tip,Relative).Put(B,K+3,Toe,Get(B,K+2).Point(Toe));
    }

public:
    void Reset(){*this=Feet{};}

    template<class Trace>
    void Apply(const State& S,float* B,const PosadkaRig::Model& Rig,float GapCm,Trace Sample)
    {
        if (S.Cut || S.Current==Mode::Flight || S.Air>.4f || !S.Tracked)
        {
            Reset();
            return;
        }
        const float Dt=S.Dt;
        const bool Travel=S.Speed>1;
        const float Contact=1.f-S.Air;
        if (Moving && !Travel)
        {
            StopTime=0;
            SupportSide=Support(S.Phase,1,S.Run)>Support(S.Phase,0,S.Run) ? 1:0;
        }
        // На старте и при переносе веса в торможении оставляем клип.
        // Набираем запас за полсекунды полного шага, теряем за 100 мс.
        Steady=std::clamp(Steady+Dt*(S.Speed<195.f ? -5.f:1.f),0.f,.5f);
        Moving=Travel;
        StopTime=Travel ? 1.f:std::min(1.f,StopTime+Dt);
        // При повороте на месте поочерёдно переставляем стопы.
        if (S.Current==Mode::Pivot)
            Pivot=std::fmod(Pivot+std::abs(S.YawStep)/58.f,2.f);
        else if (Pivot!=std::floor(Pivot))
            Pivot=std::fmod(std::min(std::ceil(Pivot),Pivot+5.f*Dt),2.f);

        Floor Surface[2];
        Vec Goal[2];
        float Planted[2],Inside[2],Raised[2],HeelLift[2];
        Axes Boot[2];
        float Drop=.044f*S.Landing;
        const float BendStep=Travel ? Smooth((1.f-S.Amplitude)*2.4f):0.f;
        // P35G даёт полный размах бега уже при 4 м/с, а записан на 5,5 м/с.
        // На коротком беговом шаге позже снимаем вес с носка. Оставляем
        // исходный перекат на спринте и при смешивании с ходьбой.
        const float ShortRun=Smooth((S.Run-.75f)/.2f)*Smooth((530.f-S.Speed)/110.f);
        for(int I:{0,1})
        {
            auto& P=Pair[I];
            const auto M=Get(B,15+4*I);
            Vec A=M.Point(Ankle(I));
            float W=Support(S.Phase,I,S.Run),Lift=0;
            float Phase=S.Phase-.5f*I;
            Phase-=std::floor(Phase);
            if (Travel)
            {
                // При смене курса задерживаем касание пятки. Кривая
                // непрерывна при переходе через границу цикла.
                const float HeelUp=Smooth((.22f-Phase)/.12f)+Smooth((Phase-.75f)/.19f);
                const float Delay=1.f-S.StepWeight;
                Lift=(.018f+.05f*Delay*Delay*Smooth((.9f-S.StepWeight)/.2f))*Delay*HeelUp;
                // Пятка уходит вверх, пока вес ещё на подушечке стопы.
                const float Heel=.105f-.084f*S.Run;
                // В дуге стопа дольше поддерживает корпус. На прямой
                // оставляем колену больше времени для переноса вперёд.
                const float ArcHold=.02f*Smooth((std::abs(S.Turn)-.14f)/.19f);
                const float Toe=.55f-.30f*S.Run+(.02f+ArcHold)*(1.f-S.Run)+.025f*ShortRun;
                W=Smooth((Phase-Heel)/.041f)*Smooth((Toe+.123f-Phase)/.123f);
                // На переносе бегового шага исходный клип задевает землю
                // до реального приземления. Убираем повторный удар пятки.
                Lift+=.035f*S.Run*Smooth((Phase-.79f)/.115f)*Smooth((1.f-Phase)/.045f);
                // На шаге отрываем носок до маха. При укороченном шаге
                // разворота вес ещё на этой ноге, вторую рано ставить на пол.
                const float Swing=.018f*(1.f-S.Run)*Smooth((S.Amplitude-.86f)/.14f);
                Lift+=(.025f*(1.f-S.Move)+Swing)*Smooth((Phase-.545f)/.114f)*Smooth((1.f-Phase)/.19f);
            }
            if (!Travel)
            {
                const float T=(StopTime-(I==SupportSide ? .16f:0.f))/.17f;
                W=1.f-Smooth(T);
                Lift=.032f*4.f*W*(1.f-W);
                if (S.Current==Mode::Pivot || Pivot!=std::floor(Pivot))
                {
                    const float F=std::clamp(Pivot-float(I),0.f,1.f);
                    Lift=.045f*std::max(0.f,std::sin(3.14159265f*F));
                    W=1.f-Smooth(F*2.f);
                    if (F>=1.f) W=1;
                }
            }
            if (!P.Held || !Travel) P.Allowance=0.f;
            if (W>0 && !P.Held)
            {
                const Vec D=Rotate(A,float(S.At.Yaw)*Rad);
                P.X=S.At.X+100.*D.Z;
                P.Y=S.At.Y-100.*D.X;
                P.Yaw=S.At.Yaw;
                P.Toe=M.Rotate({0,-.08f,.106f});
            }
            P.Held=W>0;
            W*=Contact;
            float Heading=0,Width=.043f;
            if (P.Held)
            {
                const Vec Offset{float(S.At.Y-P.Y)*.01f,0,float(P.X-S.At.X)*.01f};
                const Vec Local=Rotate(Offset,-float(S.At.Yaw)*Rad);
                // На шаге даём корпусу довернуться, пока носок ещё держит пол.
                const float Running=Smooth(S.Run*2.f);
                const float YawLimit=36.f+12.f*(1.f-Running)*Smooth((1.f-S.Amplitude)/.008f);
                const float Arc=std::clamp(float(std::remainder(P.Yaw-S.At.Yaw,360.)),-YawLimit,YawLimit)*Rad;
                const Vec Toe=Rotate(M.Rotate({0,-.08f,.106f}),Arc);
                const Vec Roll=(Rotate(P.Toe,Arc)+Toe*(-1))*Smooth((Phase-.315f+.138f*S.Run)/.067f);
                const Vec Delta{Local.X+Roll.X-A.X,0,Local.Z+Roll.Z-A.Z};
                // Отпустить опору на слишком крутом развороте, не скрещивая ноги.
                const float Length=std::sqrt(Delta.Size2());
                const float ReachLimit=.195f-(.07f-.03f*(1.f-Running)*BendStep)*Smooth((std::abs(S.Turn)-.45f)/.45f);
                const float Ratio=Length/ReachLimit;
                const float Limit=1.f/std::sqrt(std::sqrt(1.f+Ratio*Ratio*Ratio*Ratio));
                const float Normal=std::min(1.f,ReachLimit/std::max(.001f,Length));
                const float Strength=W*(Normal+(Limit-Normal)*BendStep*(1.f-Running));
                A=A+Delta*Strength;
                // Если разворот вынуждает снять опору раньше, переносим ногу через воздух.
                Lift+=.044f*Smooth((Length-.115f)/.145f)*W*(1.f-BendStep);
                // При быстром шаге таз проходит над внутренней опорой.
                // До середины опоры разрешаем лодыжке подойти к оси таза
                // ещё на 2 см. При отталкивании плавно возвращаем ширину
                // шага. Разведение ботинок и пробы пола идут после этого.
                // При торможении до короткого шага оставляем устойчивую
                // широкую постановку. Скорость в см/с берём с капсулы.
                const float TravelLoad=(1.f-Running)*Smooth((S.Speed-155.f)/30.f);
                const float Carry=TravelLoad*Smooth((S.Amplitude-.84f)/.1f)
                    *Smooth((S.StepWeight-.90f)/.08f)*Smooth((.32f-Phase)/.07f);
                const float Demand=.020f*Carry*Smooth(((I ? -Arc:Arc)-.03f)/.50f);
                P.Allowance=std::max(Demand,P.Allowance);
                Width-=P.Allowance*W*Smooth((.44f-Phase)/.20f);
                A.X=I ? std::min(-Width,A.X):std::max(Width,A.X);
                // При разгрузке ботинок доворачивается чуть позже лодыжки.
                Heading=Arc*(Strength+.25f*(W-Strength)*BendStep);
            }
            if (BendStep>0.f)
            {
                // Освободить место для другой ноги и оторвать носок
                // только после того, как вес перешёл на новую опору.
                const float Clearance=Width+.018f*BendStep*(1.f-W);
                A.X=I ? std::min(-Clearance,A.X):std::max(Clearance,A.X);
                const float Swing=Smooth((Phase-.615f)/.21f)*Smooth((1.f-Phase)/.14f);
                Lift+=.042f*Swing*BendStep;
            }
            Boot[I]=Map(Axes::Read(M),[&](Vec V){return Rotate(V,Heading);});
            Brake(S,I,BendStep,Width,A);
            // При резкой остановке оставляем подъём с последнего шага
            // и сводим его к новой опоре за время переноса веса.
            if (Travel) P.LastLift=Lift;
            else if (S.Current==Mode::Brake && StopTime<.16f)
                Lift=P.LastLift+(Lift-P.LastLift)*Smooth(StopTime/.16f);
            Raised[I]=Lift;
            Goal[I]=A;
            // При повороте носок смотрит внутрь шага. Учитываем и пятку,
            // и носок. Приоритет остаётся за ногой, уже нагруженной весом.
            const float Inward=Boot[I].Z.X*(I ? 1.f:-1.f);
            Inside[I]=std::max(.172f*Inward,-.060f*Inward);
            Planted[I]=W;
        }
        const float Near=Smooth((.49f-std::abs(Goal[0].Z-Goal[1].Z))/.17f);
        const float Bend=Smooth(std::abs(S.Turn)*7.f);
        const float Need=std::max(0.f,.106f+Inside[0]+Inside[1]-Goal[0].X+Goal[1].X);
        const float Separate=Need*Near*Bend;
        const float Left=.5f+.44f*(Planted[1]-Planted[0]);
        Goal[0].X+=Separate*Left;
        Goal[1].X-=Separate*(1.f-Left);
        // На прямом шаге смягчить приём веса от пятки до середины
        // опоры. При повороте ноги уже согнуты из-за короткого шага.
        const float Strike=std::fmod(S.Phase,.5f);
        const float Load=Smooth(Strike/.10f)*Smooth((.34f-Strike)/.14f);
        // Запас сгиба при длинной опоре на повороте.
        const float Flex=.016f*Smooth((std::abs(S.Turn)-.35f)/.55f);
        const float Extension=.859f-.009f*BendStep-Flex-.012f*Load*S.Move*(1.f-S.Run)*(1.f-Smooth(std::abs(S.Turn)*3.f));
        for (int I:{0,1})
        {
            // Берём высоту под окончательной опорой. На краю бордюра
            // даже сдвиг в два сантиметра может поменять уровень земли.
            HeelLift[I]=SwingFoot(S,I,Goal[I]);
            Pair[I].Gap=1.f;
        }
        Edge.Probe(S,Goal,Surface,Sample);
        // На первом видимом кадре стоящего героя нет предыдущей
        // опоры для интерполяции. Начинаем сразу с измеренного пола.
        // При движении и приземлении сохраняем обычную инерцию.
        const bool FirstRest=!HasPrevious && !Travel && S.Current==Mode::Rest && S.Air==0.f;
        const float Response=FirstRest ? 1.f:1.f-std::exp(-26.f*Dt);
        float FloorRise[2];
        for(int I:{0,1})
        {
            const Vec A=Goal[I];
            auto& P=Pair[I];
            const Floor F=Surface[I];
            const bool Safe=F.Hit && std::abs(F.Height)<=.185f && F.Normal.Y>=.75f && F.Normal.Valid(1.01f);
            if (!Safe)
            {
                Surface[I].Hit=false;
                if (F.Hit) Edge={};
            }
            P.Height+=Response*((Safe ? F.Height:0.f)-P.Height);
            P.Normal=(P.Normal*(1.f-Response)+(Safe ? F.Normal:Vec{0,1,0})*Response).Unit();
            const float Ground=Contact*(1.f-Smooth((A.Y-.11f)/.13f));
            const auto Tilt=Aim(Axes::Read(PosadkaRig::Identity),
                (Vec{0,1.f-Ground,0}+P.Normal*Ground).Unit());
            Boot[I]=Map(Boot[I],[&](Vec D)
            {
                return Tilt.X*D.X+Tilt.Y*D.Y+Tilt.Z*D.Z;
            });
            FloorRise[I]=P.Height*Ground;
        }
        const float Gap=.01f*std::clamp(GapCm,0.f,4.f);
        const float Transfer=Travel ? 1.f:1.f-Smooth(StopTime/.16f);
        const auto Patch=Edge.Read(S,Goal,Surface,Travel,Gap,Boot,Transfer);
        for(int I:{0,1})
        {
            Vec& A=Goal[I];
            auto& P=Pair[I];
            A.Y+=Patch.SideLift[I];
            const float Angle=Patch.Pitch[I];
            if (Angle!=0.f)
            {
                auto& Heel=Boot[I];
                const Vec Y=Heel.Y,Z=Heel.Z;
                const float C=std::cos(Angle),Sn=std::sin(Angle);
                Heel.Y=Y*C+Z*(-Sn);
                Heel.Z=Z*C+Y*Sn;
                // Расстояния от лодыжки до точек опоры в подошве P35H.
                A.Y+=(Angle>0.f ? .055f:-.18f)*Sn;
            }
            // При остановке у края не держим обе ноги на высоте
            // верхней пятки. После переноса веса поднимаем только её.
            if (Dt>0.f && (P.Lip>0.f || P.RestLift>0.f))
            {
                const float Target=Travel ? 0.f:P.Lip*Smooth((StopTime-.23f)/.16f);
                P.RestLift+=(Target-P.RestLift)*Response;
                if (P.RestLift<.000001f) P.RestLift=0.f;
            }
            A.Y+=Raised[I]+P.RestLift+FloorRise[I];
            const Vec Hip=Get(B,0).Point({Ankle(I).X,.94f,0});
            const Vec D=Hip+A*(-1);
            // Сохраняем досягаемость и исходной, и смягчённой цели.
            const float Forward=Hip.Z-P.Fixed.Z;
            const float Span=std::max(D.Z*D.Z,Forward*Forward);
            const float Reach=std::sqrt(std::max(0.f,Extension*Extension-D.X*D.X-Span));
            Drop=std::max(Drop,D.Y-Reach);
        }
        Previous=S.At;
        HasPrevious=true;
        // Разгружаем таз, если иначе колено пришлось бы вытянуть за длину костей.
        Drop=std::min(.112f,Drop);
        for(int I=0;I<25;++I) B[12*I+7]-=Drop;
        for(int I:{0,1}) Solve(B,I,Goal[I],Boot[I]);

        // Проверка уже деформированной сетки, включая перекат носка.
        // Если смена направления подняла обе ноги, вернуть опору нижней.
        // В беговом полёте разрешён положительный просвет.
        float Low=1,Clear[2]{1,1};
        for (const auto& V:Rig.Parts[PosadkaRig::Body].Rest)
        {
            if (V.P.Y>.125f) continue;
            const int I=V.P.X<0;
            const Vec P=PosadkaRig::Bone(B,V).Point(V.P);
            const Vec N=Pair[I].Normal;
            const float RawPlane=Pair[I].Height-Gap-
                ((P.X-Goal[I].X)*N.X+(P.Z-Goal[I].Z)*N.Z)/N.Y;
            if (Patch.Weight>0.f) Clear[I]=std::min(Clear[I],P.Y-RawPlane);
            const float Plane=Patch.Plane(P,RawPlane,I);
            Pair[I].Gap=std::min(Pair[I].Gap,P.Y-Plane);
            Low=std::min(Low,P.Y-Plane);
        }
        // Таз и опорную ногу оставляем на месте. Начинаем сгибать
        // свободное колено до полного распрямления, только если реальная
        // подошва уже над полосой контакта. Для Brake сохраняем просвет
        // до подъёма, чтобы сам подъём не снимал торможение на новом шаге.
        for (int I:{0,1})
        {
            Pair[I].Lip=Patch.Weight>0.f ? std::clamp(Clear[I]-Pair[I].Gap,0.f,.075f):0.f;
            const float Raise=HeelLift[I]*Smooth((Pair[I].Gap-Low-.008f)/.016f);
            if (Raise>0.f)
            {
                Goal[I].Y+=Raise;
                Solve(B,I,Goal[I],Boot[I]);
            }
        }
        // Пока нижняя подошва принимает вес, выбираем остаток просвета
        // под ней. До реального отталкивания плавно отпускаем корпус.
        const float Pressure=Smooth((Strike-.04f)/.105f)*Smooth((.32f-Strike)/.125f);
        const float Align=std::clamp(Low,-.04f-.03f*Patch.Weight,.05f)*(Low>0 ? 1.f-S.Run*(1.f-ShortRun*Pressure):1.f)*Contact;
        if (Low<.12f)
        {
            // Пока идём вдоль кромки, разницу между двумя оценками
            // высоты в пределах полосы контакта частично исключаем
            // из торможения следующего шага. Иначе край подошвы
            // затягивает отрыв, а затем ботинок резко догоняет клип.
            float Offset=0.f;
            if (Patch.Weight>0.f)
            {
                const float Along=1.f-Smooth(std::abs(Patch.Offset)/.08f);
                for (auto& P:Pair)
                    P.Gap+=P.Lip*(1.f-Smooth((P.Lip-.004f)/.004f))*Along;
                Offset=std::min(Pair[0].Gap,Pair[1].Gap)-Low;
            }
            for (auto& P:Pair) P.Gap-=Align+Offset;
            for (int I=0;I<25;++I) B[12*I+7]-=Align;
        }
    }
};
}
