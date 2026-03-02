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
			Lane->ClearSplinePoints(false);
			Lane->SetClosedLoop(false, false);
			Lane->SetVisibility(false);
			Lane->SetHiddenInGame(true);
			Lane->SetDrawDebug(false);
			Lane->UpdateSpline();
		}
	}
	ActiveLaneCount = 0;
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
	const int32 DesiredLaneCount = BuildLaneOffsets(LaneOffsets);
	ActiveLaneCount = DesiredLaneCount;

	if (GeneratedLaneSplines.Num() < DesiredLaneCount)
	{
		for (int32 Index = GeneratedLaneSplines.Num(); Index < DesiredLaneCount; ++Index)
		{
			const FName LaneName = FName(*FString::Printf(TEXT("CrowdLane_%d"), Index));
			USplineComponent* LaneSpline = NewObject<USplineComponent>(Owner, LaneName);
			if (!LaneSpline)
			{
				continue;
			}

			LaneSpline->SetupAttachment(Owner->GetRootComponent());
			LaneSpline->RegisterComponent();
			GeneratedLaneSplines.Add(LaneSpline);
		}
	}

	for (int32 LaneId = 0; LaneId < DesiredLaneCount; ++LaneId)
	{
		const int32 LaneOffsetIndex = LaneOffsets[LaneId];
		USplineComponent* LaneSpline = GeneratedLaneSplines.IsValidIndex(LaneId) ? GeneratedLaneSplines[LaneId] : nullptr;
		if (!LaneSpline)
		{
			continue;
		}

		LaneSpline->ClearSplinePoints(false);
		LaneSpline->SetClosedLoop(SourceSpline->IsClosedLoop(), false);
		LaneSpline->ReparamStepsPerSegment = SourceSpline->ReparamStepsPerSegment;
		LaneSpline->SetVisibility(true);
		LaneSpline->SetHiddenInGame(false);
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
	}

	for (int32 LaneId = DesiredLaneCount; LaneId < GeneratedLaneSplines.Num(); ++LaneId)
	{
		USplineComponent* LaneSpline = GeneratedLaneSplines[LaneId];
		if (!LaneSpline)
		{
			continue;
		}

		LaneSpline->ClearSplinePoints(false);
		LaneSpline->SetClosedLoop(false, false);
		LaneSpline->SetVisibility(false);
		LaneSpline->SetHiddenInGame(true);
		LaneSpline->SetDrawDebug(false);
		LaneSpline->UpdateSpline();
	}
}

USplineComponent* UCrowdSplineLaneGeneratorComponent::GetLaneSplineById(int32 LaneId) const
{
	if (LaneId < 0 || LaneId >= ActiveLaneCount)
	{
		return nullptr;
	}
	return GeneratedLaneSplines.IsValidIndex(LaneId) ? GeneratedLaneSplines[LaneId] : nullptr;
}

int32 UCrowdSplineLaneGeneratorComponent::GetLaneCount() const
{
	return ActiveLaneCount;
}
