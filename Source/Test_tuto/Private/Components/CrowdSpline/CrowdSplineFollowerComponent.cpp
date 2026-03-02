#include "Components/CrowdSpline/CrowdSplineFollowerComponent.h"

#include "Components/SplineComponent.h"

UCrowdSplineFollowerComponent::UCrowdSplineFollowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UCrowdSplineFollowerComponent::SetFollowSpline(USplineComponent* InSpline)
{
	TargetSpline = InSpline;
	ResetFollowerProgress();
}

void UCrowdSplineFollowerComponent::ResetFollowerProgress()
{
	CurrentDistanceOnSpline = StartDistanceOffset;
}

float UCrowdSplineFollowerComponent::GetClampedPlaybackAlpha(const float TimeSeconds) const
{
	const float FPS = FMath::Max(1.0f, FrameWindow.FramesPerSecond);
	const float StartSec = static_cast<float>(FrameWindow.StartFrame) / FPS;
	const float EndSec = static_cast<float>(FrameWindow.EndFrame) / FPS;
	if (EndSec <= StartSec)
	{
		return 0.0f;
	}
	if (TimeSeconds < StartSec)
	{
		return 0.0f;
	}
	if (TimeSeconds > EndSec)
	{
		return 1.0f;
	}
	return (TimeSeconds - StartSec) / (EndSec - StartSec);
}

void UCrowdSplineFollowerComponent::TickComponent(
	const float DeltaTime,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetSpline || !GetOwner())
	{
		return;
	}

	const float SplineLength = TargetSpline->GetSplineLength();
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float WorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const float Alpha = GetClampedPlaybackAlpha(WorldTime);
	if (Alpha <= 0.0f)
	{
		return;
	}

	CurrentDistanceOnSpline += SpeedCmPerSec * DeltaTime;

	float DistanceForSample = CurrentDistanceOnSpline;
	switch (MovementMode)
	{
	case ECrowdSplineMovementMode::OneShot:
		DistanceForSample = FMath::Clamp(CurrentDistanceOnSpline, 0.0f, SplineLength);
		break;

	case ECrowdSplineMovementMode::Loop:
		DistanceForSample = FMath::Fmod(CurrentDistanceOnSpline, SplineLength);
		if (DistanceForSample < 0.0f)
		{
			DistanceForSample += SplineLength;
		}
		break;

	case ECrowdSplineMovementMode::PingPong:
	{
		const float FullCycle = SplineLength * 2.0f;
		float CycleDistance = FMath::Fmod(CurrentDistanceOnSpline, FullCycle);
		if (CycleDistance < 0.0f)
		{
			CycleDistance += FullCycle;
		}
		DistanceForSample = CycleDistance <= SplineLength ? CycleDistance : (FullCycle - CycleDistance);
		break;
	}
	}

	const FVector Position = TargetSpline->GetLocationAtDistanceAlongSpline(DistanceForSample, ESplineCoordinateSpace::World);
	GetOwner()->SetActorLocation(Position);

	if (bAlignToSpline)
	{
		const FRotator Rotation = TargetSpline->GetRotationAtDistanceAlongSpline(DistanceForSample, ESplineCoordinateSpace::World);
		GetOwner()->SetActorRotation(Rotation);
	}
}

