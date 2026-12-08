// Wavebreaker - 웨이브 스포너

#include "WaveSpawner.h"
#include "EnemyCharacter.h"
#include "WavebreakerCharacter.h"     // 플레이어가 죽었는지 확인
#include "Kismet/GameplayStatics.h"   // GetPlayerPawn
#include "Engine/Engine.h"            // GEngine (화면 디버그 출력)
#include "TimerManager.h"

AWaveSpawner::AWaveSpawner()
{
	// 매 프레임 할 일이 없음. 전부 타이머와 델리게이트로 처리 → Tick 끔 (성능)
	PrimaryActorTick.bCanEverTick = false;
}

void AWaveSpawner::BeginPlay()
{
	Super::BeginPlay();

	// 설정 누락을 플레이 시작하자마자 알 수 있게
	if (EnemyClass == nullptr || SpawnPoints.Num() == 0 || EnemiesPerWave.Num() == 0)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Red,
				TEXT("WaveSpawner: Enemy Class / Spawn Points / Enemies Per Wave 를 설정하세요"));
		}
		return;
	}

	GetWorldTimerManager().SetTimer(WaveTimer, this, &AWaveSpawner::StartNextWave, FirstWaveDelay, false);
}

void AWaveSpawner::StartNextWave()
{
	++CurrentWaveIndex;
	EnemiesLeftToSpawn = EnemiesPerWave[CurrentWaveIndex];

	// 사람에게 보여 주는 번호는 1부터
	OnWaveStarted.Broadcast(CurrentWaveIndex + 1);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow,
			FString::Printf(TEXT("WAVE %d / %d  (%d마리)"), CurrentWaveIndex + 1, EnemiesPerWave.Num(), EnemiesLeftToSpawn));
	}

	// 한 마리씩 SpawnInterval초마다 소환 (true = 반복). 다 나오면 SpawnOneEnemy 안에서 멈춤
	GetWorldTimerManager().SetTimer(SpawnTimer, this, &AWaveSpawner::SpawnOneEnemy, SpawnInterval, true, 0.f);
}

void AWaveSpawner::SpawnOneEnemy()
{
	// 이번 웨이브 분량을 다 냈거나 플레이어가 죽었으면 소환 중단
	AWavebreakerCharacter* Player = Cast<AWavebreakerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (EnemiesLeftToSpawn <= 0 || Player == nullptr || Player->IsDead())
	{
		GetWorldTimerManager().ClearTimer(SpawnTimer);
		return;
	}

	// 스폰 위치 중 하나를 무작위로 (매번 같은 곳에서만 나오지 않게)
	AActor* SpawnPoint = SpawnPoints[FMath::RandRange(0, SpawnPoints.Num() - 1)];
	if (SpawnPoint == nullptr)
	{
		--EnemiesLeftToSpawn;   // 빈 칸이 있어도 무한 반복하지 않게 하나 줄이고 넘어감
		return;
	}

	// 스폰 자리에 다른 적이 서 있으면 엔진이 살짝 옆으로 밀어서라도 소환
	// (기본값은 "겹치면 소환 안 함"이라 적이 몰리면 소환이 조용히 실패함)
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AEnemyCharacter* Enemy = GetWorld()->SpawnActor<AEnemyCharacter>(
		EnemyClass, SpawnPoint->GetActorLocation(), SpawnPoint->GetActorRotation(), Params);

	--EnemiesLeftToSpawn;

	if (Enemy)
	{
		++AliveEnemies;

		// "이 적이 죽으면 HandleEnemyDied 불러 줘" (적의 방송 구독)
		Enemy->OnEnemyDied.AddDynamic(this, &AWaveSpawner::HandleEnemyDied);

		// 시야 밖에서 나와도 곧장 플레이어에게 오도록
		Enemy->StartChasing(Player);
	}
}

void AWaveSpawner::HandleEnemyDied(AEnemyCharacter* DeadEnemy)
{
	--AliveEnemies;

	// 아직 살아 있는 적이 있거나, 이번 웨이브에서 더 나올 적이 있으면 계속
	if (AliveEnemies > 0 || EnemiesLeftToSpawn > 0)
	{
		return;
	}

	// 웨이브 클리어
	const bool bHasNextWave = (CurrentWaveIndex + 1) < EnemiesPerWave.Num();
	if (bHasNextWave)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green,
				FString::Printf(TEXT("WAVE %d CLEAR!"), CurrentWaveIndex + 1));
		}
		GetWorldTimerManager().SetTimer(WaveTimer, this, &AWaveSpawner::StartNextWave, TimeBetweenWaves, false);
	}
	else
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, TEXT("ALL WAVES CLEAR!"));
		}
		OnAllWavesCleared.Broadcast();
	}
}
