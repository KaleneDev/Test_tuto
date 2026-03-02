#include "Actors/GroundSplineActor/GroundSplineActor.h"

#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "Settings/LevelEditorViewportSettings.h"
#endif

AGroundSplineActor::AGroundSplineActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	SplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(SplineComponent);
	SplineComponent->SetIsVisualizationComponent(true);
	SplineComponent->SetDrawDebug(true);
	SplineComponent->SetVisibility(true);

	ControlSplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("ControlSpline"));
	ControlSplineComponent->SetupAttachment(SplineComponent);
	ControlSplineComponent->SetIsVisualizationComponent(false);
	ControlSplineComponent->SetDrawDebug(true);
	ControlSplineComponent->SetVisibility(true);

	SplineComponent->SetClosedLoop(false);
	ControlSplineComponent->SetClosedLoop(false);
	ApplySplineDisplaySettings();
}

void AGroundSplineActor::ApplySplineDisplaySettings()
{
	if (!SplineComponent || !ControlSplineComponent)
	{
		return;
	}

	ControlSplineComponent->SetDrawDebug(bShowControlSpline);
	ControlSplineComponent->SetVisibility(bShowControlSpline);

	// Generated path spline style.
	SplineComponent->ScaleVisualizationWidth = SplinePointVisualSize;
	SplineComponent->ReparamStepsPerSegment = ReparamStepsPerSegment;
	if (bUseCustomSplineColors)
	{
		SplineComponent->SetUnselectedSplineSegmentColor(UnselectedSplineColor);
		SplineComponent->SetSelectedSplineSegmentColor(SelectedSplineColor);
		SplineComponent->SetTangentColor(TangentSplineColor);
	}

	// Manual control spline style.
	ControlSplineComponent->ReparamStepsPerSegment = ReparamStepsPerSegment;
	ControlSplineComponent->ScaleVisualizationWidth = bControlPointsOnly ? 0.01f : ControlSplineVisualSize;
	ControlSplineComponent->SetUnselectedSplineSegmentColor(ControlUnselectedColor);
	ControlSplineComponent->SetSelectedSplineSegmentColor(ControlSelectedColor);
	ControlSplineComponent->SetTangentColor(ControlSelectedColor);

#if WITH_EDITOR
	if (bUseRealControlPointSizeOverride)
	{
		ULevelEditorViewportSettings* ViewportSettings = GetMutableDefault<ULevelEditorViewportSettings>();
		if (ViewportSettings && !FMath::IsNearlyEqual(ViewportSettings->SelectedSplinePointSizeAdjustment, RealControlPointSizeAdjustment))
		{
			ViewportSettings->SelectedSplinePointSizeAdjustment = RealControlPointSizeAdjustment;
			ViewportSettings->SaveConfig();
		}
	}

	if (!bUseRealControlPointSizeOverride && bOverrideEditorSplinePointSize)
	{
		ULevelEditorViewportSettings* ViewportSettings = GetMutableDefault<ULevelEditorViewportSettings>();
		if (ViewportSettings && !FMath::IsNearlyEqual(ViewportSettings->SelectedSplinePointSizeAdjustment, EditorSplinePointSizeAdjustment))
		{
			ViewportSettings->SelectedSplinePointSizeAdjustment = EditorSplinePointSizeAdjustment;
			ViewportSettings->SaveConfig();
		}
	}
#endif

	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	SplineComponent->GetOnSplineDisplayChanged().Broadcast();
	if (bShowControlSpline)
	{
		ControlSplineComponent->GetOnSplineDisplayChanged().Broadcast();
	}
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

void AGroundSplineActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
#if WITH_EDITOR
	if (!GetWorld())
	{
		return;
	}

	// Keep editor markers visible and refreshed while moving spline points.
	if (bDrawPointMarkers)
	{
		DrawPointMarkers();
	}
#endif
}

bool AGroundSplineActor::ShouldTickIfViewportsOnly() const
{
	return true;
}

void AGroundSplineActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySplineDisplaySettings();

	if (bUpdateInConstruction)
	{
		UpdateSplinePointsToGround();
	}
	else
	{
		RebuildPathSplineFromControl();
	}

#if WITH_EDITOR
	if (bDrawPointMarkers)
	{
		DrawPointMarkers();
	}
#endif
}

#if WITH_EDITOR
void AGroundSplineActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	const bool bPresetChanged =
		PropertyName == GET_MEMBER_NAME_CHECKED(AGroundSplineActor, bUsePresetSettings) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGroundSplineActor, PresetProfile);
	if (bUsePresetSettings && bPresetChanged)
	{
		ApplyPresetProfile();
	}

	ApplySplineDisplaySettings();

	if (bUpdateOnSplineChanged)
	{
		UpdateSplinePointsToGround();
	}
	else
	{
		RebuildPathSplineFromControl();
	}

	if (bDrawPointMarkers)
	{
		DrawPointMarkers();
	}
}
#endif

FVector AGroundSplineActor::GetSnappedWorldLocation(const FVector& InWorldLocation) const
{
	if (!bSnapToGround)
	{
		return InWorldLocation;
	}

	FHitResult Hit;
	if (TraceGroundAt(InWorldLocation, Hit))
	{
		FVector OutLocation = InWorldLocation;
		OutLocation.Z = Hit.ImpactPoint.Z + GroundOffsetZ;
		return OutLocation;
	}

	return InWorldLocation;
}

void AGroundSplineActor::DrawPointMarkers() const
{
	UWorld* World = GetWorld();
	if (!World || !ControlSplineComponent)
	{
		return;
	}

	// Control points (manual) - larger markers.
	const int32 ControlPointCount = ControlSplineComponent->GetNumberOfSplinePoints();
	for (int32 PointIndex = 0; PointIndex < ControlPointCount; ++PointIndex)
	{
		const FVector P = ControlSplineComponent->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::World);
		DrawDebugPoint(World, P, ControlPointMarkerSize, ControlPointMarkerColor.ToFColor(true), false, 0.1f, 0);
	}

	// Intermediate points - smaller markers.
	if (SubdivisionsPerSegment <= 0 || ControlPointCount < 2)
	{
		return;
	}

	const bool bClosedLoop = ControlSplineComponent->IsClosedLoop();
	const int32 SegmentCount = bClosedLoop ? ControlPointCount : ControlPointCount - 1;
	const float SplineLength = ControlSplineComponent->GetSplineLength();
	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const int32 StartIndex = SegmentIndex;
		const int32 EndIndex = (SegmentIndex + 1) % ControlPointCount;

		float StartDistance = ControlSplineComponent->GetDistanceAlongSplineAtSplinePoint(StartIndex);
		float EndDistance = ControlSplineComponent->GetDistanceAlongSplineAtSplinePoint(EndIndex);
		if (bClosedLoop && EndDistance < StartDistance)
		{
			EndDistance += SplineLength;
		}

		for (int32 SubdivisionIndex = 1; SubdivisionIndex <= SubdivisionsPerSegment; ++SubdivisionIndex)
		{
			const float Alpha = static_cast<float>(SubdivisionIndex) / static_cast<float>(SubdivisionsPerSegment + 1);
			float SampleDistance = FMath::Lerp(StartDistance, EndDistance, Alpha);
			if (bClosedLoop && SampleDistance > SplineLength)
			{
				SampleDistance -= SplineLength;
			}
			const FVector Intermediate = ControlSplineComponent->GetLocationAtDistanceAlongSpline(SampleDistance, ESplineCoordinateSpace::World);
			const FVector MarkerPoint = GetSnappedWorldLocation(Intermediate);
			DrawDebugPoint(World, MarkerPoint, IntermediatePointMarkerSize, IntermediatePointMarkerColor.ToFColor(true), false, 0.1f, 0);
		}
	}
}

bool AGroundSplineActor::TraceGroundAt(const FVector& WorldLocation, FHitResult& OutHit) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FVector Start = WorldLocation + FVector(0.f, 0.f, TraceOriginOffset);
	FVector End = Start - FVector(0.f, 0.f, TraceDistance);
	if (bTraceBothDirections)
	{
		Start = WorldLocation + FVector(0.f, 0.f, UpwardTraceDistance);
		End = WorldLocation - FVector(0.f, 0.f, TraceDistance);
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GroundSplineTrace), false);
	QueryParams.AddIgnoredActor(this);

	const bool bHit = World->LineTraceSingleByChannel(OutHit, Start, End, TraceChannel, QueryParams);

	if (bDrawDebugTrace)
	{
		const FColor Color = bHit ? FColor::Green : FColor::Red;
		DrawDebugLine(World, Start, End, Color, false, 1.5f, 0, 2.0f);
		if (bHit)
		{
			DrawDebugPoint(World, OutHit.ImpactPoint, 10.f, FColor::Yellow, false, 1.5f);
		}
	}

	return bHit;
}

void AGroundSplineActor::SnapSplinePointToGround(int32 PointIndex)
{
	if (!ControlSplineComponent || !bSnapToGround)
	{
		return;
	}

	const int32 NumPoints = ControlSplineComponent->GetNumberOfSplinePoints();
	if (PointIndex < 0 || PointIndex >= NumPoints)
	{
		return;
	}

	FVector WorldPos = ControlSplineComponent->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::World);
	FHitResult Hit;
	if (TraceGroundAt(WorldPos, Hit))
	{
		WorldPos.Z = Hit.ImpactPoint.Z + GroundOffsetZ;
		ControlSplineComponent->SetLocationAtSplinePoint(PointIndex, WorldPos, ESplineCoordinateSpace::World, false);
	}
}

void AGroundSplineActor::UpdateSplinePointsToGround()
{
	if (!ControlSplineComponent || !bSnapToGround)
	{
		RebuildPathSplineFromControl();
		return;
	}

	const int32 NumPoints = ControlSplineComponent->GetNumberOfSplinePoints();
	for (int32 PointIndex = 0; PointIndex < NumPoints; ++PointIndex)
	{
		SnapSplinePointToGround(PointIndex);
	}

	ControlSplineComponent->UpdateSpline();
	RebuildPathSplineFromControl();
}

void AGroundSplineActor::RebuildPathSplineFromControl()
{
	if (!SplineComponent || !ControlSplineComponent)
	{
		return;
	}

	// One-time migration from previous versions where SplineComponent was manual.
	if (ControlSplineComponent->GetNumberOfSplinePoints() <= 0 && SplineComponent->GetNumberOfSplinePoints() > 0)
	{
		const int32 LegacyCount = SplineComponent->GetNumberOfSplinePoints();
		for (int32 PointIndex = 0; PointIndex < LegacyCount; ++PointIndex)
		{
			const FVector LegacyPoint = SplineComponent->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::World);
			ControlSplineComponent->AddSplinePoint(LegacyPoint, ESplineCoordinateSpace::World, false);
		}
		ControlSplineComponent->SetClosedLoop(SplineComponent->IsClosedLoop(), false);
		ControlSplineComponent->UpdateSpline();
	}

	const int32 ManualPointCount = ControlSplineComponent->GetNumberOfSplinePoints();
	const bool bClosedLoop = ControlSplineComponent->IsClosedLoop();
	const int32 SegmentCount = bClosedLoop ? ManualPointCount : ManualPointCount - 1;
	const float SplineLength = ControlSplineComponent->GetSplineLength();

	SplineComponent->ClearSplinePoints(false);
	SplineComponent->SetClosedLoop(false, false);

	if (ManualPointCount <= 0)
	{
		SplineComponent->UpdateSpline();
		return;
	}
	if (ManualPointCount == 1)
	{
		const FVector OnlyPoint = ControlSplineComponent->GetLocationAtSplinePoint(0, ESplineCoordinateSpace::World);
		SplineComponent->AddSplinePoint(GetSnappedWorldLocation(OnlyPoint), ESplineCoordinateSpace::World, false);
		SplineComponent->UpdateSpline();
		return;
	}

	const FVector FirstManual = ControlSplineComponent->GetLocationAtSplinePoint(0, ESplineCoordinateSpace::World);
	SplineComponent->AddSplinePoint(GetSnappedWorldLocation(FirstManual), ESplineCoordinateSpace::World, false);

	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const int32 StartIndex = SegmentIndex;
		const int32 EndIndex = (SegmentIndex + 1) % ManualPointCount;

		const FVector EndWorld = ControlSplineComponent->GetLocationAtSplinePoint(EndIndex, ESplineCoordinateSpace::World);
		float StartDistance = ControlSplineComponent->GetDistanceAlongSplineAtSplinePoint(StartIndex);
		float EndDistance = ControlSplineComponent->GetDistanceAlongSplineAtSplinePoint(EndIndex);
		if (bClosedLoop && EndDistance < StartDistance)
		{
			EndDistance += SplineLength;
		}

		for (int32 SubdivisionIndex = 1; SubdivisionIndex <= SubdivisionsPerSegment; ++SubdivisionIndex)
		{
			const float Alpha = static_cast<float>(SubdivisionIndex) / static_cast<float>(SubdivisionsPerSegment + 1);
			float SampleDistance = FMath::Lerp(StartDistance, EndDistance, Alpha);
			if (bClosedLoop && SampleDistance > SplineLength)
			{
				SampleDistance -= SplineLength;
			}
			const FVector Intermediate = ControlSplineComponent->GetLocationAtDistanceAlongSpline(SampleDistance, ESplineCoordinateSpace::World);
			SplineComponent->AddSplinePoint(GetSnappedWorldLocation(Intermediate), ESplineCoordinateSpace::World, false);
		}

		const bool bIsLastClosingSegment = bClosedLoop && SegmentIndex == SegmentCount - 1;
		if (!bIsLastClosingSegment)
		{
			SplineComponent->AddSplinePoint(GetSnappedWorldLocation(EndWorld), ESplineCoordinateSpace::World, false);
		}
	}

	SplineComponent->SetClosedLoop(bClosedLoop, false);
	SplineComponent->UpdateSpline();
}

void AGroundSplineActor::AddSplinePointWorld(FVector WorldLocation)
{
	if (!ControlSplineComponent)
	{
		return;
	}

	if (bSnapToGround)
	{
		FHitResult Hit;
		if (TraceGroundAt(WorldLocation, Hit))
		{
			WorldLocation.Z = Hit.ImpactPoint.Z + GroundOffsetZ;
		}
	}

	ControlSplineComponent->AddSplinePoint(WorldLocation, ESplineCoordinateSpace::World, true);
	RebuildPathSplineFromControl();
}

void AGroundSplineActor::RemoveLastSplinePoint()
{
	if (!ControlSplineComponent)
	{
		return;
	}

	const int32 NumPoints = ControlSplineComponent->GetNumberOfSplinePoints();
	if (NumPoints <= 0)
	{
		return;
	}

	ControlSplineComponent->RemoveSplinePoint(NumPoints - 1, true);
	RebuildPathSplineFromControl();
}

FVector AGroundSplineActor::GetPointPositionAtGround(int32 PointIndex) const
{
	if (!ControlSplineComponent)
	{
		return FVector::ZeroVector;
	}

	const int32 NumPoints = ControlSplineComponent->GetNumberOfSplinePoints();
	if (PointIndex < 0 || PointIndex >= NumPoints)
	{
		return FVector::ZeroVector;
	}

	FVector WorldPos = ControlSplineComponent->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::World);
	if (!bSnapToGround)
	{
		return WorldPos;
	}

	FHitResult Hit;
	if (TraceGroundAt(WorldPos, Hit))
	{
		WorldPos.Z = Hit.ImpactPoint.Z + GroundOffsetZ;
	}

	return WorldPos;
}

void AGroundSplineActor::ReSnapNow()
{
	UpdateSplinePointsToGround();
}

void AGroundSplineActor::ApplyPresetProfile()
{
	switch (PresetProfile)
	{
	case EGroundSplinePreset::Balanced:
		SubdivisionsPerSegment = 16;
		ReparamStepsPerSegment = 16;
		TraceDistance = 100000.f;
		UpwardTraceDistance = 100000.f;
		TraceOriginOffset = 50.f;
		bTraceBothDirections = true;
		bDrawDebugTrace = false;
		break;

	case EGroundSplinePreset::HighQuality:
		SubdivisionsPerSegment = 128;
		ReparamStepsPerSegment = 64;
		TraceDistance = 200000.f;
		UpwardTraceDistance = 200000.f;
		TraceOriginOffset = 100.f;
		bTraceBothDirections = true;
		bDrawDebugTrace = false;
		break;

	case EGroundSplinePreset::Performance:
		SubdivisionsPerSegment = 4;
		ReparamStepsPerSegment = 8;
		TraceDistance = 50000.f;
		UpwardTraceDistance = 50000.f;
		TraceOriginOffset = 50.f;
		bTraceBothDirections = false;
		bDrawDebugTrace = false;
		break;

	case EGroundSplinePreset::Debug:
		SubdivisionsPerSegment = 8;
		ReparamStepsPerSegment = 16;
		TraceDistance = 100000.f;
		UpwardTraceDistance = 100000.f;
		TraceOriginOffset = 50.f;
		bTraceBothDirections = true;
		bDrawDebugTrace = true;
		break;
	}

	SubdivisionsPerSegment = FMath::Clamp(SubdivisionsPerSegment, 0, 512);
	ReparamStepsPerSegment = FMath::Clamp(ReparamStepsPerSegment, 2, 256);
	TraceDistance = FMath::Clamp(TraceDistance, 100.f, 1000000.f);
	UpwardTraceDistance = FMath::Clamp(UpwardTraceDistance, 100.f, 1000000.f);
	TraceOriginOffset = FMath::Clamp(TraceOriginOffset, 0.f, 500.f);

	ApplySplineDisplaySettings();
	UpdateSplinePointsToGround();
}
