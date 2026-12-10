// Copyright Epic Games, Inc. All Rights Reserved.

#include "WavebreakerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Animation/AnimInstance.h"   // Montage_Play, Montage_SetEndDelegate
#include "Animation/AnimMontage.h"    // UAnimMontage 타입 정의
#include "Engine/DamageEvents.h"      // FDamageEvent (UE 5.1부터 이 헤더로 분리됨)
#include "Engine/Engine.h"            // GEngine (화면 디버그 출력)
#include "Kismet/GameplayStatics.h"   // ApplyDamage
#include "Engine/World.h"              // OverlapMultiByObjectType, FOverlapResult
#include "DrawDebugHelpers.h"         // DrawDebugSphere (판정 범위 확인용)
#include "EnemyCharacter.h"           // 맞은 대상이 적인지 Cast
#include "Blueprint/UserWidget.h"     // CreateWidget (게임오버 화면)
#include "TimerManager.h"             // 게임오버 지연 타이머
#include "WaveSpawner.h"               // 마지막 웨이브 클리어 방송 구독


//////////////////////////////////////////////////////////////////////////
// AWavebreakerCharacter

AWavebreakerCharacter::AWavebreakerCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // The camera follows at this distance behind the character	
	CameraBoom->bUsePawnControlRotation = true; // Rotate the arm based on the controller

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
	FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AWavebreakerCharacter::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();

	// 시작할 때 체력 가득. (생성자가 아니라 여기서 하는 이유: BP에서 MaxHealth를 바꿔도 그 값으로 채워지게)
	Health = MaxHealth;

	// MaxWalkSpeed: 캐릭터가 걷기·달리기로 낼 수 있는 최고 속도
	// BP에서 정한 평소 속도를 저장해 둠 → 공격 중에 낮췄다가 끝나면 이 값으로 되돌리려고
	DefaultMaxWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;

	// "몽타주가 Montage Notify를 지나면 HandleMontageNotifyBegin 불러 줘" (적과 같은 방식)
	// 생성자가 아니라 BeginPlay: 이때는 메시에 ABP_Clown 인스턴스가 만들어져 있음
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &AWavebreakerCharacter::HandleMontageNotifyBegin);
	}

	//Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}

		// ── 웨이브 표시 HUD ──
		if (WaveHUDWidgetClass)           // BP에서 WBP_WaveHUD를 지정했을 때만
		{
			// CreateWidget: 위젯을 실제로 만듦 (BP의 Create Widget). 만들기만 하고 화면엔 아직 안 붙음
			// PlayerController: 주인 = 이 플레이어의 컨트롤러 / WaveHUDWidgetClass: 만들 위젯 = WBP_WaveHUD
			// 나중에 결과 화면이 뜰 때 떼어 내려고 멤버 변수 WaveHUDWidget에 저장
			WaveHUDWidget = CreateWidget<UUserWidget>(PlayerController, WaveHUDWidgetClass);

			if (WaveHUDWidget)            // 생성에 성공했으면
			{
				// AddToViewport: 화면에 붙여서 보이게 함
				// 글씨 바꾸기는 HUD 위젯이 스포너 방송을 직접 구독해서 처리 (캐릭터는 붙이기만)
				WaveHUDWidget->AddToViewport();
			}
		}
	}

	// ── 마지막 웨이브 클리어 방송 구독 ──

	// GetActorOfClass: 레벨에 놓인 액터 중 해당 클래스인 것을 처음 하나 찾아 줌 (없으면 nullptr)
	// this: 이 캐릭터가 있는 레벨에서 / AWaveSpawner::StaticClass(): 웨이브 스포너를 찾아라
	AActor* FoundActor = UGameplayStatics::GetActorOfClass(this, AWaveSpawner::StaticClass());

	// Cast: AActor*를 스포너 타입으로 바꿈. 스포너가 아니거나 못 찾았으면 nullptr라 if를 건너뜀
	if (AWaveSpawner* Spawner = Cast<AWaveSpawner>(FoundActor))
	{
		// AddDynamic: 스포너의 "전부 클리어" 방송에 등록
		// this, &AWavebreakerCharacter::HandleAllWavesCleared: 방송이 오면 이 캐릭터의 HandleAllWavesCleared를 불러 줘
		Spawner->OnAllWavesCleared.AddDynamic(this, &AWavebreakerCharacter::HandleAllWavesCleared);
	}
}

//////////////////////////////////////////////////////////////////////////
// Input

void AWavebreakerCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		//Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		//Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AWavebreakerCharacter::Move);

		//Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AWavebreakerCharacter::Look);

		//Attacking
		// Started = 누른 순간 한 번만. (Triggered면 누르고 있는 동안 매 프레임 호출돼서 연타가 됨)
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &AWavebreakerCharacter::Attack);

	}

}

void AWavebreakerCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	
		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AWavebreakerCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

//////////////////////////////////////////////////////////////////////////
// Attack

void AWavebreakerCharacter::Attack()
{
	// 이미 공격 중이면 무시 (안 막으면 몽타주가 처음부터 다시 재생돼서 동작이 끊김)
	// 몽타주가 비어 있으면 무시 (BP에서 지정 안 했을 때 크래시 방지)
	if (bIsDead || bIsAttacking || AttackMontage == nullptr)
	{
		return;
	}

	// 몽타주는 메시에 붙은 ABP(ABP_Clown)가 재생함 → 그 인스턴스를 꺼냄
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return;
	}

	// 반환값 = 재생 길이. 0 이하면 재생 실패(뼈대 불일치, Slot 없음 등) → 공격 상태로 만들지 않음
	if (AnimInstance->Montage_Play(AttackMontage) > 0.f)
	{
		bIsAttacking = true;

		// 공격 중에는 멈추지 않고 느리게만 이동
		// MaxWalkSpeed: 최고 이동 속도 → 평소 속도 × 0.6 (AttackMoveSpeedMultiplier)으로 낮춤
		GetCharacterMovement()->MaxWalkSpeed = DefaultMaxWalkSpeed * AttackMoveSpeedMultiplier;

		// "몽타주가 끝나면 OnAttackMontageEnded 불러 줘" 등록
		// FOnMontageEnded는 DYNAMIC이 아닌 델리게이트 → AddDynamic이 아니라 BindUObject, UFUNCTION 불필요
		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &AWavebreakerCharacter::OnAttackMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, AttackMontage);
	}
}

void AWavebreakerCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 끝났든(Completed) 끊겼든(Interrupted) 다시 공격 가능하게
	bIsAttacking = false;

	// 최고 이동 속도를 BeginPlay에서 저장해 둔 평소 속도로 되돌림
	GetCharacterMovement()->MaxWalkSpeed = DefaultMaxWalkSpeed;
}

void AWavebreakerCharacter::HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	// Montage Notify마다 불리므로 "Hit"만 골라냄
	if (NotifyName != FName(TEXT("Hit")))
	{
		return;
	}

	// 판정 구의 중심 = 내 위치에서 바라보는 방향으로 AttackForwardOffset만큼 앞
	const FVector Center = GetActorLocation() + GetActorForwardVector() * AttackForwardOffset;

	// 이 구와 겹치는 Pawn 타입 충돌체를 전부 찾기 (적 캡슐은 Pawn 타입)
	// 적은 '한 명'이 아니라 '범위 안 여러 명'을 때려야 해서, 적처럼 거리 하나로 재지 않고 구로 겹침 검사
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);   // 내 캡슐은 제외

	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		Center,
		FQuat::Identity,                             // 구라서 회전 의미 없음
		FCollisionObjectQueryParams(ECC_Pawn),       // Pawn 타입만
		FCollisionShape::MakeSphere(AttackRadius),
		Params);

	if (bDrawAttackDebug)
	{
		DrawDebugSphere(GetWorld(), Center, AttackRadius, 16, FColor::Red, false, 1.f);
	}

	// 한 적이 캡슐·메시 등 여러 충돌체로 겹칠 수 있음 → TSet으로 같은 적은 한 번만
	TSet<AEnemyCharacter*> HitEnemies;
	for (const FOverlapResult& Result : Overlaps)
	{
		AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(Result.GetActor());
		if (Enemy && !Enemy->IsDead())
		{
			HitEnemies.Add(Enemy);
		}
	}

	// 데미지 전달 → 엔진이 각 적의 TakeDamage를 호출
	for (AEnemyCharacter* Enemy : HitEnemies)
	{
		UGameplayStatics::ApplyDamage(Enemy, AttackDamage, GetController(), this, UDamageType::StaticClass());
	}
}

//////////////////////////////////////////////////////////////////////////
// Health

float AWavebreakerCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	// 이미 죽었으면 더 맞지 않음 (Die가 두 번 불려 게임오버 화면이 두 장 뜨는 것 방지)
	if (bIsDead)
	{
		return 0.f;
	}

	// 부모 처리 먼저: 실제 적용할 데미지를 계산하고, BP의 Event AnyDamage도 여기서 불림
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}

	// 0 아래로 내려가지 않게 Clamp
	Health = FMath::Clamp(Health - ActualDamage, 0.f, MaxHealth);

	// 확인용 화면 출력 (나중에 체력바 UI가 생기면 지움)
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Green,
			FString::Printf(TEXT("Player HP: %.0f"), Health));
	}

	if (Health <= 0.f)
	{
		Die();
	}

	return ActualDamage;
}

//////////////////////////////////////////////////////////////////////////
// Death & Game Over

void AWavebreakerCharacter::Die()
{
	bIsDead = true;

	// ① 입력 끊기: 이동·카메라·공격 키가 이 캐릭터에 전달되지 않음
	//    (Move/Look/Attack에 일일이 bIsDead 검사를 넣는 대신 입력 자체를 끊음)
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (PC)
	{
		DisableInput(PC);
	}

	// ② 움직임 멈추기: 달리던 속도로 미끄러지지 않게 즉시 정지 → 이동 컴포넌트 정지
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// ③ 죽는 몽타주 재생. 공격 몽타주가 재생 중이었으면 자동으로 끊김
	//    (Auto Blend Out을 꺼 뒀으니 쓰러진 자세로 멈춤)
	if (DeathMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(DeathMontage);
		}
	}

	// ④ 쓰러지는 모습을 보여 준 뒤 게임오버 화면 (false = 한 번만)
	GetWorldTimerManager().SetTimer(GameOverTimer, this, &AWavebreakerCharacter::ShowGameOver, GameOverDelay, false);
}

void AWavebreakerCharacter::ShowGameOver()
{
	ShowResultScreen(GameOverWidgetClass);   // 아래 공용 함수에 게임오버 화면(WBP_GameOver)을 넘겨서 띄움
}

void AWavebreakerCharacter::HandleAllWavesCleared()
{
	// SetTimer: 일정 시간 뒤에 함수를 부르도록 예약
	// ClearTimer: 타이머 번호표 (예약하면 여기에 번호가 적힘) / this, &AWavebreakerCharacter::ShowClear: 이 캐릭터의 ShowClear를 불러 줘
	// ClearDelay: 1.5초 뒤에 (마지막 적이 쓰러지는 모습을 보여 줄 여유) / false: 한 번만
	GetWorldTimerManager().SetTimer(ClearTimer, this, &AWavebreakerCharacter::ShowClear, ClearDelay, false);
}

void AWavebreakerCharacter::ShowClear()
{
	if (bIsDead)                          // 이미 죽었으면 (게임오버 화면이 떴거나 뜰 예정)
	{
		return;                           // 클리어 화면은 띄우지 않음 → 결과 화면 두 장 겹침 방지
	}

	// Cast: 이 캐릭터를 조종하는 컨트롤러를 PlayerController 타입으로 바꿈
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		// DisableInput: 이 플레이어(PC)의 입력이 캐릭터에 전달되지 않게 끊음 → 클리어 화면 뒤에서 못 움직이게
		DisableInput(PC);
	}

	ShowResultScreen(ClearWidgetClass);   // 공용 함수에 클리어 화면(WBP_Clear)을 넘겨서 띄움
}

void AWavebreakerCharacter::ShowResultScreen(TSubclassOf<UUserWidget> WidgetClass)   // WidgetClass: 띄울 결과 화면 (게임오버 또는 클리어)
{
	APlayerController* PC = Cast<APlayerController>(Controller);   // 내 컨트롤러를 PlayerController로 (아니면 nullptr)
	if (PC == nullptr || WidgetClass == nullptr)                  // 컨트롤러가 없거나 BP에서 위젯을 지정 안 했으면
	{
		return;                                                   // 띄울 수 없으니 끝
	}

	if (WaveHUDWidget)                    // 웨이브 HUD가 화면에 붙어 있으면
	{
		// RemoveFromParent: 위젯을 화면에서 떼어 냄 (AddToViewport의 반대) → 결과 화면과 HUD 글씨가 겹치지 않게
		WaveHUDWidget->RemoveFromParent();

		WaveHUDWidget = nullptr;          // 떼어 낸 위젯을 더 이상 가리키지 않게 비움
	}

	// CreateWidget: 결과 화면 위젯을 만듦. PC를 주인으로 → 위젯의 버튼에서 GetOwningPlayer()로 이 PC를 꺼냄
	UUserWidget* ResultWidget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (ResultWidget)                     // 생성에 성공했으면
	{
		ResultWidget->AddToViewport();    // 화면에 붙이기
	}

	// SetInputMode: 입력을 누가 받을지 정함
	// FInputModeUIOnly: UI만 받음 → 마우스가 카메라를 돌리지 않고 버튼 클릭에 쓰임
	PC->SetInputMode(FInputModeUIOnly());

	// bShowMouseCursor = true: 마우스 커서 보이기
	PC->bShowMouseCursor = true;
}
