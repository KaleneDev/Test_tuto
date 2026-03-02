#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrowdSplineManagerActor.generated.h"

class UCrowdSplineAssignmentComponent;
class UCrowdSplineLaneGeneratorComponent;
class USceneComponent;
class USplineComponent;

UCLASS(Blueprintable)
class TEST_TUTO_API ACrowdSplineManagerActor : public AActor
{
	GENERATED_BODY()

public:
	ACrowdSplineManagerActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crowd")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crowd")
	TObjectPtr<USplineComponent> MasterSplineComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crowd")
	TObjectPtr<UCrowdSplineLaneGeneratorComponent> LaneGeneratorComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crowd")
	TObjectPtr<UCrowdSplineAssignmentComponent> AssignmentComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	bool bAutoRebuildInConstruction = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	bool bApplyAssignmentsOnRebuild = true;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Crowd")
	void RebuildCrowdSystem();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Crowd")
	void ApplyAssignmentsToFollowers();

	UFUNCTION(BlueprintPure, Category = "Crowd")
	USplineComponent* GetLaneSplineById(int32 LaneId) const;
};
