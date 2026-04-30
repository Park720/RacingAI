#include "RacingSpline.h"
#include "Components/SplineComponent.h"

ARacingSpline::ARacingSpline()
{
    PrimaryActorTick.bCanEverTick = false;

    // SceneComponent를 Root로
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    // SplineComponent는 Root의 자식으로 attach
    SplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("SplineComponent"));
    SplineComponent->SetupAttachment(RootComponent);
    SplineComponent->SetClosedLoop(true);
}

void ARacingSpline::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    // Spline point 수에 맞춰 speed 배열 크기 조정
    const int32 NumPoints = SplineComponent->GetNumberOfSplinePoints();
    if (PointTargetSpeeds.Num() != NumPoints)
    {
        PointTargetSpeeds.SetNum(NumPoints);
        // 새로 추가된 슬롯은 기본값으로 채움
        for (int32 i = 0; i < NumPoints; ++i)
        {
            if (PointTargetSpeeds[i] <= 0.0f)
            {
                PointTargetSpeeds[i] = StraightSpeed;
            }
        }
    }
}

void ARacingSpline::AutoCalculateSpeeds()
{
    const int32 NumPoints = SplineComponent->GetNumberOfSplinePoints();
    PointTargetSpeeds.SetNum(NumPoints);

    for (int32 i = 0; i < NumPoints; ++i)
    {
        // 앞뒤 점 가져와서 각도 차이로 곡률 근사
        const int32 PrevIdx = (i - 1 + NumPoints) % NumPoints;
        const int32 NextIdx = (i + 1) % NumPoints;

        const FVector Prev = SplineComponent->GetLocationAtSplinePoint(PrevIdx, ESplineCoordinateSpace::World);
        const FVector Curr = SplineComponent->GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
        const FVector Next = SplineComponent->GetLocationAtSplinePoint(NextIdx, ESplineCoordinateSpace::World);

        const FVector InDir = (Curr - Prev).GetSafeNormal();
        const FVector OutDir = (Next - Curr).GetSafeNormal();

        // 내적 = 1이면 직선(각도 0), -1이면 U턴(180도)
        const float Dot = FVector::DotProduct(InDir, OutDir);
        const float CurvatureAmount = FMath::Clamp(1.0f - Dot, 0.0f, 1.0f);

        // 곡률 클수록 MinCornerSpeed에 가깝게, 직선이면 StraightSpeed
        PointTargetSpeeds[i] = FMath::Lerp(StraightSpeed, MinCornerSpeed, CurvatureAmount);
    }
}

float ARacingSpline::GetDistanceAtLocation(const FVector& WorldLocation) const
{
    const float InputKey = SplineComponent->FindInputKeyClosestToWorldLocation(WorldLocation);
    return SplineComponent->GetDistanceAlongSplineAtSplineInputKey(InputKey);
}

float ARacingSpline::GetTargetSpeedAtDistance(float Distance) const
{
    const int32 NumPoints = SplineComponent->GetNumberOfSplinePoints();
    if (NumPoints == 0 || PointTargetSpeeds.Num() == 0)
    {
        return StraightSpeed;
    }

    const float TotalLength = SplineComponent->GetSplineLength();
    // 음수나 초과 거리도 루프로 감싸기
    const float WrappedDist = FMath::Fmod(Distance + TotalLength, TotalLength);

    // 어느 두 point 사이 구간인지 찾고 보간
    for (int32 i = 0; i < NumPoints; ++i)
    {
        const float DistAtPoint = SplineComponent->GetDistanceAlongSplineAtSplinePoint(i);
        const int32 NextIdx = (i + 1) % NumPoints;
        const float DistAtNext = (NextIdx == 0)
            ? TotalLength
            : SplineComponent->GetDistanceAlongSplineAtSplinePoint(NextIdx);

        if (WrappedDist >= DistAtPoint && WrappedDist <= DistAtNext)
        {
            const float Range = FMath::Max(DistAtNext - DistAtPoint, KINDA_SMALL_NUMBER);
            const float Alpha = (WrappedDist - DistAtPoint) / Range;
            return FMath::Lerp(PointTargetSpeeds[i], PointTargetSpeeds[NextIdx], Alpha);
        }
    }

    return StraightSpeed;
}

FVector ARacingSpline::GetLookaheadPoint(const FVector& CurrentLocation, float LookaheadDistance) const
{
    const float CurrentDist = GetDistanceAtLocation(CurrentLocation);
    const float TargetDist = CurrentDist + LookaheadDistance;
    const float WrappedDist = FMath::Fmod(TargetDist, SplineComponent->GetSplineLength());

    return SplineComponent->GetLocationAtDistanceAlongSpline(WrappedDist, ESplineCoordinateSpace::World);
}