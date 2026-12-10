// Wavebreaker - 결과 화면 (게임오버·클리어 공용)

#include "GameOverWidget.h"               // 이 클래스 자신의 헤더
#include "Components/Button.h"            // 버튼 위젯 (OnClicked)
#include "Kismet/GameplayStatics.h"       // OpenLevel, GetCurrentLevelName

void UGameOverWidget::NativeConstruct()
{
	// 부모 준비 먼저. 이 뒤부터 BindWidget 버튼들이 연결돼 있음
	// (생성자에서는 아직 연결 전이라 버튼 등록을 여기서 함)
	Super::NativeConstruct();

	if (RestartButton)                    // 안전하게 nullptr 확인
	{
		// OnClicked: 버튼 클릭 시 방송하는 델리게이트
		// AddDynamic(this, &UGameOverWidget::OnRestartClicked): 클릭되면 이 위젯의 OnRestartClicked를 불러 줘
		RestartButton->OnClicked.AddDynamic(this, &UGameOverWidget::OnRestartClicked);
	}

	if (MainMenuButton)                   // BindWidgetOptional이라 WBP에 없으면 nullptr → 확인 필수
	{
		MainMenuButton->OnClicked.AddDynamic(this, &UGameOverWidget::OnMainMenuClicked);  // 메인 메뉴 버튼 클릭 → OnMainMenuClicked
	}
}

void UGameOverWidget::OnRestartClicked()
{
	// GetOwningPlayer: 이 위젯을 만든 주인 PlayerController (플레이어가 CreateWidget에 넘긴 것)
	if (APlayerController* PC = GetOwningPlayer())
	{
		// SetInputMode(FInputModeGameOnly()): 입력을 게임만 받게 → 결과 화면에서 UI 전용으로 바꿨던 걸 되돌림
		PC->SetInputMode(FInputModeGameOnly());

		// bShowMouseCursor = false: 커서 숨기기 (안 하면 새 레벨에서도 커서가 남을 수 있음)
		PC->bShowMouseCursor = false;
	}

	// GetCurrentLevelName: 지금 열려 있는 레벨 이름을 돌려줌
	// 레벨 이름을 코드에 박지 않아서, 다른 맵에서도 "지금 맵 다시 시작"이 그대로 동작
	const FString CurrentLevel = UGameplayStatics::GetCurrentLevelName(this);

	// OpenLevel: 같은 레벨을 처음부터 다시 엶 → 플레이어·적·체력 전부 초기 상태
	// FName(*CurrentLevel): OpenLevel은 FName을 받아서 변환. *는 FString 안의 글자를 꺼내는 연산자
	UGameplayStatics::OpenLevel(this, FName(*CurrentLevel));
}

void UGameOverWidget::OnMainMenuClicked()
{
	// OpenLevel: 메인 메뉴 레벨(MainMenuLevelName, 기본 L_MainMenu)을 엶
	// 입력 모드·커서는 안 바꿔도 됨 → 메뉴 레벨의 MainMenuPlayerController가 BeginPlay에서 UI용으로 설정함
	UGameplayStatics::OpenLevel(this, MainMenuLevelName);
}
