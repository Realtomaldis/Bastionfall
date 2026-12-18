#include "Blackthorn/CompanyAnimInstance.h"
#include "Blackthorn/DuelReview.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"

void UCompanyAnimInstance::PlayTimedAction(UAnimSequence* Take, float Phase, float Age,
	float Hit, float Duration, float Blend)
{
	if (!Take || Age >= Duration || Phase <= 0.f || Phase >= 1.f || Hit <= 0.f || Hit >= Duration) return;
	const HollowDuel::Timing Clock(Take->GetPlayLength(),Phase,Hit,Duration);
	const float Scale = FMath::Max(.01f,Take->RateScale);
	const float Rate = float(Age < Hit ? Clock.Before : Clock.After)/Scale;
	auto* Strike = PlaySlotAnimationAsDynamicMontage(Take,TEXT("DefaultSlot"),Blend,.16f,Rate,
		1,-1.f,float(Clock.Position(Age,Hit)));
	StrikeMontage = Age < Hit ? Strike : nullptr;
	StrikePeak = float(Clock.Peak);
	RecoveryRate = float(Clock.After)/Scale;
}

void UCompanyAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (auto* Strike = StrikeMontage.Get())
	{
		// Never retime the replacement guard, recoil or death montage.
		if (!Montage_IsPlaying(Strike)) StrikeMontage.Reset();
		else if (Montage_GetPosition(Strike) >= StrikePeak)
		{
			Montage_SetPlayRate(Strike,RecoveryRate);
			StrikeMontage.Reset();
		}
	}
}
