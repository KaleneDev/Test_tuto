#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CrowdSpline/CrowdSplineTypes.h"
#include "CrowdSplineAssignmentComponent.generated.h"

UCLASS(ClassGroup = (CrowdSpline), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class TEST_TUTO_API UCrowdSplineAssignmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCrowdSplineAssignmentComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign")
	ECrowdAssignmentMode AssignmentMode = ECrowdAssignmentMode::Manual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign")
	TArray<TObjectPtr<AActor>> ActorsToAssign;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign", meta = (EditCondition = "AssignmentMode == ECrowdAssignmentMode::Manual"))
	TArray<FCrowdFollowerAssignment> ManualAssignments;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign", meta = (EditCondition = "AssignmentMode != ECrowdAssignmentMode::Manual"))
	float DefaultSpeedCmPerSec = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign", meta = (EditCondition = "AssignmentMode != ECrowdAssignmentMode::Manual"))
	FCrowdFrameWindow DefaultFrameWindow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign", meta = (EditCondition = "AssignmentMode != ECrowdAssignmentMode::Manual"))
	ECrowdSplineMovementMode DefaultMovementMode = ECrowdSplineMovementMode::Loop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign", meta = (EditCondition = "AssignmentMode != ECrowdAssignmentMode::Manual"))
	int32 RandomSeed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Assign", meta = (EditCondition = "AssignmentMode == ECrowdAssignmentMode::WeightedRandom"))
	TArray<float> LaneWeights;

	UFUNCTION(BlueprintCallable, Category = "Crowd|Assign")
	void BuildResolvedAssignments(int32 LaneCount, TArray<FCrowdResolvedFollowerAssignment>& OutResolvedAssignments) const;

private:
	int32 PickWeightedLaneId(const TArray<float>& Weights, FRandomStream& Stream) const;
};

