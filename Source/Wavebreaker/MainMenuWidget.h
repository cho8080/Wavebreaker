// Wavebreaker - 메인 메뉴 화면 (시작 / 종료)

#pragma once                              // 중복 include 방지

#include "CoreMinimal.h"                  // 언리얼 기본 타입
#include "Blueprint/UserWidget.h"         // 부모 클래스 UUserWidget
#include "MainMenuWidget.generated.h"     // UHT 자동 생성 코드. 항상 마지막

class UButton;                            // 전방 선언: 버튼 (포인터만 쓰니 include 불필요)

UCLASS()                                  // 언리얼이 이 클래스를 알게 함
class WAVEBREAKER_API UMainMenuWidget : public UUserWidget   // UserWidget을 상속한 메뉴 위젯
{
	GENERATED_BODY()                      // UHT 코드 자리 (필수)

protected:
	virtual void NativeConstruct() override;   // 화면에 붙을 때 한 번 → 버튼 클릭 등록

	UPROPERTY(meta = (BindWidget))        // WBP의 StartButton과 자동 연결 (없으면 컴파일 에러)
	UButton* StartButton;                 // 시작 버튼

	UPROPERTY(meta = (BindWidget))        // WBP의 QuitButton과 자동 연결
	UButton* QuitButton;                  // 종료 버튼

	UPROPERTY(EditAnywhere, Category = "Menu")  // WBP의 Class Defaults에서 바꿀 수 있게
	FName GameLevelName = TEXT("ThirdPersonMap");  // 시작 버튼을 누르면 열 레벨 이름. FName = 이름 비교용 가벼운 문자열

	UFUNCTION()                           // OnClicked에 AddDynamic으로 묶으려면 필수
	void OnStartClicked();                // 시작 버튼 클릭 시

	UFUNCTION()                           // 위와 같은 이유
	void OnQuitClicked();                 // 종료 버튼 클릭 시
};
