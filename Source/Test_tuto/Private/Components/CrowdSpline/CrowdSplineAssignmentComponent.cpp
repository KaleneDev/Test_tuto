#include "Components/CrowdSpline/CrowdSplineAssignmentComponent.h"

UCrowdSplineAssignmentComponent::UCrowdSplineAssignmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UCrowdSplineAssignmentComponent::PickWeightedLaneId(const TArray<float>& Weights, FRandomStream& Stream) const
{
	float TotalWeight = 0.0f;
	for (const float Weight : Weights)
	{
		TotalWeight += FMath::Max(0.0f, Weight);
	}
	if (TotalWeight <= KINDA_SMALL_NUMBER)
	{
		return 0;
	}

	float Pick = Stream.FRandRange(0.0f, TotalWeight);
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		Pick -= FMath::Max(0.0f, Weights[Index]);
		if (Pick <= 0.0f)
		{
			return Index;
		}
	}

	return 0;
}

void UCrowdSplineAssignmentComponent::BuildResolvedAssignments(
	const int32 LaneCount,
	TArray<FCrowdResolvedFollowerAssignment>& OutResolvedAssignments) const
{
	OutResolvedAssignments.Reset();
	if (LaneCount <= 0)
	{
		return;
	}

	if (AssignmentMode == ECrowdAssignmentMode::Manual)
	{
		for (const FCrowdFollowerAssignment& Assignment : ManualAssignments)
		{
			if (!Assignment.Actor)
			{
				continue;
			}

			FCrowdResolvedFollowerAssignment Resolved;
			Resolved.Actor = Assignment.Actor;
			Resolved.LaneId = FMath::Clamp(Assignment.LaneId, 0, LaneCount - 1);
			Resolved.SpeedCmPerSec = Assignment.SpeedCmPerSec;
			Resolved.FrameWindow = Assignment.FrameWindow;
			Resolved.MovementMode = Assignment.MovementMode;
			Resolved.StartDistanceOffset = Assignment.StartDistanceOffset;
			OutResolvedAssignments.Add(Resolved);
		}
		return;
	}

	FRandomStream Stream(RandomSeed);
	for (AActor* Actor : ActorsToAssign)
	{
		if (!Actor)
		{
			continue;
		}

		FCrowdResolvedFollowerAssignment Resolved;
		Resolved.Actor = Actor;
		Resolved.SpeedCmPerSec = DefaultSpeedCmPerSec;
		Resolved.FrameWindow = DefaultFrameWindow;
		Resolved.MovementMode = DefaultMovementMode;
		Resolved.StartDistanceOffset = 0.0f;

		if (AssignmentMode == ECrowdAssignmentMode::WeightedRandom)
		{
			TArray<float> Weights;
			Weights.Init(1.0f, LaneCount);
			for (int32 Index = 0; Index < FMath::Min(LaneWeights.Num(), LaneCount); ++Index)
			{
				Weights[Index] = LaneWeights[Index];
			}
			Resolved.LaneId = FMath::Clamp(PickWeightedLaneId(Weights, Stream), 0, LaneCount - 1);
		}
		else
		{
			Resolved.LaneId = Stream.RandRange(0, LaneCount - 1);
		}

		OutResolvedAssignments.Add(Resolved);
	}
}

