#include "Actors/CrowdSpline/CrowdSplineManagerActor.h"

#include "Components/CrowdSpline/CrowdSplineAssignmentComponent.h"
#include "Components/CrowdSpline/CrowdSplineFollowerComponent.h"
#include "Components/CrowdSpline/CrowdSplineLaneGeneratorComponent.h"
#include "Components/SplineComponent.h"
#include "CrowdSpline/CrowdSplineTypes.h"

ACrowdSplineManagerActor::ACrowdSplineManagerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	MasterSplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("MasterSpline"));
	MasterSplineComponent->SetupAttachment(SceneRoot);
	MasterSplineComponent->SetDrawDebug(true);

	LaneGeneratorComponent = CreateDefaultSubobject<UCrowdSplineLaneGeneratorComponent>(TEXT("LaneGenerator"));
	AssignmentComponent = CreateDefaultSubobject<UCrowdSplineAssignmentComponent>(TEXT("Assignment"));
}

void ACrowdSplineManagerActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (bAutoRebuildInConstruction)
	{
		RebuildCrowdSystem();
	}
}

void ACrowdSplineManagerActor::RebuildCrowdSystem()
{
	if (!LaneGeneratorComponent || !MasterSplineComponent)
	{
		return;
	}

	LaneGeneratorComponent->RebuildLanesFromSpline(MasterSplineComponent);

	if (bApplyAssignmentsOnRebuild)
	{
		ApplyAssignmentsToFollowers();
	}
}

void ACrowdSplineManagerActor::ApplyAssignmentsToFollowers()
{
	if (!LaneGeneratorComponent || !AssignmentComponent)
	{
		return;
	}

	TArray<FCrowdResolvedFollowerAssignment> ResolvedAssignments;
	AssignmentComponent->BuildResolvedAssignments(LaneGeneratorComponent->GetLaneCount(), ResolvedAssignments);
	for (const FCrowdResolvedFollowerAssignment& Assignment : ResolvedAssignments)
	{
		if (!Assignment.Actor)
		{
			continue;
		}

		USplineComponent* LaneSpline = LaneGeneratorComponent->GetLaneSplineById(Assignment.LaneId);
		if (!LaneSpline)
		{
			continue;
		}

		UCrowdSplineFollowerComponent* Follower = Assignment.Actor->FindComponentByClass<UCrowdSplineFollowerComponent>();
		if (!Follower)
		{
			Follower = NewObject<UCrowdSplineFollowerComponent>(Assignment.Actor, TEXT("CrowdSplineFollower"));
			if (!Follower)
			{
				continue;
			}
			Follower->RegisterComponent();
		}

		Follower->SpeedCmPerSec = Assignment.SpeedCmPerSec;
		Follower->FrameWindow = Assignment.FrameWindow;
		Follower->MovementMode = Assignment.MovementMode;
		Follower->StartDistanceOffset = Assignment.StartDistanceOffset;
		Follower->SetFollowSpline(LaneSpline);
	}
}

USplineComponent* ACrowdSplineManagerActor::GetLaneSplineById(const int32 LaneId) const
{
	return LaneGeneratorComponent ? LaneGeneratorComponent->GetLaneSplineById(LaneId) : nullptr;
}

