// Wavebreaker - 게임오버 화면

#include "GameOverWidget.h"
#include "Components/Button.h"         // UButton::OnClicked
#include "Kismet/GameplayStatics.h"    // OpenLevel, GetCurrentLevelName

void UGameOverWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (RestartButton)
	{
		// "버튼이 눌리면 OnRestartClicked 불러 줘" (BP의 On Clicked 이벤트)
		RestartButton->OnClicked.AddDynamic(this, &UGameOverWidget::OnRestartClicked);
	}
}

void UGameOverWidget::OnRestartClicked()
{
	// 게임오버 때 바꿔 둔 입력 상태(UI 전용, 마우스 커서)를 게임용으로 되돌림.
	// 안 하면 새로 열린 레벨에서 마우스 커서가 남아 있거나 카메라가 안 돌아갈 수 있음
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	// 지금 레벨을 처음부터 다시 불러옴 → 플레이어·적·체력이 전부 초기 상태로
	// (레벨 이름을 코드에 적지 않고 현재 레벨 이름을 가져와서, 레벨을 바꿔도 그대로 동작)
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}
