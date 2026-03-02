#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CrowdSpline/CrowdSplineTypes.h"
#include "CrowdSplineFollowerComponent.generated.h"

class USplineComponent;

UCLASS(ClassGroup = (CrowdSpline), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class TEST_TUTO_API UCrowdSplineFollowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCrowdSplineFollowerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Follower")
	TObjectPtr<USplineComponent> TargetSpline = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Follower", meta = (ClampMin = "0.0", ClampMax = "5000.0"))
	float SpeedCmPerSec = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Follower")
	FCrowdFrameWindow FrameWindow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Follower")
	ECrowdSplineMovementMode MovementMode = ECrowdSplineMovementMode::Loop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Follower", meta = (ClampMin = "0.0"))
	float StartDistanceOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Follower")
	bool bAlignToSpline = true;

	UFUNCTION(BlueprintCallable, Category = "Crowd|Follower")
	void SetFollowSpline(USplineComponent* InSpline);

	UFUNCTION(BlueprintCallable, Category = "Crowd|Follower")
	void ResetFollowerProgress();

	UFUNCTION(BlueprintPure, Category = "Crowd|Follower")
	float GetDistanceOnSpline() const { return CurrentDistanceOnSpline; }

private:
	float GetClampedPlaybackAlpha(float TimeSeconds) const;

private:
	float CurrentDistanceOnSpline = 0.0f;
};

