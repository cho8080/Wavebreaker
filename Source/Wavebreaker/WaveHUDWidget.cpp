// Wavebreaker - 웨이브 표시 HUD

#include "WaveHUDWidget.h"                // 이 클래스 자신의 헤더
#include "WaveSpawner.h"                  // 스포너의 델리게이트·GetTotalWaves를 쓰려면 실제 정의가 필요
#include "Components/TextBlock.h"         // 글씨 위젯 (SetText, SetVisibility)
#include "Kismet/GameplayStatics.h"       // GetActorOfClass
#include "TimerManager.h"                 // SetTimer, ClearTimer

void UWaveHUDWidget::NativeConstruct()
{
	// 부모(UUserWidget)의 준비 작업 먼저 실행
	// 이 뒤부터 BindWidget 변수(WaveText, AnnounceText)가 WBP 안의 위젯과 연결돼 있음
	Super::NativeConstruct();

	if (AnnounceText)                     // BindWidgetOptional이라 WBP에 없으면 nullptr → 확인 후 사용
	{
		// SetVisibility: 위젯을 보일지·숨길지 정하는 함수
		// Collapsed: 안 보이고 자리도 차지 안 함 → 첫 웨이브 전에는 알림 글씨를 숨겨 둠
		AnnounceText->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (WaveText)
	{
		// SetText: 글씨 위젯에 보이는 글씨를 바꾸는 함수. 화면 표시용 타입(FText)만 받음
		// FText::FromString: 일반 문자열(FString)을 FText로 바꿈
		// TEXT("READY"): 글자를 언리얼 문자 타입으로 만드는 매크로 → 첫 웨이브 전엔 "READY" 표시
		WaveText->SetText(FText::FromString(TEXT("READY")));
	}

	// GetActorOfClass: 지금 레벨에 놓인 액터 중 해당 클래스인 것을 처음 하나 찾아 줌 (없으면 nullptr)
	// this: "이 위젯이 속한 레벨에서 찾아라"
	// AWaveSpawner::StaticClass(): 찾을 클래스 = 웨이브 스포너
	AActor* FoundActor = UGameplayStatics::GetActorOfClass(this, AWaveSpawner::StaticClass());

	// Cast: AActor*를 AWaveSpawner*로 바꿈. 스포너가 아니면 nullptr (C#의 as와 같음)
	// 결과를 약한 포인터 Spawner에 저장 → 스포너가 사라지면 자동으로 무효가 됨
	Spawner = Cast<AWaveSpawner>(FoundActor);

	// IsValid: 약한 포인터가 살아 있는 객체를 가리키는지 확인 (메뉴 레벨처럼 스포너가 없으면 false)
	if (Spawner.IsValid())
	{
		// AddDynamic: 델리게이트(방송)에 "이 함수를 불러 줘"라고 등록
		// this: 이 HUD 위젯의 / &UWaveHUDWidget::HandleWaveStarted: 이 함수를 불러 줘
		// → 스포너가 "웨이브 시작"을 방송하면 HandleWaveStarted가 웨이브 번호를 받아 실행됨
		Spawner->OnWaveStarted.AddDynamic(this, &UWaveHUDWidget::HandleWaveStarted);

		// → 스포너가 "전부 클리어"를 방송하면 HandleAllWavesCleared 실행
		Spawner->OnAllWavesCleared.AddDynamic(this, &UWaveHUDWidget::HandleAllWavesCleared);
	}
}

void UWaveHUDWidget::NativeDestruct()
{
	if (Spawner.IsValid())                // 스포너가 아직 살아 있을 때만
	{
		// RemoveDynamic: AddDynamic으로 등록했던 것을 해제 (넘기는 값은 등록할 때와 똑같이)
		// 화면에서 떨어진 위젯이 계속 방송을 받지 않게
		Spawner->OnWaveStarted.RemoveDynamic(this, &UWaveHUDWidget::HandleWaveStarted);
		Spawner->OnAllWavesCleared.RemoveDynamic(this, &UWaveHUDWidget::HandleAllWavesCleared);
	}

	// GetWorld: 이 위젯이 속한 월드(현재 레벨). 레벨이 정리되는 중이면 nullptr일 수 있어서 확인
	if (UWorld* World = GetWorld())
	{
		// ClearTimer: 예약해 둔 타이머 취소
		// AnnounceTimer: 알림 숨기기 타이머 → 위젯이 사라진 뒤 HideAnnounce가 불리지 않게
		World->GetTimerManager().ClearTimer(AnnounceTimer);
	}

	// 부모의 뒷정리는 마지막에 (내 정리를 먼저 끝낸 뒤)
	Super::NativeDestruct();
}

void UWaveHUDWidget::HandleWaveStarted(int32 WaveNumber)   // WaveNumber: 스포너가 방송으로 넘겨준 웨이브 번호 (1부터)
{
	// 조건 ? A : B → 스포너가 있으면 전체 웨이브 수, 없으면 0
	// GetTotalWaves: 스포너에 만든 함수. 전체 웨이브 수를 돌려줌
	const int32 TotalWaves = Spawner.IsValid() ? Spawner->GetTotalWaves() : 0;

	const bool bIsFinalWave = (WaveNumber == TotalWaves);   // 지금 번호 == 전체 수 → 마지막 웨이브

	if (WaveText)
	{
		// FString::Printf: 문자열 안의 %d 자리에 숫자를 차례로 끼워 넣음 (C의 printf와 같음)
		// WaveNumber, TotalWaves → "WAVE 2 / 3"
		const FString WaveLabel = FString::Printf(TEXT("WAVE %d / %d"), WaveNumber, TotalWaves);

		WaveText->SetText(FText::FromString(WaveLabel));    // 위쪽 글씨 교체
	}

	if (AnnounceText)
	{
		// 마지막 웨이브면 "FINAL WAVE", 아니면 "WAVE 2" 같은 글씨
		const FString Announce = bIsFinalWave ? TEXT("FINAL WAVE") : FString::Printf(TEXT("WAVE %d"), WaveNumber);

		AnnounceText->SetText(FText::FromString(Announce)); // 가운데 알림 글씨 교체

		// HitTestInvisible: 보이지만 마우스 클릭은 통과 → HUD 글씨가 클릭을 가로막지 않게
		AnnounceText->SetVisibility(ESlateVisibility::HitTestInvisible);

		// GetTimerManager: 월드의 타이머 관리자
		// 액터는 GetWorldTimerManager()가 있지만, 위젯은 액터가 아니라서 GetWorld()에서 꺼냄
		FTimerManager& TimerManager = GetWorld()->GetTimerManager();

		// SetTimer: 일정 시간 뒤에 함수를 부르도록 예약
		// AnnounceTimer: 타이머 번호표. 예약하면 여기에 번호가 적히고, 위젯이 사라질 때 이 번호로 취소함
		// this, &UWaveHUDWidget::HideAnnounce: 이 위젯의 HideAnnounce를 불러 줘
		// AnnounceDuration: 2초 뒤에
		// false: 한 번만 (true면 2초마다 반복)
		TimerManager.SetTimer(AnnounceTimer, this, &UWaveHUDWidget::HideAnnounce, AnnounceDuration, false);
	}
}

void UWaveHUDWidget::HandleAllWavesCleared()
{
	if (WaveText)
	{
		WaveText->SetText(FText::FromString(TEXT("CLEAR")));  // 위쪽 글씨를 "CLEAR"로
	}
}

void UWaveHUDWidget::HideAnnounce()
{
	if (AnnounceText)
	{
		AnnounceText->SetVisibility(ESlateVisibility::Collapsed);  // Collapsed: 알림 글씨 숨기기
	}
}
