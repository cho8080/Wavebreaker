// Wavebreaker - 메인 메뉴 화면

#include "MainMenuWidget.h"               // 이 클래스 자신의 헤더
#include "Components/Button.h"            // 버튼 위젯 (OnClicked)
#include "Kismet/GameplayStatics.h"       // OpenLevel
#include "Kismet/KismetSystemLibrary.h"   // QuitGame

void UMainMenuWidget::NativeConstruct()
{
	// 부모 준비 먼저. 이 뒤부터 BindWidget 버튼(StartButton, QuitButton)이 연결돼 있음
	Super::NativeConstruct();

	if (StartButton)                      // 안전하게 nullptr 확인
	{
		// OnClicked: 버튼이 클릭되면 방송하는 델리게이트 (BP의 On Clicked 이벤트와 같음)
		// AddDynamic(this, &UMainMenuWidget::OnStartClicked): 클릭되면 이 위젯의 OnStartClicked를 불러 줘
		StartButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnStartClicked);
	}

	if (QuitButton)
	{
		QuitButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnQuitClicked);  // 종료 버튼 클릭 → OnQuitClicked
	}
}

void UMainMenuWidget::OnStartClicked()
{
	// GetOwningPlayer: 이 위젯을 만든 주인 PlayerController를 돌려줌
	if (APlayerController* PC = GetOwningPlayer())
	{
		// SetInputMode: 키보드·마우스 입력을 누가 받을지 정함
		// FInputModeGameOnly: 게임(캐릭터·카메라)만 받음 → 메뉴에서 UI 전용이었던 걸 게임용으로 되돌림
		PC->SetInputMode(FInputModeGameOnly());

		// bShowMouseCursor: 마우스 커서 표시 여부. false → 숨김
		PC->bShowMouseCursor = false;
	}

	// OpenLevel: 다른 레벨을 엶. 지금 레벨(메뉴)은 통째로 사라지고 새 레벨이 처음부터 시작
	// this: 이 위젯이 속한 월드에서 / GameLevelName: 게임 레벨 이름 (WBP에서 지정, 기본 ThirdPersonMap)
	UGameplayStatics::OpenLevel(this, GameLevelName);
}

void UMainMenuWidget::OnQuitClicked()
{
	APlayerController* PC = GetOwningPlayer();   // 종료를 요청하는 플레이어의 컨트롤러

	// QuitGame: 게임 종료 (에디터에서 테스트할 때는 플레이만 멈춤)
	// PC: 이 플레이어가 종료를 요청
	// EQuitPreference::Quit: 완전히 종료
	// false: PC에선 별다른 제약이 없어서 기본값 그대로
	UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
}
