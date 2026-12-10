// Wavebreaker - 메인 메뉴 레벨 전용 PlayerController

#include "MainMenuPlayerController.h"     // 이 클래스 자신의 헤더
#include "Blueprint/UserWidget.h"         // CreateWidget, AddToViewport

void AMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();                   // 부모(PlayerController)의 BeginPlay 먼저

	if (MainMenuWidgetClass == nullptr)   // BP에서 띄울 위젯을 지정하지 않았으면
	{
		return;                           // 할 일이 없으니 끝
	}

	// CreateWidget: 위젯을 실제로 만듦 (BP의 Create Widget). 만들기만 하고 화면엔 아직 안 붙음
	// this: 주인 = 이 컨트롤러 → 위젯 안에서 GetOwningPlayer()로 이 컨트롤러를 꺼낼 수 있음
	// MainMenuWidgetClass: 만들 위젯 = BP에서 지정한 WBP_MainMenu
	UUserWidget* MainMenu = CreateWidget<UUserWidget>(this, MainMenuWidgetClass);
	if (MainMenu == nullptr)              // 생성 실패 시
	{
		return;                           // 안전하게 끝
	}

	// AddToViewport: 만든 위젯을 화면에 붙여서 보이게 함 (BP의 Add to Viewport)
	MainMenu->AddToViewport();

	// FInputModeUIOnly: "UI만 입력을 받는" 설정값 (캐릭터 조작 X, 버튼 클릭 O)
	FInputModeUIOnly InputMode;

	// SetWidgetToFocus: 이 모드로 바뀔 때 키보드 포커스를 줄 위젯 → 처음부터 메뉴를 키보드로도 조작 가능
	// TakeWidget: UMG 위젯 안의 실제 화면 객체를 꺼냄 (SetWidgetToFocus가 그 타입을 받음)
	InputMode.SetWidgetToFocus(MainMenu->TakeWidget());

	// SetInputMode: 위에서 만든 UI 전용 설정을 적용. 이 클래스가 PlayerController라서 바로 호출
	SetInputMode(InputMode);

	// bShowMouseCursor = true: 마우스 커서 보이기 → 버튼을 마우스로 누를 수 있음
	bShowMouseCursor = true;
}
