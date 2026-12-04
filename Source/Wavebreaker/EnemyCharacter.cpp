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

AEnemyCharacter::AEnemyCharacter()
{
	// Tick 안 씀 → 이벤트(델리게이트)와 타이머로만 동작. 적이 많아져도 가벼움
	PrimaryActorTick.bCanEverTick = false;

	// Components 패널의 [+ Add → PawnSensing]
	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensing"));
	PawnSensing->SightRadius = 2000.f;
	PawnSensing->SetPeripheralVisionAngle(180.f);   // 반각. 180 = 전방위 (360 넣으면 오히려 거의 못 봄)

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
	// 공격 중이면 추적 안 함 (BP: Branch NOT bIsAttacking)
	if (bIsAttacking)
	{
		return;
	}

	// 본 게 플레이어인지 확인 (BP: Cast To BP_ThirdPersonCharacter)
	// C++은 BP 클래스를 모르므로 BP의 부모인 C++ 클래스로 Cast
	AWavebreakerCharacter* Player = Cast<AWavebreakerCharacter>(SeenPawn);
	if (Player == nullptr)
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
	if (bIsAttacking || TargetPlayer == nullptr || AttackMontage == nullptr)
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
	if (NotifyName != FName(TEXT("Hit")) || TargetPlayer == nullptr)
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
