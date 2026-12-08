// Wavebreaker - 게임오버 화면
// 로직(버튼 → 레벨 재시작)은 C++, 모양(글씨·색·버튼 디자인)은 WBP 자식에서

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameOverWidget.generated.h"

class UButton;

UCLASS()
class WAVEBREAKER_API UGameOverWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	/**
	 * 위젯이 화면에 만들어질 때 한 번 호출 (UMG의 BeginPlay 같은 것).
	 * 버튼 클릭 델리게이트를 여기서 등록. 생성자에서는 BindWidget 버튼이 아직 연결 전이라 안 됨
	 */
	virtual void NativeConstruct() override;

	/** WBP 안에 이름이 정확히 RestartButton인 Button이 있어야 함 (없으면 WBP 컴파일 에러) */
	UPROPERTY(meta = (BindWidget))
	UButton* RestartButton;

	/** Restart 버튼 클릭 시 호출. OnClicked가 DYNAMIC 델리게이트라 AddDynamic + UFUNCTION 필수 */
	UFUNCTION()
	void OnRestartClicked();
};
