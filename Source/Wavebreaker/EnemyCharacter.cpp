// Wavebreaker - 적 기본 클래스

#include "EnemyCharacter.h"
#include "Perception/PawnSensingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"   // ApplyDamage
#include "TimerManager.h"
#include "Engine/Engine.h"            // GEngine (디버그 출력)
#include "WavebreakerCharacter.h"     // 플레이어 C++ 클래스 (Cast용)
#include "Components/CapsuleComponent.h"  // 죽을 때 캡슐 충돌 끄기
#include "Engine/DamageEvents.h"          // FDamageEvent (TakeDamage 매개변수)
#include "Components/WidgetComponent.h"   // 머리 위 체력바
#include "EnemyHealthBarWidget.h"         // 체력바 위젯 C++ 부모 (Cast용)

AEnemyCharacter::AEnemyCharacter()
{
	// Tick 안 씀 → 이벤트(델리게이트)와 타이머로만 동작. 적이 많아져도 가벼움
	PrimaryActorTick.bCanEverTick = false;

	// Components 패널의 [+ Add → PawnSensing]
	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensing"));
	PawnSensing->SightRadius = 2000.f;
	PawnSensing->SetPeripheralVisionAngle(180.f);   // 반각. 180 = 전방위 (360 넣으면 오히려 거의 못 봄)

	// Components 패널의 [+ Add → Widget]. 캡슐(루트)에 붙여서 적을 따라다니게
	HealthBarComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBar"));
	HealthBarComponent->SetupAttachment(RootComponent);
	// Screen = 화면에 평평하게 그림 → 카메라가 어디서 봐도 항상 정면, 거리와 상관없이 같은 크기
	// (World로 하면 3D 판자처럼 그려져서 옆에서 보면 얇아지고 멀면 작아짐)
	HealthBarComponent->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarComponent->SetDrawSize(FVector2D(150.f, 15.f));          // 화면에 그릴 크기(픽셀)
	HealthBarComponent->SetRelativeLocation(FVector(0.f, 0.f, 150.f)); // 캡슐 중심에서 위로. 덩치마다 BP에서 조절

	// 맵에 놓든 스폰하든 AI 컨트롤러가 자동으로 조종 (없으면 시야 검사도, 이동도 못 함)
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	// 이동하는 방향으로 몸을 돌림 (조종자 방향으로 도는 설정은 꺼서 서로 충돌 안 하게)
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 300.f;   // 플레이어(500)보다 느리게 → 도망칠 수 있게
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 시작할 때 체력 가득 (BP에서 MaxHealth를 바꿔도 그 값으로 채워지게 BeginPlay에서)
	Health = MaxHealth;

	// 위젯은 Super::BeginPlay 안에서 만들어짐 → 그 뒤라서 여기서 꺼낼 수 있음. 시작은 가득 찬 바
	UpdateHealthBar();

	// 델리게이트 등록은 BeginPlay에서 한 번만 (생성자 X, 여러 번 X → 중복 호출 버그)

	// ① "누굴 보면 OnSeePawn 불러 줘"
	PawnSensing->OnSeePawn.AddDynamic(this, &AEnemyCharacter::OnSeePawn);

	// ② "이동 끝나면 HandleMoveCompleted 불러 줘" (Auto Possess로 BeginPlay 전에 컨트롤러가 붙어 있음)
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->ReceiveMoveCompleted.AddDynamic(this, &AEnemyCharacter::HandleMoveCompleted);
	}

	// ③ "Montage Notify 지나면 HandleMontageNotifyBegin 불러 줘"
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &AEnemyCharacter::HandleMontageNotifyBegin);
	}
}

// ─────────────────────────────────────────────
// 감지 → 추적
// ─────────────────────────────────────────────

void AEnemyCharacter::OnSeePawn(APawn* SeenPawn)
{
	// 죽었거나 공격 중이면 추적 안 함 (BP: Branch NOT bIsAttacking)
	if (bIsDead || bIsAttacking)
	{
		return;
	}

	// 본 게 플레이어인지 확인 (BP: Cast To BP_ThirdPersonCharacter)
	// C++은 BP 클래스를 모르므로 BP의 부모인 C++ 클래스로 Cast
	AWavebreakerCharacter* Player = Cast<AWavebreakerCharacter>(SeenPawn);
	// 죽은 플레이어는 쫓지 않음 (시체 주변에 계속 몰려드는 것 방지)
	if (Player == nullptr || Player->IsDead())
	{
		return;
	}

	TargetPlayer = Player;

	// AI 컨트롤러에게 이동 명령 (BP: AI MoveTo)
	// bStopOnOverlap = true → 캡슐끼리 닿으면 멈춤. 드래곤처럼 덩치가 커도 플레이어 몸에 파고들지 않게
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->MoveToActor(Player, AcceptanceRadius, /*bStopOnOverlap*/ true);
	}
}

void AEnemyCharacter::HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result)
{
	// 도착(Success)일 때만 공격.
	// OnSeePawn이 0.5초마다 새 MoveTo를 보내면 이전 이동은 Aborted로 끝나므로, 그건 무시
	if (Result == EPathFollowingResult::Success)
	{
		Attack();
	}
}

// ─────────────────────────────────────────────
// 공격
// ─────────────────────────────────────────────

void AEnemyCharacter::Attack()
{
	if (bIsDead || bIsAttacking || TargetPlayer == nullptr || AttackMontage == nullptr)
	{
		return;
	}

	// 대상이 이미 죽었으면 휘두르지 않음 (TargetPlayer는 APawn*라서 플레이어 클래스로 Cast해 확인)
	AWavebreakerCharacter* Player = Cast<AWavebreakerCharacter>(TargetPlayer);
	if (Player && Player->IsDead())
	{
		return;
	}

	// 플레이어 쪽으로 몸 돌리기 (BP: Find Look at Rotation → Z만 연결)
	// Z를 0으로 → 높이 차이 무시, 좌우 회전만
	FVector ToTarget = TargetPlayer->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	SetActorRotation(ToTarget.Rotation());

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return;
	}

	// 재생 실패(반환값 0 이하)면 공격 상태로 만들지 않음 → 영원히 갇히는 버그 방지
	if (AnimInstance->Montage_Play(AttackMontage) <= 0.f)
	{
		return;
	}

	bIsAttacking = true;

	// 몽타주 종료 알림 등록 (FOnMontageEnded는 DYNAMIC 아님 → BindUObject)
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &AEnemyCharacter::OnAttackMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, AttackMontage);
}

void AEnemyCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (bInterrupted)
	{
		ResetAttack();   // 끊겼으면 바로 해제
	}
	else
	{
		// 끝까지 재생했으면 쿨다운 뒤 해제 (BP: Delay). false = 한 번만 실행
		GetWorldTimerManager().SetTimer(AttackCooldownTimer, this, &AEnemyCharacter::ResetAttack, AttackCooldown, false);
	}
}

void AEnemyCharacter::ResetAttack()
{
	bIsAttacking = false;
}

// ─────────────────────────────────────────────
// Hit 순간 데미지
// ─────────────────────────────────────────────

void AEnemyCharacter::HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	// 몽타주의 모든 Montage Notify마다 불리므로 "Hit"만 골라냄 (BP: Notify Name == Hit)
	if (bIsDead || NotifyName != FName(TEXT("Hit")) || TargetPlayer == nullptr)
	{
		return;
	}

	// 휘두르는 사이 플레이어가 피했으면 안 맞음 (BP: Get Distance To <= AttackRange)
	if (GetDistanceTo(TargetPlayer) > AttackRange)
	{
		return;
	}

	// 데미지 전달 → 엔진이 플레이어의 TakeDamage를 호출 (적은 플레이어 체력 코드를 몰라도 됨)
	UGameplayStatics::ApplyDamage(TargetPlayer, AttackDamage, GetController(), this, UDamageType::StaticClass());
}

// ─────────────────────────────────────────────
// 피격·죽음
// ─────────────────────────────────────────────

float AEnemyCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	// 이미 죽었으면 더 맞지 않음 (시체를 때려서 Die가 두 번 불리는 것 방지)
	if (bIsDead)
	{
		return 0.f;
	}

	// 부모 처리 먼저: 실제 적용할 데미지 계산 + BP의 Event AnyDamage 호출
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}

	Health = FMath::Clamp(Health - ActualDamage, 0.f, MaxHealth);
	UpdateHealthBar();

	// 확인용 화면 출력 (머리 위 체력바가 생기면 지움)
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Red,
			FString::Printf(TEXT("%s HP: %.0f"), *GetName(), Health));
	}

	if (Health <= 0.f)
	{
		Die();
	}

	return ActualDamage;
}

void AEnemyCharacter::Die()
{
	bIsDead = true;

	// ① 생각 멈추기: 공격 쿨다운 타이머 취소, 시야 감지 끄기
	GetWorldTimerManager().ClearTimer(AttackCooldownTimer);
	PawnSensing->SetSensingUpdatesEnabled(false);

	// ② 움직임 멈추기: 진행 중인 AI 이동 취소 → 이동 컴포넌트 자체를 정지(MOVE_None)
	//    MOVE_None은 걷기뿐 아니라 중력도 멈추므로, 아래에서 충돌을 꺼도 바닥으로 떨어지지 않음
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}
	GetCharacterMovement()->DisableMovement();

	// ③ 충돌 끄기: 플레이어가 시체에 막히지 않고, 공격 판정에도 더 이상 걸리지 않게
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 시체 위에 빈 체력바가 떠 있지 않게 숨김
	HealthBarComponent->SetVisibility(false);

	// ④ 죽는 몽타주 재생. 공격 몽타주가 재생 중이었으면 자동으로 끊김
	//    (몽타주에서 Auto Blend Out을 꺼 뒀으니 마지막 프레임 = 쓰러진 자세로 멈춤)
	if (DeathMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(DeathMontage);
		}
	}

	// ⑤ CorpseLifeSpan초 뒤 엔진이 알아서 Destroy (타이머를 직접 만들 필요 없음)
	SetLifeSpan(CorpseLifeSpan);

	// ⑥ "나 죽었어" 방송 → 구독 중인 WaveSpawner가 남은 적 수를 줄임
	OnEnemyDied.Broadcast(this);
}

void AEnemyCharacter::StartChasing(APawn* Target)
{
	if (bIsDead || Target == nullptr)
	{
		return;
	}

	TargetPlayer = Target;

	// OnSeePawn과 같은 이동 명령. 차이는 "봤을 때"가 아니라 "명령받았을 때" 실행된다는 것뿐
	// (도착하면 HandleMoveCompleted → Attack 흐름은 그대로)
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->MoveToActor(Target, AcceptanceRadius, /*bStopOnOverlap*/ true);
	}
}

// ─────────────────────────────────────────────
// 체력바
// ─────────────────────────────────────────────

void AEnemyCharacter::UpdateHealthBar()
{
	// GetUserWidgetObject = 컴포넌트가 만든 WBP 인스턴스. 타입은 UUserWidget이라 우리 클래스로 Cast
	// (BP에서 Widget Class를 지정 안 했거나 다른 위젯이면 nullptr → 아무것도 안 함)
	UEnemyHealthBarWidget* HealthBarWidget = Cast<UEnemyHealthBarWidget>(HealthBarComponent->GetUserWidgetObject());
	if (HealthBarWidget && MaxHealth > 0.f)   // MaxHealth가 0이면 나눗셈 문제 → 방지
	{
		HealthBarWidget->SetHealthPercent(Health / MaxHealth);
	}
}
