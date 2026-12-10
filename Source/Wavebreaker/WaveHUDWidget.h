// Wavebreaker - 웨이브 표시 HUD
// 위쪽: "WAVE 2 / 3" 항상 표시 / 가운데: 웨이브가 시작될 때 "WAVE 2"를 잠깐 크게
// 스포너의 방송(OnWaveStarted, OnAllWavesCleared)을 위젯이 스스로 구독 → 스포너는 HUD를 몰라도 됨

#pragma once                              // 이 헤더가 한 번만 포함되게 (중복 include 방지)

#include "CoreMinimal.h"                  // 언리얼 기본 타입(FString, TArray 등) 모음
#include "Blueprint/UserWidget.h"         // 부모 클래스 UUserWidget
#include "WaveHUDWidget.generated.h"      // UHT가 자동 생성하는 리플렉션 코드. 항상 include 중 마지막

class UTextBlock;                         // 전방 선언: "이런 클래스가 있다"만 알림. 포인터만 쓰니 include 불필요
class AWaveSpawner;                       // 전방 선언: 스포너 (실제 include는 .cpp에서)

UCLASS()                                  // 언리얼이 이 클래스를 알게 함 (BP 부모로 쓰기, GC 관리 등)
class WAVEBREAKER_API UWaveHUDWidget : public UUserWidget   // UserWidget을 상속한 HUD 위젯. WAVEBREAKER_API = 다른 모듈에서도 쓸 수 있게 내보냄
{
	GENERATED_BODY()                      // UHT가 만든 코드가 여기 들어감 (필수)

protected:                                // 이 클래스와 자식(WBP)에서만 접근
	virtual void NativeConstruct() override;   // 위젯이 화면에 붙을 때 한 번 호출 (위젯의 BeginPlay)

	virtual void NativeDestruct() override;    // 위젯이 화면에서 떨어질 때 한 번 호출 (뒷정리용)

	UPROPERTY(meta = (BindWidget))        // WBP 안의 이름이 같은 위젯과 자동 연결. 없으면 WBP 컴파일 에러
	UTextBlock* WaveText;                 // 위쪽에 항상 보이는 "WAVE 2 / 3" 글씨

	UPROPERTY(meta = (BindWidgetOptional))  // 연결은 하되 WBP에 없어도 됨 (없으면 nullptr)
	UTextBlock* AnnounceText;             // 가운데에 잠깐 뜨는 "WAVE 2" 알림 글씨

	UPROPERTY(EditAnywhere, Category = "HUD")  // WBP의 Class Defaults에서 값을 바꿀 수 있게
	float AnnounceDuration = 2.f;         // 알림 글씨가 떠 있는 시간(초)

	TWeakObjectPtr<AWaveSpawner> Spawner; // 구독한 스포너. 약한 포인터: 스포너가 사라지면 자동으로 무효가 됨

	FTimerHandle AnnounceTimer;           // 알림 숨기기 타이머의 번호표. SetTimer가 여기에 번호를 적어 주고, 나중에 이 번호로 취소함

	UFUNCTION()                           // AddDynamic으로 묶으려면 언리얼이 이 함수를 알아야 함 → 필수
	void HandleWaveStarted(int32 WaveNumber);  // 스포너가 "웨이브 N 시작" 방송하면 호출

	UFUNCTION()                           // 위와 같은 이유로 필수
	void HandleAllWavesCleared();         // 스포너가 "전부 클리어" 방송하면 호출

	void HideAnnounce();                  // 타이머가 호출 → 알림 글씨 숨기기 (델리게이트가 아니라 UFUNCTION 불필요)
};
