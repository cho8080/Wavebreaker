// Wavebreaker - 웨이브 스포너
// 레벨에 하나 놓는 액터. 스폰 위치(Target Point)와 웨이브 구성(웨이브별 마릿수)은 에디터에서 지정

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WaveSpawner.generated.h"

class AEnemyCharacter;

/** 웨이브 시작 방송 (나중에 "WAVE 2" 같은 UI가 구독) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWaveStarted, int32, WaveNumber);

/** 마지막 웨이브까지 전부 깼을 때 방송 (12/10 클리어 화면이 구독) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllWavesCleared);

UCLASS()
class WAVEBREAKER_API AWaveSpawner : public AActor
{
	GENERATED_BODY()

public:
	AWaveSpawner();

	UPROPERTY(BlueprintAssignable, Category = "Wave")
	FOnWaveStarted OnWaveStarted;

	UPROPERTY(BlueprintAssignable, Category = "Wave")
	FOnAllWavesCleared OnAllWavesCleared;

	/** 전체 웨이브 수 (HUD의 "WAVE 2 / 3"에서 뒤쪽 숫자) */
	int32 GetTotalWaves() const { return EnemiesPerWave.Num(); }   // 웨이브별 마릿수 배열의 원소 개수 = 웨이브 수. const = 값을 바꾸지 않는 함수

protected:
	virtual void BeginPlay() override;

	// ── 에디터에서 정하는 값 ──

	/** 소환할 적 (BP_Enemy_Nightmare). 에셋이 아니라 '클래스'를 고르는 거라 TSubclassOf */
	UPROPERTY(EditAnywhere, Category = "Wave")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	/**
	 * 소환 위치들. 레벨에 놓은 Target Point를 끌어다 넣음.
	 * 레벨 안의 특정 액터를 가리키므로, BP 기본값이 아니라 레벨에 놓은 인스턴스에서만 지정 가능 (EditInstanceOnly)
	 */
	UPROPERTY(EditInstanceOnly, Category = "Wave")
	TArray<AActor*> SpawnPoints;

	/** 웨이브별 마릿수. 원소 개수 = 웨이브 수. 예: {3, 5, 8} → 3웨이브 */
	UPROPERTY(EditAnywhere, Category = "Wave")
	TArray<int32> EnemiesPerWave = { 3, 5, 8 };

	/** 게임 시작 후 첫 웨이브까지 대기(초) */
	UPROPERTY(EditAnywhere, Category = "Wave")
	float FirstWaveDelay = 2.f;

	/** 웨이브를 깬 뒤 다음 웨이브까지 쉬는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Wave")
	float TimeBetweenWaves = 3.f;

	/** 한 웨이브 안에서 적을 한 마리씩 내보내는 간격(초). 한꺼번에 나오면 서로 겹쳐서 끼임 */
	UPROPERTY(EditAnywhere, Category = "Wave")
	float SpawnInterval = 0.5f;

	// ── 진행 상태 (플레이 중 Details에서 확인용) ──

	/** 지금 웨이브 번호(0부터). -1 = 아직 시작 전 */
	UPROPERTY(VisibleInstanceOnly, Category = "Wave|State")
	int32 CurrentWaveIndex = -1;

	/** 이번 웨이브에서 아직 안 나온 적 수 */
	UPROPERTY(VisibleInstanceOnly, Category = "Wave|State")
	int32 EnemiesLeftToSpawn = 0;

	/** 지금 살아 있는 적 수. 0이 되고 + 더 나올 적도 없으면 웨이브 클리어 */
	UPROPERTY(VisibleInstanceOnly, Category = "Wave|State")
	int32 AliveEnemies = 0;

	FTimerHandle WaveTimer;    // 다음 웨이브 시작 대기
	FTimerHandle SpawnTimer;   // 한 마리씩 소환 반복

	void StartNextWave();
	void SpawnOneEnemy();

	/** 적의 OnEnemyDied 방송을 받는 함수. AddDynamic용이라 UFUNCTION 필수 */
	UFUNCTION()
	void HandleEnemyDied(AEnemyCharacter* DeadEnemy);
};
