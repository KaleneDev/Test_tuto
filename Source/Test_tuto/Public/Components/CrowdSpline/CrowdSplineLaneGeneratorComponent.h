#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CrowdSplineLaneGeneratorComponent.generated.h"

class USplineComponent;

UCLASS(ClassGroup = (CrowdSpline), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class TEST_TUTO_API UCrowdSplineLaneGeneratorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCrowdSplineLaneGeneratorComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes", meta = (ClampMin = "0", ClampMax = "64"))
	int32 LeftLaneCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes", meta = (ClampMin = "0", ClampMax = "64"))
	int32 RightLaneCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes")
	bool bIncludeCenterLane = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes", meta = (ClampMin = "10.0", ClampMax = "2000.0"))
	float LaneSpacing = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes")
	bool bProjectLanePointsToGround = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes", meta = (EditCondition = "bProjectLanePointsToGround"))
	TEnumAsByte<ECollisionChannel> GroundTraceChannel = ECC_WorldStatic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes", meta = (EditCondition = "bProjectLanePointsToGround", ClampMin = "100.0", ClampMax = "1000000.0"))
	float GroundTraceDistance = 100000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Lanes", meta = (EditCondition = "bProjectLanePointsToGround", ClampMin = "-1000.0", ClampMax = "1000.0"))
	float GroundOffsetZ = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Debug")
	bool bDrawLaneDebug = true;

	UFUNCTION(BlueprintCallable, Category = "Crowd|Lanes")
	void RebuildLanesFromSpline(USplineComponent* SourceSpline);

	UFUNCTION(BlueprintCallable, Category = "Crowd|Lanes")
	void ClearGeneratedLanes();

	UFUNCTION(BlueprintPure, Category = "Crowd|Lanes")
	USplineComponent* GetLaneSplineById(int32 LaneId) const;

	UFUNCTION(BlueprintPure, Category = "Crowd|Lanes")
	int32 GetLaneCount() const;

	const TArray<TObjectPtr<USplineComponent>>& GetGeneratedLanes() const { return GeneratedLaneSplines; }

private:
	FVector ProjectPointToGround(const FVector& WorldLocation) const;

	int32 BuildLaneOffsets(TArray<int32>& OutLaneOffsets) const;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USplineComponent>> GeneratedLaneSplines;

	UPROPERTY(Transient)
	int32 ActiveLaneCount = 0;
};
