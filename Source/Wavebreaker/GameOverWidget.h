// Wavebreaker - 결과 화면 (게임오버·클리어 공용)
// 로직(버튼 → 레벨 재시작 / 메인 메뉴)은 C++, 모양(글씨·색·버튼 디자인)은 WBP 자식에서

#pragma once                              // 중복 include 방지

#include "CoreMinimal.h"                  // 언리얼 기본 타입
#include "Blueprint/UserWidget.h"         // 부모 클래스 UUserWidget
#include "GameOverWidget.generated.h"     // UHT 자동 생성 코드. 항상 마지막

class UButton;                            // 전방 선언: 버튼

UCLASS()                                  // 언리얼이 이 클래스를 알게 함
class WAVEBREAKER_API UGameOverWidget : public UUserWidget   // UserWidget을 상속한 결과 화면
{
	GENERATED_BODY()                      // UHT 코드 자리 (필수)

protected:
	virtual void NativeConstruct() override;   // 화면에 붙을 때 한 번 → 버튼 클릭 등록 (생성자에선 BindWidget이 아직 연결 전)

	UPROPERTY(meta = (BindWidget))        // WBP의 RestartButton과 자동 연결 (없으면 컴파일 에러)
	UButton* RestartButton;               // 다시하기 버튼

	UFUNCTION()                           // OnClicked에 AddDynamic으로 묶으려면 필수
	void OnRestartClicked();              // 다시하기 클릭 시

	UPROPERTY(meta = (BindWidgetOptional))  // WBP에 없어도 됨 (없으면 nullptr) → 게임오버엔 빼고 클리어에만 넣을 수 있음
	UButton* MainMenuButton;              // 메인 메뉴 버튼

	UPROPERTY(EditAnywhere, Category = "Result")   // WBP의 Class Defaults에서 바꿀 수 있게
	FName MainMenuLevelName = TEXT("L_MainMenu");  // 메인 메뉴 레벨 이름

	UFUNCTION()                           // AddDynamic용으로 필수
	void OnMainMenuClicked();             // 메인 메뉴 클릭 시
};
