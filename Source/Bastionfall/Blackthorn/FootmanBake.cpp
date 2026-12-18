#include "Blackthorn/BlackthornSurvey.h"

#if WITH_EDITOR
#include "Blackthorn/RaiderMotion.h"
#include "Blackthorn/DuelReview.h"
#include "Blackthorn/RaiderStride.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimData/IAnimationDataController.h"

namespace FootmanBake
{
struct FJoint
{
    const TCHAR* Target;
    const TCHAR* Source;
    const TCHAR* End;
};

static const FJoint Joints[] = {
    {TEXT("pelvis"), TEXT("Hips"), nullptr},
    {TEXT("spine"), TEXT("Spine"), nullptr},
    {TEXT("chest"), TEXT("Spine2"), nullptr},
    {TEXT("neck"), TEXT("Neck"), nullptr},
    {TEXT("head"), TEXT("Head"), nullptr},
    {TEXT("clavicle_l"), TEXT("LeftShoulder"), TEXT("upper_l")},
    {TEXT("upper_l"), TEXT("LeftArm"), TEXT("lower_l")},
    {TEXT("lower_l"), TEXT("LeftForeArm"), TEXT("hand_l")},
    {TEXT("hand_l"), TEXT("LeftHand"), nullptr},
    {TEXT("clavicle_r"), TEXT("RightShoulder"), TEXT("upper_r")},
    {TEXT("upper_r"), TEXT("RightArm"), TEXT("lower_r")},
    {TEXT("lower_r"), TEXT("RightForeArm"), TEXT("hand_r")},
    {TEXT("hand_r"), TEXT("RightHand"), nullptr},
    {TEXT("thigh_l"), TEXT("LeftUpLeg"), TEXT("calf_l")},
    {TEXT("calf_l"), TEXT("LeftLeg"), TEXT("foot_l")},
    {TEXT("foot_l"), TEXT("LeftFoot"), nullptr},
    {TEXT("thigh_r"), TEXT("RightUpLeg"), TEXT("calf_r")},
    {TEXT("calf_r"), TEXT("RightLeg"), TEXT("foot_r")},
    {TEXT("foot_r"), TEXT("RightFoot"), nullptr}
};

struct FPose
{
    TArray<FTransform> Bind;
    TArray<TArray<FTransform>> Tracks;
    TArray<FTransform> World;
    TArray<int32> Parents;
    TArray<FName> Names;

    bool Read(UAnimSequence* Clip, int32 Count)
    {
        const auto& Ref = Clip->GetSkeleton()->GetReferenceSkeleton();
        const auto* Data = Clip->GetDataModel();
        for (int32 I=0; I<Ref.GetRawBoneNum(); ++I)
        {
            const int32 Parent = Ref.GetParentIndex(I);
            Parents.Add(Parent);
            const FName Key = Ref.GetBoneName(I);
            Names.Add(Key);
            FTransform Rest = Ref.GetRawRefBonePose()[I];
            auto& Keys = Tracks.AddDefaulted_GetRef();
            if (Data->IsValidBoneTrackName(Key))
                Data->GetBoneTrackTransforms(Key, Keys);
            if (Keys.IsEmpty()) Keys.Init(Rest, Count);
            if (Keys.Num() == 1) { const FTransform Single = Keys[0]; Keys.Init(Single, Count); }
            if (Keys.Num() != Count) return false;
            if (Parent != INDEX_NONE) Rest = Rest * Bind[Parent];
            Bind.Add(Rest);
        }
        World = Bind;
        return true;
    }

    void Sample(int32 Frame)
    {
        for (int32 I=0; I<World.Num(); ++I)
        {
            World[I] = Tracks[I][Frame];
            if (Parents[I] != INDEX_NONE) World[I] = World[I] * World[Parents[I]];
        }
    }

    FVector Axis(int32 A, int32 B) const
    {
        return (World[B].GetTranslation()-World[A].GetTranslation()).GetSafeNormal();
    }
};

template<class T>
static void EnsureTrack(T& Writer, FName Key)
{
    if constexpr (requires { Writer.AddBoneCurve(Key, false); })
        Writer.AddBoneCurve(Key, false);
    else if constexpr (requires { Writer.AddBoneTrack(Key, false); })
        Writer.AddBoneTrack(Key, false);
}

static bool Bake(UAnimSequence* Input, UAnimSequence* Output)
{
    if (!Input || !Output || Input == Output || !Input->GetSkeleton() || !Output->GetSkeleton()) return false;
    const int32 Count = Input->GetDataModel()->GetNumberOfKeys();
    FPose Src, Dst;
    if (Count < 1 || Output->GetDataModel()->GetNumberOfKeys()!=Count ||
        !Src.Read(Input, Count) || !Dst.Read(Output, Count)) return false;

    TMap<int32,int32> Map, Ends;
    for (const auto& Joint : Joints)
    {
        const int32 T = Dst.Names.Find(FName(Joint.Target));
        int32 S = INDEX_NONE;
        for (const TCHAR* Prefix : {TEXT("mixamorig:"), TEXT("mixamorig_"), TEXT("mixamorig"), TEXT("")})
        {
            S = Src.Names.Find(FName(*(FString(Prefix)+Joint.Source)));
            if (S != INDEX_NONE) break;
        }
        if (S == INDEX_NONE || T == INDEX_NONE) return false;
        Map.Add(T,S);
        if (Joint.End)
        {
            const int32 EndIndex = Dst.Names.Find(FName(Joint.End));
            if (EndIndex == INDEX_NONE || Dst.Parents[EndIndex] != T) return false;
            Ends.Add(T,EndIndex);
        }
    }
    const int32 L = Dst.Names.Find(TEXT("upper_l")), R = Dst.Names.Find(TEXT("upper_r"));
    const FVector A = Src.Axis(Map[L],Map[R]), B = Dst.Axis(L,R);
    const FQuat Facing(FVector::UpVector, FMath::Atan2(B.Y,B.X)-FMath::Atan2(A.Y,A.X));

    // Build component rotations independently. A local rotation on a Mixamo
    // joint cannot be copied to a differently rolled Blender bone.
    for (int32 K=0; K<Count; ++K)
    {
        Src.Sample(K);
        for (int32 T=0; T<Dst.World.Num(); ++T)
        {
            const int32 Parent = Dst.Parents[T];
            FTransform& Local = Dst.Tracks[T][K];
            if (Map.Contains(T))
            {
                const int32 S = Map[T];
                const FQuat Delta = Src.World[S].GetRotation()*Src.Bind[S].GetRotation().Inverse();
                FQuat Goal = Facing*Delta*Facing.Inverse()*Dst.Bind[T].GetRotation();
                if (Ends.Contains(T))
                {
                    const int32 E = Ends[T];
                    const FVector Link = Dst.Bind[E].GetTranslation()-Dst.Bind[T].GetTranslation();
                    const FVector Aim = Goal.RotateVector(Dst.Bind[T].GetRotation().UnrotateVector(Link)).GetSafeNormal();
                    const FVector Wanted = Facing.RotateVector(Src.Axis(S,Map[E]));
                    Goal = FQuat::FindBetweenNormals(Aim,Wanted)*Goal;
                }
                FQuat Q = Parent == INDEX_NONE ? Goal : Dst.World[Parent].GetRotation().Inverse()*Goal;
                Q.Normalize();
                if (K) Q.EnforceShortestArcWith(Dst.Tracks[T][K-1].GetRotation());
                if (Dst.Names[T] != FName(TEXT("pelvis")))
                    Local.SetTranslation(Output->GetSkeleton()->GetReferenceSkeleton().GetRawRefBonePose()[T].GetTranslation());
                Local.SetRotation(Q);
                if (Local.ContainsNaN()) return false;
            }
            Dst.World[T] = Parent == INDEX_NONE ? Local : Local*Dst.World[Parent];
        }
    }

    auto& Controller = Output->GetController();
    Controller.OpenBracket(FText::FromString(TEXT("Bake Footman joint directions")), false);
    bool bOk = true;
    for (const auto& Pair : Map)
    {
        const int32 T = Pair.Key;
        TArray<FVector3f> P, Scale;
        TArray<FQuat4f> Rot;
        for (const FTransform& Key : Dst.Tracks[T])
        {
            P.Add(FVector3f(Key.GetTranslation()));
            Scale.Add(FVector3f(Key.GetScale3D()));
            Rot.Add(FQuat4f(Key.GetRotation()));
        }
        if (!Output->GetDataModel()->IsValidBoneTrackName(Dst.Names[T]))
            EnsureTrack(Controller, Dst.Names[T]);
        if (!Controller.SetBoneTrackKeys(Dst.Names[T],P,Rot,Scale,false))
        {
            UE_LOG(LogTemp, Error, TEXT("Footman bake cannot write %s"), *Dst.Names[T].ToString());
            bOk = false;
            break;
        }
    }
    Controller.CloseBracket(false);
    FPose Check;
    if (!bOk || !Check.Read(Output, Count)) return false;
    double Worst = 0;
    for (int32 K=0; K<Count; ++K)
    {
        Src.Sample(K);
        Check.Sample(K);
        for (const auto& Pair : Ends)
        {
            const FVector Want = Facing.RotateVector(Src.Axis(Map[Pair.Key], Map[Pair.Value]));
            const double Dot = FVector::DotProduct(Want,Check.Axis(Pair.Key,Pair.Value));
            if (!FMath::IsFinite(Dot)) return false;
            Worst = FMath::Max(Worst,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot,-1.,1.))));
        }
    }
    UE_LOG(LogTemp, Display, TEXT("Footman bake %s checked %d keys, max limb error %.3f degrees"),
        *Output->GetName(), Count, Worst);
    return Worst < 1.;
}
}

bool ABlackthornBatch::BakeFootmanMotion(UAnimSequence* InputClip, UAnimSequence* OutputClip)
{
    return FootmanBake::Bake(InputClip, OutputClip);
}

// Measure heel, toe and side contact in the component frame. The two V2
// boot soles are elliptical rings centred 5 cm forward of the ankle.
static double SoleHeight(const FootmanBake::FPose& Pose, int32 Left, int32 Right)
{
	const FVector Across = (Pose.Bind[Right].GetTranslation()-Pose.Bind[Left].GetTranslation()).GetSafeNormal();
	const FVector Forward = FVector::CrossProduct(Across, FVector::UpVector);
	double Lowest = TNumericLimits<double>::Max();
	for (int32 Id : {Left, Right})
	{
		FVector Centre = Pose.Bind[Id].GetTranslation() + Forward*5.;
		Centre.Z = 0.;
		const auto Delta = Pose.Bind[Id].Inverse() * Pose.World[Id];
		const double X = Delta.TransformVector(Forward*15.).Z;
		const double Y = Delta.TransformVector(Across*8.4).Z;
		Lowest = FMath::Min(Lowest, Delta.TransformPosition(Centre).Z - FMath::Sqrt(X*X+Y*Y));
	}
	return Lowest;
}

// Rotate around character axes expressed in the bind parent's frame. Preserve
// the source wrist roll and authored attack trajectory beneath the offsets.
static bool ShapeRaider(UAnimSequence* Clip, FootmanBake::FPose& Pose, int32 Count, const FString& UnitKind)
{
	using RaiderMotion::Kind;
	using RaiderMotion::Move;
	const Kind Body = UnitKind == TEXT("Warden") ? Kind::Warden :
		UnitKind == TEXT("Wisp") ? Kind::Wisp : Kind::Waxbound;
	const FString ActionName = Clip->GetName().RightChop(5);
	Move Cue = Move::Flinch;
	if (ActionName == TEXT("Idle")) Cue = Move::Idle;
	else if (ActionName == TEXT("Walk") || ActionName == TEXT("Run")) Cue = Move::Travel;
	else if (ActionName == TEXT("Guard") || ActionName == TEXT("Parry")) Cue = Move::Guard;
	else if (ActionName == TEXT("Aim")) Cue = Move::Aim;
	else if (ActionName == TEXT("Loose")) Cue = Move::Release;
	else if (ActionName == TEXT("Fall")) Cue = Move::Fall;
	else if (ActionName.StartsWith(TEXT("Strike")) || ActionName == TEXT("Cut") ||
		ActionName == TEXT("Reverse") || ActionName == TEXT("Counter")) Cue = Move::Strike;
	const double Side = ActionName == TEXT("Reverse") || ActionName == TEXT("ReboundBack") ||
		FCString::Atoi(*ActionName.Right(1)) % 2 ? -1. : 1.;
	const int32 L = Pose.Names.Find(TEXT("upper_l")), R = Pose.Names.Find(TEXT("upper_r"));
	if (L == INDEX_NONE || R == INDEX_NONE) return false;
	const FVector Right = (Pose.Bind[R].GetTranslation()-Pose.Bind[L].GetTranslation()).GetSafeNormal();
	const FVector Forward = FVector::CrossProduct(Right,FVector::UpVector);
	auto& Writer = Clip->GetController();
	for (const TCHAR* Joint : {TEXT("spine"),TEXT("chest"),TEXT("neck"),TEXT("upper_l"),TEXT("upper_r"),
		TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r")})
	{
		const FName Key(Joint);
		const int32 Id = Pose.Names.Find(Key);
		if (Id == INDEX_NONE || Pose.Parents[Id] == INDEX_NONE) return false;
		const FQuat Frame = Pose.Bind[Pose.Parents[Id]].GetRotation();
		const FString Label(Joint);
		const double Sign = Label.EndsWith(TEXT("_l")) ? -1. : 1.;
		TArray<FVector3f> P, Scales;
		TArray<FQuat4f> Q;
		for (int32 I=0; I<Count; ++I)
		{
			const RaiderMotion::Shape S = RaiderMotion::Sample(Body, Cue, double(I)/(Count-1), Side);
			double Pitch = 0., Roll = 0., Yaw = 0.;
			if (Label == TEXT("spine")) { Pitch = S.Lean*.6; Roll = S.Sway; }
			else if (Label == TEXT("chest")) { Pitch = S.Lean*.4; Yaw = S.Twist; }
			else if (Label == TEXT("neck")) { Pitch = S.Neck; Yaw = -S.Twist*.45; }
			else if (Label.StartsWith(TEXT("upper"))) { Roll = S.Elbows*Sign; Pitch = S.Shoulder*Sign; }
			else if (Label.StartsWith(TEXT("thigh"))) { Pitch = -S.Knees; Roll = Sign*S.Knees*.4; }
			else if (Label.StartsWith(TEXT("calf"))) { Pitch = 2.*S.Knees; Roll = -Sign*S.Knees*.4; }
			else Pitch = -S.Knees;
			const FQuat Offset = FQuat(Right,FMath::DegreesToRadians(Pitch)) *
				FQuat(Forward,FMath::DegreesToRadians(Roll)) * FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw));
			auto& Local = Pose.Tracks[Id][I];
			Local.SetRotation((Frame.Inverse()*Offset*Frame*Local.GetRotation()).GetNormalized());
			P.Add(FVector3f(Local.GetTranslation()));
			Scales.Add(FVector3f(Local.GetScale3D()));
			Q.Add(FQuat4f(Local.GetRotation()));
		}
		if (!Clip->GetDataModel()->IsValidBoneTrackName(Key)) FootmanBake::EnsureTrack(Writer, Key);
		if (!Writer.SetBoneTrackKeys(Key,P,Q,Scales,false)) return false;
	}
	return true;
}

// Align both Blend Space samples to the same leading foot. Reorder the
// entire pose so shoulders and weapons stay in phase with the legs.
static RaiderStride::Cycle MeasureStride(FootmanBake::FPose& Pose, int32 Left, int32 Right, int32 Count)
{
	const FVector Across = (Pose.Bind[Right].GetTranslation()-Pose.Bind[Left].GetTranslation()).GetSafeNormal();
	const FVector Forward = FVector::CrossProduct(Across, FVector::UpVector);
	RaiderStride::Cycle Cycle;
	for (int32 I=0; I<Count; ++I)
	{
		Pose.Sample(I);
		const FVector Span = Pose.World[Left].GetTranslation()-Pose.World[Right].GetTranslation();
		Cycle.Observe(I, FVector::DotProduct(Span,Forward), Span.Z);
	}
	return Cycle;
}

static bool AlignStride(UAnimSequence* Clip, FootmanBake::FPose& Pose, int32 Left, int32 Right, int32 Count, double Speed)
{
	if (Count < 4) return false;
	const RaiderStride::Cycle Cycle = MeasureStride(Pose, Left, Right, Count);
	auto& Writer = Clip->GetController();
	for (int32 Id=0; Id<Pose.Names.Num(); ++Id)
	{
		const FName Key = Pose.Names[Id];
		if (!Clip->GetDataModel()->IsValidBoneTrackName(Key)) continue;
		const auto Original = Pose.Tracks[Id];
		TArray<FVector3f> Positions, Scales;
		TArray<FQuat4f> Rotations;
		for (int32 I=0; I<Count; ++I)
		{
			FTransform Local = Original[Cycle.Source(I, Count)];
			if (I)
			{
				FQuat Q = Local.GetRotation();
				Q.EnforceShortestArcWith(Pose.Tracks[Id][I-1].GetRotation());
				Local.SetRotation(Q);
			}
			Pose.Tracks[Id][I] = Local;
			Positions.Add(FVector3f(Local.GetTranslation()));
			Rotations.Add(FQuat4f(Local.GetRotation()));
			Scales.Add(FVector3f(Local.GetScale3D()));
		}
		if (!Writer.SetBoneTrackKeys(Key,Positions,Rotations,Scales,false)) return false;
	}
	Clip->RateScale = float(Cycle.Rate(Count, Clip->GetPlayLength(), Speed));
	UE_LOG(LogTemp, Display, TEXT("Raider stride %s reversed=%d phase=%d rate=%.2f"), *Clip->GetPathName(),
		int32(Cycle.Backwards()), Cycle.First, Clip->RateScale);
	return true;
}

// Only applied to gameplay duplicates. AI owns horizontal travel.
bool PrepareFootmanTravel(UAnimSequence* Clip, const FString& UnitKind)
{
	const int32 Count = Clip->GetDataModel()->GetNumberOfKeys();
	FootmanBake::FPose Pose;
	if (Count < 2 || !Pose.Read(Clip, Count)) return false;
	const bool bRaider = UnitKind != TEXT("Player") && UnitKind != TEXT("Footman") && UnitKind != TEXT("Archer");
	if (bRaider && !ShapeRaider(Clip, Pose, Count, UnitKind)) return false;
	const int32 Left = Pose.Names.Find(TEXT("foot_l"));
	const int32 Right = Pose.Names.Find(TEXT("foot_r"));
	const int32 Hips = Pose.Names.Find(TEXT("pelvis"));
	if (Left == INDEX_NONE || Right == INDEX_NONE || Hips == INDEX_NONE ||
		!Clip->GetDataModel()->IsValidBoneTrackName(TEXT("pelvis"))) return false;
	const bool bFall = Clip->GetName().EndsWith(TEXT("_Fall"));
	const bool bGait = bRaider && (Clip->GetName().EndsWith(TEXT("_Walk")) || Clip->GetName().EndsWith(TEXT("_Run")));
	auto ContactHeight = [&](const FootmanBake::FPose& Sampled)
	{
		double Height = SoleHeight(Sampled, Left, Right);
		if (bFall)
		{
			for (const TCHAR* Joint : {TEXT("pelvis"),TEXT("chest"),TEXT("head"),TEXT("calf_r"),TEXT("calf_l")})
			{
				const int32 Id = Sampled.Names.Find(FName(Joint));
				if (Id != INDEX_NONE) Height = FMath::Min(Height, Sampled.World[Id].GetTranslation().Z -
					(FString(Joint).StartsWith(TEXT("calf")) ? 8. : 15.));
			}
		}
		return Height;
	};
	auto& Writer = Clip->GetController();
	for (FName Key : {FName(TEXT("base")), FName(TEXT("pelvis"))})
	{
		const int32 Id = Pose.Names.Find(Key);
		if (Id == INDEX_NONE || !Clip->GetDataModel()->IsValidBoneTrackName(Key)) continue;
		const auto& Keys = Pose.Tracks[Id];
		const FVector Start = Keys[0].GetTranslation();
		const FVector Origin = Clip->GetSkeleton()->GetReferenceSkeleton().GetRawRefBonePose()[Id].GetTranslation();
		const FVector Drift = Keys.Last().GetTranslation() - Keys[0].GetTranslation();
		TArray<FVector3f> P, Scales;
		TArray<FQuat4f> Q;
		for (int32 I=0; I<Count; ++I)
		{
			FVector Offset = Keys[I].GetTranslation() - Start - Drift * (double(I)/(Count-1));
			Offset.Z = 0.;
			// Falls are one-shot poses. Keep the hips over the death location
			// and let the limbs and spine perform the collapse.
			FVector Position = bFall ? Origin : Origin + Offset.GetClampedToMaxSize(bGait ? 4. : 14.);
			Position.Z = Keys[I].GetTranslation().Z;
			Pose.Tracks[Id][I].SetTranslation(Position);
			if (Id == Hips)
			{
				Pose.Sample(I);
				if (bFall)
				{
					// Pin in component space even if the imported root turns.
					FVector Pin = Pose.Bind[Hips].GetTranslation() - Pose.World[Hips].GetTranslation();
					Pin.Z = 0.;
					Position += Pose.World[Pose.Parents[Hips]].InverseTransformVector(Pin);
				}
				const FVector Lift(0,0,-ContactHeight(Pose));
				Position += Pose.World[Pose.Parents[Hips]].InverseTransformVector(Lift);
				if (Position.ContainsNaN()) return false;
			}
			Pose.Tracks[Id][I].SetTranslation(Position);
			P.Add(FVector3f(Position));
			Q.Add(FQuat4f(Keys[I].GetRotation()));
			Scales.Add(FVector3f(Keys[I].GetScale3D()));
		}
		if (!Writer.SetBoneTrackKeys(Key,P,Q,Scales,false)) return false;
	}
	if (bGait)
	{
		const bool bRun = Clip->GetName().EndsWith(TEXT("_Run"));
		const double Speed = RaiderStride::Pace(UnitKind == TEXT("Warden"), UnitKind == TEXT("Wisp"), bRun);
		if (!AlignStride(Clip, Pose, Left, Right, Count, Speed)) return false;
	}
	FootmanBake::FPose Check;
	if (!Check.Read(Clip, Count)) return false;
	if (bGait && MeasureStride(Check, Left, Right, Count).Backwards()) return false;
	double Worst = 0.;
	for (int32 I=0; I<Count; ++I)
	{
		Check.Sample(I);
		if (bFall && FVector::Dist2D(Check.World[Hips].GetTranslation(), Check.Bind[Hips].GetTranslation()) > .1)
			return false;
		const double Error = FMath::Abs(ContactHeight(Check));
		if (!FMath::IsFinite(Error)) return false;
		Worst = FMath::Max(Worst, Error);
	}
	UE_LOG(LogTemp, Display, TEXT("Company soles %s max error %.3f cm"), *Clip->GetName(), Worst);
	return Worst < .1;

}

// Read local FK keys once at Play. Never modify the source sequences, the
// loadout asset, or another role's copy of the action table.
namespace FootmanBake
{
static HollowDuel::Review InspectTake(UAnimSequence* Clip, bool Heavy, bool Shield)
{
	FPose Pose;
	const auto* Data = Clip && Clip->GetSkeleton() ? Clip->GetDataModel() : nullptr;
	const int32 Count = Data ? Data->GetNumberOfKeys() : 0;
	if (Count < 2 || !Pose.Read(Clip,Count)) return {};
	const int32 Hip = Pose.Names.Find(TEXT("pelvis")), Neck = Pose.Names.Find(TEXT("neck"));
	const int32 L = Pose.Names.Find(TEXT("upper_l")), R = Pose.Names.Find(TEXT("upper_r"));
	const int32 Hand = Pose.Names.Find(TEXT("hand_r"));
	const int32 CoverHand = Shield ? Pose.Names.Find(TEXT("hand_l")) : Hand;
	if (Hip<0 || Neck<0 || L<0 || R<0 || Hand<0 || CoverHand<0) return {};
	const FVector Right = Pose.Axis(L,R);
	const FVector Forward = FVector::CrossProduct(Right,FVector::UpVector).GetSafeNormal();
	const FVector LocalTip = Pose.Bind[Hand].InverseTransformVector(Forward*(Heavy ? 77. : 83.)+Right*6.);
	HollowDuel::Review Result;
	double Previous = 0.;
	for (int32 I=0; I<Count; ++I)
	{
		Pose.Sample(I);
		const FQuat Turn = Pose.World[Hip].GetRotation()*Pose.Bind[Hip].GetRotation().Inverse();
		const FVector Waist = Turn.RotateVector(Right);
		const FVector Across = Pose.Axis(L,R);
		const double Up = Pose.Axis(Hip,Neck).Z;
		if (Waist.ContainsNaN() || Across.ContainsNaN() || !FMath::IsFinite(Up)) return {};
		Result.Body(Waist.Rotation().Yaw,Across.Rotation().Yaw,Up);
		const FVector Tip = Pose.World[Hand].TransformPosition(LocalTip);
		const double Side = FVector::DotProduct(Tip,Right);
		Result.Blade(double(I)/(Count-1),FVector::DotProduct(Tip,Forward),Side,Tip.Z,Side-Previous);
		const FVector Grip = Pose.World[CoverHand].GetLocation();
		Result.Cover(double(I)/(Count-1),FVector::DotProduct(Grip,Forward),FVector::DotProduct(Grip,Right),Grip.Z);
		Previous = Side;
	}
	return Result;
}
}

bool ReviewCompanyMotion(FCompanyAppearance& Kit, const FString& UnitKind)
{
	struct FCandidate { FName Key; UAnimSequence* Clip; HollowDuel::Review Motion; };
	TArray<FCandidate> Candidates;
	const bool bPinned = Kit.Actions.Contains(TEXT("StrikeAlternate"));
	TArray<FName> Labels;
	Kit.Actions.GetKeys(Labels);
	Labels.Sort(FNameLexicalLess());
	for (FName Key : Labels)
	{
		UAnimSequence* Clip = Kit.Actions.FindChecked(Key).Get();
		const auto Motion = FootmanBake::InspectTake(Clip, UnitKind == TEXT("Warden"),Kit.Shield != nullptr);
		const bool Attack = Key == TEXT("Cut") || Key == TEXT("Reverse") || Key == TEXT("Counter") ||
			Key.ToString().StartsWith(TEXT("Strike"));
		if (Attack) Kit.ContactPhase.Remove(Key);
		const bool Accepted = Attack ? Motion.AllowAttack(bPinned,Key == TEXT("Reverse")) : Motion.Safe(Key == TEXT("Fall"));
		if (!Accepted)
		{
			UE_LOG(LogTemp,Display,TEXT("BHDuel exclude %s %s hip=%.0f shoulders=%.0f upright=%.2f peak=%.2f"),
				*UnitKind,*Key.ToString(),Motion.Hips.Span(),Motion.Shoulders.Span(),Motion.Upright,Motion.Phase);
			// Locomotion is baked into the blend space. Use the map's complete
			// matching rig if its replacement cannot safely play essential poses.
			if (Key == TEXT("Idle") || Key == TEXT("Walk") || Key == TEXT("Run") ||
				Key == TEXT("Fall") || Key == TEXT("Loose") || Key == TEXT("Aim")) return false;
			Kit.Actions.Remove(Key);
		}
		else if (Attack) Candidates.Add(FCandidate{Key,Clip,Motion});
		else if (Key == TEXT("Guard") || Key == TEXT("Parry"))
			Kit.ContactPhase.Add(Key,float(Motion.CoverPhase));
	}
	if (!Kit.Sword) return true;
	for (FName Key : {FName(TEXT("Guard")),FName(TEXT("Parry"))})
	{
		if (Kit.Actions.Contains(Key)) continue;
		const FName Other = Key == TEXT("Guard") ? FName(TEXT("Parry")) : FName(TEXT("Guard"));
		if (!Kit.Actions.Contains(Other)) return false;
		UAnimSequence* Replacement = Kit.Actions.FindChecked(Other).Get();
		const float Phase = Kit.ContactPhase.FindChecked(Other);
		Kit.Actions.Add(Key,Replacement);
		Kit.ContactPhase.Add(Key,Phase);
	}
	if (Candidates.IsEmpty()) return false;
	if (bPinned)
	{
		// Keep approved slots intact. Refill rejected slots exclusively from
		// reviewed clips, including their own timing rather than the old peak.
		const FCandidate* Shortest = &Candidates[0];
		for (const auto& Item : Candidates)
			if (Item.Motion.Hips.Travel + Item.Motion.Shoulders.Travel <
				Shortest->Motion.Hips.Travel + Shortest->Motion.Shoulders.Travel) Shortest = &Item;
		for (FName Label : {FName(TEXT("Cut")), FName(TEXT("Reverse")), FName(TEXT("StrikeAlternate")), FName(TEXT("Counter"))})
		{
			const FCandidate* Selected = Candidates.FindByPredicate([Label](const FCandidate& Item){ return Item.Key == Label; });
			if (!Selected) Selected = Shortest;
			Kit.Actions.Add(Label,Selected->Clip);
			if (Selected->Motion.Strike()) Kit.ContactPhase.Add(Label,float(Selected->Motion.Phase));
			UE_LOG(LogTemp,Display,TEXT("BHDuel %s %s uses %s hip=%.0f shoulders=%.0f"),*UnitKind,*Label.ToString(),
				*Selected->Clip->GetName(),Selected->Motion.Hips.Span(),Selected->Motion.Shoulders.Span());
		}
		return true;
	}
	// Named takes and numbered variants can be duplicates of the same motion.
	// Select on direction and compactness, independent of the FBX file order.
	for (FName Label : {FName(TEXT("Cut")), FName(TEXT("Reverse")), FName(TEXT("Counter"))})
	{
		const bool Reverse = Label != TEXT("Cut");
		const FCandidate* Best = &Candidates[0];
		for (const auto& Item : Candidates)
			if (Item.Motion.Cost(Reverse) < Best->Motion.Cost(Reverse)) Best = &Item;
		Kit.Actions.Add(Label,Best->Clip);
		Kit.ContactPhase.Add(Label,float(Best->Motion.Phase));
		UE_LOG(LogTemp,Display,TEXT("BHDuel %s %s uses %s peak=%.3f"),*UnitKind,*Label.ToString(),
			*Best->Key.ToString(),Best->Motion.Phase);
	}
	return true;
}
#endif
