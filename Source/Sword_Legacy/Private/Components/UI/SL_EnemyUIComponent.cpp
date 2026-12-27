#include "Components/UI/SL_EnemyUIComponent.h"
#include "UI/Widgets/SL_WidgetBase.h"

void USL_EnemyUIComponent::DeferBossBar(TObjectPtr<USL_WidgetBase> Widget)
{
	DeferredBossBar = Widget;

	if (DeferredBossBar)
	{
		DeferredBossBar->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USL_EnemyUIComponent::ShowDeferredBossBar()
{
	if (DeferredBossBar)
	{
		DeferredBossBar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		DeferredBossBar = nullptr;
	}
}

void USL_EnemyUIComponent::RegisterEnemyDrawnWidget(USL_WidgetBase* InWidgetToRegister)
{
	EnemyDrawnWidgets.Add(InWidgetToRegister);
}

void USL_EnemyUIComponent::RemoveEnemyDrawnWidgetsIfAny()
{
	if (EnemyDrawnWidgets.IsEmpty()) return;
	
	for (USL_WidgetBase* DrawnWidget : EnemyDrawnWidgets)
	{
		if (DrawnWidget)
		{
			DrawnWidget->RemoveFromParent();
		}
	}
	EnemyDrawnWidgets.Empty();
}