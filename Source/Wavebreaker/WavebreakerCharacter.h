// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"   // FBranchingPointNotifyPayload (HandleMontageNotifyBegin 매개변수, UFUNCTION이라 헤더에 필요)
#include "WavebreakerCharacter.generated.h"


UCLASS(config=Game)
class AWavebreakerCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* FollowCamera;
	
	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputMappingContext* DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* LookAction;

	/** Attack Input Action (BP에서 IA_Attack 지정) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* AttackAction;

public:
	AWavebreakerCharacter();

	/** 데미지를 받으면 엔진이 호출 (BP의 Event AnyDamage에 해당) */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	/** 죽었는지 (적이 공격·추적을 멈출 때 확인) */
	bool IsDead() const { return bIsDead; }

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	// ── 공격 ──

	/** 공격 몽타주 (BP에서 AM_PlayerAttack 지정). 에셋을 가리키기만 하므로 포인터 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Combat)
	class UAnimMontage* AttackMontage;

	/** 공격 중이면 true → 중복 공격을 막음 (이동은 막지 않고 느리게만 함) */
	bool bIsAttacking = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat)   // BP에서 조절 가능
	float AttackMoveSpeedMultiplier = 0.6f;                         // 공격 중 이동 속도 배율. 0.6 = 평소의 60% (1.0이면 그대로)

	float DefaultMaxWalkSpeed = 0.f;                                // 평소 이동 속도. 공격이 끝나면 이 값으로 되돌림 (BeginPlay에서 저장)

	/** 마우스 왼쪽 클릭 시 호출 */
	void Attack();

	/** 몽타주가 끝나거나 끊겼을 때 호출 (FOnMontageEnded가 정한 매개변수 모양) */
	void OnAttackMontageEnded(class UAnimMontage* Montage, bool bInterrupted);

	/** 한 번 휘두를 때 데미지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat)
	float AttackDamage = 25.f;

	/** 판정 구의 중심을 몸 앞쪽 몇 cm에 둘지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat)
	float AttackForwardOffset = 120.f;

	/** 판정 구의 반지름 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat)
	float AttackRadius = 100.f;

	/** 판정 범위를 화면에 빨간 구로 그릴지 (범위 맞출 때만 켜기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat)
	bool bDrawAttackDebug = true;

	/** 공격 몽타주의 "Hit" 노티파이 순간 호출 → 앞쪽 범위 안의 적에게 데미지. AddDynamic용이라 UFUNCTION 필수 */
	UFUNCTION()
	void HandleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);

	// ── 체력 ──

	/** 최대 체력. BP에서 조절 가능 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat)
	float MaxHealth = 100.f;

	/** 현재 체력. 게임이 바꾸는 값이라 BP에서는 읽기만 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = Combat)
	float Health = 0.f;

	// ── 죽음·게임오버 ──

	/** 죽는 몽타주 (BP에서 AM_PlayerDie 지정, Auto Blend Out 끈 것) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Combat)
	class UAnimMontage* DeathMontage;

	/** 게임오버 화면으로 띄울 WBP (BP에서 WBP_GameOver 지정). 에셋이 아니라 '클래스'를 고르는 거라 TSubclassOf */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = UI)
	TSubclassOf<class UUserWidget> GameOverWidgetClass;

	/** 죽고 나서 게임오버 화면이 뜨기까지 시간(초). 쓰러지는 모습을 보여 줄 여유 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = UI)
	float GameOverDelay = 2.f;

	/** 한 번 true가 되면 공격·피격을 막음 */
	bool bIsDead = false;

	FTimerHandle GameOverTimer;

	/** 체력이 0이 됐을 때 한 번 호출 */
	void Die();

	/** GameOverDelay초 뒤 타이머가 호출 → 게임오버 화면 띄우기 */
	void ShowGameOver();

	// ── HUD·클리어 ──

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = UI)   // BP의 Class Defaults에서 지정
	TSubclassOf<class UUserWidget> WaveHUDWidgetClass;            // 웨이브 표시 HUD로 띄울 WBP (WBP_WaveHUD)

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = UI)   // BP의 Class Defaults에서 지정
	TSubclassOf<class UUserWidget> ClearWidgetClass;              // 클리어 화면으로 띄울 WBP (WBP_Clear, 부모는 GameOverWidget)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = UI)      // BP·레벨 배치본 어디서든 조절
	float ClearDelay = 1.5f;                                      // 마지막 웨이브를 깬 뒤 클리어 화면까지 기다리는 시간(초)

	UPROPERTY()                                                   // 에디터엔 안 보이지만, GC가 이 포인터를 알게 해서 쓰는 동안 위젯이 지워지지 않게
	class UUserWidget* WaveHUDWidget;                             // 지금 화면에 붙어 있는 HUD (결과 화면이 뜰 때 떼어 내려고 기억)

	FTimerHandle ClearTimer;                                      // 클리어 화면 타이머의 번호표 (SetTimer가 번호를 적어 줌)

	UFUNCTION()                                                   // AddDynamic으로 묶으려면 필수
	void HandleAllWavesCleared();                                 // 스포너의 "전부 클리어" 방송을 받는 함수

	void ShowClear();                                             // 타이머가 호출 → 클리어 화면 띄우기

	void ShowResultScreen(TSubclassOf<class UUserWidget> WidgetClass);  // 게임오버·클리어 공용: 결과 화면을 띄우고 마우스 입력으로 전환

protected:
	// APawn interface
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	// To add mapping context
	virtual void BeginPlay();

public:
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

