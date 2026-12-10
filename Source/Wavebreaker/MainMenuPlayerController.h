// Wavebreaker - 메인 메뉴 레벨 전용 PlayerController
// 메뉴 레벨에는 조종할 캐릭터가 없음 → 레벨마다 하나씩 생기는 PlayerController가 메뉴 위젯을 띄움

#pragma once                              // 중복 include 방지

#include "CoreMinimal.h"                  // 언리얼 기본 타입
#include "GameFramework/PlayerController.h"   // 부모 클래스 APlayerController
#include "MainMenuPlayerController.generated.h"  // UHT 자동 생성 코드. 항상 마지막

UCLASS()                                  // 언리얼이 이 클래스를 알게 함 (BP 부모로 쓰려면 필수)
class WAVEBREAKER_API AMainMenuPlayerController : public APlayerController   // PlayerController를 상속
{
	GENERATED_BODY()                      // UHT 코드 자리 (필수)

protected:
	virtual void BeginPlay() override;    // 레벨 시작 시 한 번 → 메뉴 위젯 띄우기

	UPROPERTY(EditDefaultsOnly, Category = "UI")   // BP의 Class Defaults에서만 지정 (레벨 배치본에선 못 바꿈)
	TSubclassOf<class UUserWidget> MainMenuWidgetClass;  // 띄울 메뉴 WBP. 에셋 하나가 아니라 '어떤 클래스를 만들지' 고르는 것
};
