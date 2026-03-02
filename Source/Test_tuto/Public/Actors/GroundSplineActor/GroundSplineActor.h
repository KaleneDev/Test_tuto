#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SplineComponent.h"
#include "GroundSplineActor.generated.h"

#if WITH_EDITOR
struct FPropertyChangedEvent;
#endif

UENUM(BlueprintType)
enum class EGroundSplinePreset : uint8
{
	Balanced UMETA(DisplayName = "Balanced"),
	HighQuality UMETA(DisplayName = "High Quality"),
	Performance UMETA(DisplayName = "Performance"),
	Debug UMETA(DisplayName = "Debug")
};

UCLASS(Blueprintable)
class TEST_TUTO_API AGroundSplineActor : public AActor
{
	GENERATED_BODY()

public:
	AGroundSplineActor();
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override;

	/** Runtime/path spline (generated with terrain subdivisions). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spline")
	TObjectPtr<USplineComponent> SplineComponent;

	/** Editable control spline used to place manual points only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spline")
	TObjectPtr<USplineComponent> ControlSplineComponent;

	/** Enable/disable point projection to ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap")
	bool bSnapToGround = true;

	/** Enable quick preset workflow for easier setup in Details panel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Quick Setup")
	bool bUsePresetSettings = false;

	/** Preset profile used when applying quick setup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Quick Setup", meta = (EditCondition = "bUsePresetSettings"))
	EGroundSplinePreset PresetProfile = EGroundSplinePreset::Balanced;

	/** Apply custom colors for spline display in viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display")
	bool bUseCustomSplineColors = true;

	/** Color used for unselected spline segments in viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display", meta = (EditCondition = "bUseCustomSplineColors"))
	FLinearColor UnselectedSplineColor = FLinearColor::Gray;

	/** Color used for selected spline segments in viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display", meta = (EditCondition = "bUseCustomSplineColors"))
	FLinearColor SelectedSplineColor = FLinearColor::Yellow;

	/** Color used for spline tangents in viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display", meta = (EditCondition = "bUseCustomSplineColors"))
	FLinearColor TangentSplineColor = FLinearColor(0.2f, 0.7f, 1.0f, 1.0f);

	/** Visual size for generated/intermediate spline display in viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float SplinePointVisualSize = 2.0f;

	/** Reparameterization density used by both splines (engine "Reparam Steps Per Segment"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display", meta = (ClampMin = "2", ClampMax = "256"))
	int32 ReparamStepsPerSegment = 16;

	/** Color used by manual control spline (unselected). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Control")
	FLinearColor ControlUnselectedColor = FLinearColor(1.0f, 0.45f, 0.1f, 1.0f);

	/** Color used by manual control spline (selected). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Control")
	FLinearColor ControlSelectedColor = FLinearColor(1.0f, 0.7f, 0.2f, 1.0f);

	/** Control spline visual width (keep small so it does not obscure generated path). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Control", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float ControlSplineVisualSize = 0.5f;

	/** Show only control points (hide control line and tangents). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Control")
	bool bControlPointsOnly = true;

	/** Draw custom point markers in viewport (visual only, not selectable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Markers")
	bool bDrawPointMarkers = false;

	/** Marker color for manual control points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Markers")
	FLinearColor ControlPointMarkerColor = FLinearColor(1.0f, 0.6f, 0.1f, 1.0f);

	/** Marker color for virtual/intermediate points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Markers")
	FLinearColor IntermediatePointMarkerColor = FLinearColor(0.2f, 0.8f, 1.0f, 1.0f);

	/** Marker size for manual control points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Markers", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float ControlPointMarkerSize = 18.0f;

	/** Marker size for virtual/intermediate points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Markers", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float IntermediatePointMarkerSize = 8.0f;

	/** Use Unreal editor real spline handle size override (selectable points). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Control")
	bool bUseRealControlPointSizeOverride = true;

	/** Global editor size adjustment for real selectable spline points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display|Control", meta = (EditCondition = "bUseRealControlPointSizeOverride", ClampMin = "0.0", ClampMax = "64.0"))
	float RealControlPointSizeAdjustment = 18.0f;

	/** Override editor global spline point size (selection dots/handles). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display")
	bool bOverrideEditorSplinePointSize = false;

	/** Global editor adjustment for selected spline point size (affects all splines in editor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display", meta = (EditCondition = "bOverrideEditorSplinePointSize", ClampMin = "0.0", ClampMax = "64.0"))
	float EditorSplinePointSizeAdjustment = 10.0f;

	/** Collision channel used by line trace. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_WorldStatic;

	/** Max downward line trace distance in cm. Increase this if points are far above the ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap", meta = (ClampMin = "100", ClampMax = "1000000"))
	float TraceDistance = 100000.f;

	/** Positive Z offset applied to trace origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap", meta = (ClampMin = "0", ClampMax = "500"))
	float TraceOriginOffset = 50.f;

	/** If true, trace from above to below to catch terrain both above and below current point. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap")
	bool bTraceBothDirections = true;

	/** Upward trace distance in cm used when bTraceBothDirections is true. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap", meta = (EditCondition = "bTraceBothDirections", ClampMin = "100", ClampMax = "1000000"))
	float UpwardTraceDistance = 100000.f;

	/** Additional Z offset applied after ground hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap", meta = (ClampMin = "-1000", ClampMax = "1000"))
	float GroundOffsetZ = 0.f;

	/** Draw trace debug lines. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap")
	bool bDrawDebugTrace = false;

	/** Number of virtual non-editable points inserted between two manual points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap", meta = (ClampMin = "0", ClampMax = "512"))
	int32 SubdivisionsPerSegment = 8;

	/** Show control spline in editor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Display")
	bool bShowControlSpline = true;

	/** Reproject in construction script. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap")
	bool bUpdateInConstruction = true;

	/** Reproject when properties change in editor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spline|Snap")
	bool bUpdateOnSplineChanged = true;

	/** Project one spline point to ground if snapping is enabled. */
	UFUNCTION(BlueprintCallable, Category = "Spline")
	void SnapSplinePointToGround(int32 PointIndex);

	/** Project all spline points to ground if snapping is enabled. */
	UFUNCTION(BlueprintCallable, Category = "Spline")
	void UpdateSplinePointsToGround();

	/** Add a point in world space. If snapping is enabled, this point is projected to ground. */
	UFUNCTION(BlueprintCallable, Category = "Spline")
	void AddSplinePointWorld(FVector WorldLocation);

	/** Remove the last spline point. */
	UFUNCTION(BlueprintCallable, Category = "Spline")
	void RemoveLastSplinePoint();

	/** Returns world position of a point with optional snap projection. */
	UFUNCTION(BlueprintPure, Category = "Spline")
	FVector GetPointPositionAtGround(int32 PointIndex) const;

	/** Manual editor button to re-run snap logic. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Spline")
	void ReSnapNow();

	/** Apply selected quick preset values to simplify configuration. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Spline|Quick Setup")
	void ApplyPresetProfile();

	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

protected:
	/** Apply viewport display settings (colors, point size). */
	void ApplySplineDisplaySettings();

	/** Rebuild runtime/path spline from control points and virtual subdivisions. */
	void RebuildPathSplineFromControl();

	/** Return snapped world location if enabled/hit, otherwise returns input location. */
	FVector GetSnappedWorldLocation(const FVector& InWorldLocation) const;

	/** Draw debug markers for manual and intermediate points. */
	void DrawPointMarkers() const;

	/** Downward trace from world location. Returns true and hit location on success. */
	bool TraceGroundAt(const FVector& WorldLocation, FHitResult& OutHit) const;
};
