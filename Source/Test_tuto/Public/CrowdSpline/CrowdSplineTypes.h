#pragma once

#include "CoreMinimal.h"
#include "CrowdSplineTypes.generated.h"

UENUM(BlueprintType)
enum class ECrowdSplineMovementMode : uint8
{
	OneShot UMETA(DisplayName = "One Shot"),
	Loop UMETA(DisplayName = "Loop"),
	PingPong UMETA(DisplayName = "Ping Pong")
};

UENUM(BlueprintType)
enum class ECrowdAssignmentMode : uint8
{
	Manual UMETA(DisplayName = "Manual"),
	Random UMETA(DisplayName = "Random"),
	WeightedRandom UMETA(DisplayName = "Weighted Random")
};

USTRUCT(BlueprintType)
struct TEST_TUTO_API FCrowdFrameWindow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	int32 StartFrame = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	int32 EndFrame = 240;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd", meta = (ClampMin = "1.0", ClampMax = "240.0"))
	float FramesPerSecond = 30.0f;
};

USTRUCT(BlueprintType)
struct TEST_TUTO_API FCrowdFollowerAssignment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	TObjectPtr<AActor> Actor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd", meta = (ClampMin = "0"))
	int32 LaneId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd", meta = (ClampMin = "0.0", ClampMax = "5000.0"))
	float SpeedCmPerSec = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	FCrowdFrameWindow FrameWindow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
	ECrowdSplineMovementMode MovementMode = ECrowdSplineMovementMode::Loop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd", meta = (ClampMin = "0.0"))
	float StartDistanceOffset = 0.0f;
};

USTRUCT(BlueprintType)
struct TEST_TUTO_API FCrowdResolvedFollowerAssignment
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Crowd")
	TObjectPtr<AActor> Actor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Crowd")
	int32 LaneId = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Crowd")
	float SpeedCmPerSec = 300.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Crowd")
	FCrowdFrameWindow FrameWindow;

	UPROPERTY(BlueprintReadOnly, Category = "Crowd")
	ECrowdSplineMovementMode MovementMode = ECrowdSplineMovementMode::Loop;

	UPROPERTY(BlueprintReadOnly, Category = "Crowd")
	float StartDistanceOffset = 0.0f;
};

