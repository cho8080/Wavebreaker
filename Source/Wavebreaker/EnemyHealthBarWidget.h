// Wavebreaker - 적 머리 위 체력바 위젯
// 로직(비율 → 바 채우기)은 C++, 모양(색·크기·테두리)은 WBP 자식에서

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EnemyHealthBarWidget.generated.h"

class UProgressBar;

UCLASS()
class WAVEBREAKER_API UEnemyHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 체력 비율(0~1)을 받아 바를 채움. 적이 맞을 때마다 호출 */
	UFUNCTION(BlueprintCallable, Category = "HealthBar")
	void SetHealthPercent(float Percent);

protected:
	/**
	 * WBP 디자이너에 있는 Progress Bar와 자동 연결.
	 * BindWidget = "WBP 안에 이름이 정확히 HealthBar인 Progress Bar가 있어야 한다"는 규칙.
	 * 이름이 다르거나 없으면 WBP 컴파일 에러로 바로 알려 줌 → 실수를 일찍 잡음
	 */
	UPROPERTY(meta = (BindWidget))
	UProgressBar* HealthBar;
};
