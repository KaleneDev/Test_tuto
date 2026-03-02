#include "Components/CrowdSpline/CrowdSplineLaneGeneratorComponent.h"

#include "CollisionQueryParams.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"

UCrowdSplineLaneGeneratorComponent::UCrowdSplineLaneGeneratorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UCrowdSplineLaneGeneratorComponent::BuildLaneOffsets(TArray<int32>& OutLaneOffsets) const
{
	OutLaneOffsets.Reset();
	for (int32 Index = LeftLaneCount; Index >= 1; --Index)
	{
		OutLaneOffsets.Add(-Index);
	}
	if (bIncludeCenterLane)
	{
		OutLaneOffsets.Add(0);
	}
	for (int32 Index = 1; Index <= RightLaneCount; ++Index)
	{
		OutLaneOffsets.Add(Index);
	}
	return OutLaneOffsets.Num();
}

FVector UCrowdSplineLaneGeneratorComponent::ProjectPointToGround(const FVector& WorldLocation) const
{
	if (!bProjectLanePointsToGround)
	{
		return WorldLocation;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return WorldLocation;
	}

	const FVector Start = WorldLocation + FVector(0.0f, 0.0f, GroundTraceDistance * 0.5f);
	const FVector End = WorldLocation - FVector(0.0f, 0.0f, GroundTraceDistance);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CrowdLaneGroundTrace), false);
	Params.AddIgnoredActor(GetOwner());

	if (World->LineTraceSingleByChannel(Hit, Start, End, GroundTraceChannel, Params))
	{
		FVector Projected = WorldLocation;
		Projected.Z = Hit.ImpactPoint.Z + GroundOffsetZ;
		return Projected;
	}

	return WorldLocation;
}

void UCrowdSplineLaneGeneratorComponent::ClearGeneratedLanes()
{
	for (USplineComponent* Lane : GeneratedLaneSplines)
	{
		if (Lane)
		{
			Lane->DestroyComponent();
		}
	}
	GeneratedLaneSplines.Reset();
}

void UCrowdSplineLaneGeneratorComponent::RebuildLanesFromSpline(USplineComponent* SourceSpline)
{
	ClearGeneratedLanes();
	if (!SourceSpline)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	const int32 SourcePointCount = SourceSpline->GetNumberOfSplinePoints();
	if (SourcePointCount <= 0)
	{
		return;
	}

	TArray<int32> LaneOffsets;
	BuildLaneOffsets(LaneOffsets);

	for (int32 LaneId = 0; LaneId < LaneOffsets.Num(); ++LaneId)
	{
		const int32 LaneOffsetIndex = LaneOffsets[LaneId];
		const FName LaneName = FName(*FString::Printf(TEXT("CrowdLane_%d"), LaneId));
		USplineComponent* LaneSpline = NewObject<USplineComponent>(Owner, LaneName);
		if (!LaneSpline)
		{
			continue;
		}

		LaneSpline->SetupAttachment(Owner->GetRootComponent());
		LaneSpline->RegisterComponent();
		LaneSpline->SetClosedLoop(SourceSpline->IsClosedLoop(), false);
		LaneSpline->ReparamStepsPerSegment = SourceSpline->ReparamStepsPerSegment;
		LaneSpline->SetDrawDebug(bDrawLaneDebug);

		for (int32 PointIndex = 0; PointIndex < SourcePointCount; ++PointIndex)
		{
			const FVector Point = SourceSpline->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::World);
			const FVector Tangent = SourceSpline->GetTangentAtSplinePoint(PointIndex, ESplineCoordinateSpace::World).GetSafeNormal();
			const FVector Right = FVector::CrossProduct(Tangent, FVector::UpVector).GetSafeNormal();
			const FVector OffsetPoint = Point + (Right * static_cast<float>(LaneOffsetIndex) * LaneSpacing);
			const FVector FinalPoint = ProjectPointToGround(OffsetPoint);
			LaneSpline->AddSplinePoint(FinalPoint, ESplineCoordinateSpace::World, false);
		}

		LaneSpline->UpdateSpline();
		GeneratedLaneSplines.Add(LaneSpline);
	}
}

USplineComponent* UCrowdSplineLaneGeneratorComponent::GetLaneSplineById(int32 LaneId) const
{
	return GeneratedLaneSplines.IsValidIndex(LaneId) ? GeneratedLaneSplines[LaneId] : nullptr;
}

int32 UCrowdSplineLaneGeneratorComponent::GetLaneCount() const
{
	return GeneratedLaneSplines.Num();
}
