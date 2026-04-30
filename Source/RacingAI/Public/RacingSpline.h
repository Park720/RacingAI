#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RacingSpline.generated.h"

class USceneComponent;
class USplineComponent;

UCLASS(Blueprintable)
class RACINGAI_API ARacingSpline : public AActor
{
    GENERATED_BODY()

public:
    ARacingSpline();

    // Root로 쓸 빈 SceneComponent
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Racing")
    USceneComponent* SceneRoot;

    // Spline 자체 — 에디터에서 곡선 그리는 컴포넌트
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Racing")
    USplineComponent* SplineComponent;

    // 각 spline point의 target speed (cm/s). Index가 point index와 매칭됨.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Racing")
    TArray<float> PointTargetSpeeds;

    // 직선 구간 기본 속도
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Racing")
    float StraightSpeed = 2500.0f;

    // 가장 급한 코너에서의 최소 속도
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Racing")
    float MinCornerSpeed = 800.0f;

    // 에디터에서 버튼 클릭하면 실행되는 함수 - 곡률 기반 속도 자동 계산
    UFUNCTION(CallInEditor, Category = "Racing")
    void AutoCalculateSpeeds();

    // 주어진 월드 위치에서 가장 가까운 spline 지점까지의 거리 (spline 시작점부터)
    UFUNCTION(BlueprintCallable, Category = "Racing")
    float GetDistanceAtLocation(const FVector& WorldLocation) const;

    // 특정 거리의 target speed 반환 (point 사이는 보간)
    UFUNCTION(BlueprintCallable, Category = "Racing")
    float GetTargetSpeedAtDistance(float Distance) const;

    // 현재 위치에서 LookaheadDistance 만큼 앞의 spline 지점 반환
    UFUNCTION(BlueprintCallable, Category = "Racing")
    FVector GetLookaheadPoint(const FVector& CurrentLocation, float LookaheadDistance) const;

protected:
    // Spline point 수가 바뀔 때마다 PointTargetSpeeds 배열 크기 맞춤
    virtual void OnConstruction(const FTransform& Transform) override;
};