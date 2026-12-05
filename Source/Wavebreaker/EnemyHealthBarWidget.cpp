// Wavebreaker - 적 머리 위 체력바 위젯

#include "EnemyHealthBarWidget.h"
#include "Components/ProgressBar.h"   // UProgressBar::SetPercent

void UEnemyHealthBarWidget::SetHealthPercent(float Percent)
{
	if (HealthBar)
	{
		// Progress Bar는 0~1 범위만 의미 있음 → 범위 밖 값이 와도 안전하게 Clamp
		HealthBar->SetPercent(FMath::Clamp(Percent, 0.f, 1.f));
	}
}
