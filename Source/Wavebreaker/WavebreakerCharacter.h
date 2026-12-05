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
	

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	// ── 공격 ──

	/** 공격 몽타주 (BP에서 AM_PlayerAttack 지정). 에셋을 가리키기만 하므로 포인터 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Combat)
	class UAnimMontage* AttackMontage;

	/** 공격 중이면 true → 중복 공격과 이동을 막음 */
	bool bIsAttacking = false;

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

