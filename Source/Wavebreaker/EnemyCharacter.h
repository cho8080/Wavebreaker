// Wavebreaker - 적 기본 클래스
// 로직(감지·추적·공격·데미지)은 C++, 메시·애니메이션·몽타주는 BP 자식에서 지정

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AITypes.h"                              // FAIRequestID (HandleMoveCompleted 매개변수)
#include "Navigation/PathFollowingComponent.h"    // EPathFollowingResult (HandleMoveCompleted 매개변수)
#include "Animation/AnimInstance.h"               // FBranchingPointNotifyPayload (HandleMontageNotifyBegin 매개변수)
#include "EnemyCharacter.generated.h"             // 항상 include 중 마지막

class UPawnSensingComponent;
class UAnimMontage;
class UWidgetComponent;
class AEnemyCharacter;

/**
 * "적이 죽었다"는 방송. 누가 듣는지는 적이 몰라도 됨 (지금은 WaveSpawner가 구독).
 * DYNAMIC = AddDynamic·BP 바인딩 가능, MULTICAST = 여러 곳이 동시에 구독 가능.
 * 매크로는 include 뒤, UCLASS 앞에 둬야 함
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyDied, AEnemyCharacter*, DeadEnemy);

UCLASS()
class WAVEBREAKER_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	/** 데미지를 받으면 엔진이 호출 (플레이어의 ApplyDamage → 여기) */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	/** 죽었는지 (플레이어 공격 판정 등 바깥에서 확인용) */
	bool IsDead() const { return bIsDead; }

	/** 죽는 순간 한 번 방송. BlueprintAssignable = BP에서도 이벤트로 받을 수 있음 */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnEnemyDied OnEnemyDied;

	/**
	 * 눈으로 보지 않아도 바로 쫓아가게 하는 명령.
	 * 스포너가 시야 밖에서 소환한 적도 곧장 플레이어에게 오게 하려고 씀
	 */
	void StartChasing(APawn* Target);

protected:
	virtual void BeginPlay() override;

	// ── 컴포넌트 ──

	/** 적의 눈. 시야 안에 플레이어가 들어오면 OnSeePawn을 방송 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UPawnSensingComponent* PawnSensing;

	/** 머리 위 체력바를 띄우는 컴포넌트. 어떤 WBP를 띄울지(Widget Class)는 BP에서 지정 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	UWidgetComponent* HealthBarComponent;

	// ── 설정값 (BP 자식에서 적 종류별로 조절) ──

	/** 공격 몽타주 (BP에서 지정, Montage Notify "Hit" 필요) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	UAnimMontage* AttackMontage;

	/** Hit 순간 플레이어가 이 거리 안에 있어야 맞음 (액터 중심 간 거리라서, 덩치 큰 적은 크게) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackRange = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackDamage = 10.f;

	/** 공격이 끝나고 다음 공격까지 쉬는 시간 (BP의 Delay) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackCooldown = 0.5f;

	/** 플레이어와 이만큼 가까워지면 "도착"으로 봄 (캡슐끼리 닿은 뒤 추가 거리) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float AcceptanceRadius = 50.f;

	// ── 상태 ──

	/** 쫓아가는 대상 (BP의 TargetPlayer) */
	UPROPERTY(VisibleInstanceOnly, Category = "AI")
	APawn* TargetPlayer = nullptr;

	bool bIsAttacking = false;

	FTimerHandle AttackCooldownTimer;

	// ── 체력·죽음 ──

	/** 최대 체력 (적 종류별로 BP에서 조절) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float MaxHealth = 100.f;

	/** 현재 체력. 게임이 바꾸는 값이라 BP에서는 읽기만 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat")
	float Health = 0.f;

	/** 죽는 몽타주 (BP에서 AM_Nightmare_Die 지정, Auto Blend Out 끈 것) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	UAnimMontage* DeathMontage;

	/** 죽고 나서 시체가 사라지기까지 시간(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float CorpseLifeSpan = 5.f;

	/** 한 번 true가 되면 모든 행동(추적·공격·피격)을 막음 */
	bool bIsDead = false;

	/** 체력이 0이 됐을 때 한 번 호출 */
	void Die();

	/** 현재 체력 비율을 체력바 위젯에 전달 */
	void UpdateHealthBar();

	// ── 이벤트 받는 함수 (델리게이트에 등록) ──

	/** PawnSensing이 누군가를 봤을 때 (BP의 On See Pawn). AddDynamic용이라 UFUNCTION 필수 */
	UFUNCTION()
	void OnSeePawn(APawn* SeenPawn);

	/** AI 이동이 끝났을 때 (BP AI MoveTo의 On Success). AddDynamic용이라 UFUNCTION 필수 */
	UFUNCTION()
	void HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result);

	/** 몽타주가 Montage Notify를 지날 때 (BP Play Montage의 On Notify Begin). UFUNCTION 필수 */
	UFUNCTION()
	void HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);

	// ── 공격 ──

	/** BP의 Attack 커스텀 이벤트 */
	void Attack();

	/** 몽타주 종료 (BindUObject용이라 UFUNCTION 불필요) */
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	/** 쿨다운 뒤 공격 가능 상태로 */
	void ResetAttack();
};
