#include "Gameplay/ChamberPlayerController.h"
#include "Gameplay/ChamberGameMode.h"
#include "InputCoreTypes.h"

AChamberPlayerController::AChamberPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AChamberPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
}

void AChamberPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AChamberPlayerController::OnKeyFireDealer);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AChamberPlayerController::OnKeyFireSelf);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AChamberPlayerController::OnKeyContinue);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AChamberPlayerController::OnKeyRestart);

	const FKey SlotKeys[6] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
	for (int32 i = 0; i < 6; ++i)
	{
		FInputKeyBinding Binding(FInputChord(SlotKeys[i]), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &AChamberPlayerController::OnKeyUseItemSlot, i);
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	}
}

void AChamberPlayerController::OnKeyFireDealer()
{
	if (AChamberGameMode* GM = GetWorld() ? Cast<AChamberGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GM->HandlePlayerFire(false);
	}
}

void AChamberPlayerController::OnKeyFireSelf()
{
	if (AChamberGameMode* GM = GetWorld() ? Cast<AChamberGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GM->HandlePlayerFire(true);
	}
}

void AChamberPlayerController::OnKeyContinue()
{
	if (AChamberGameMode* GM = GetWorld() ? Cast<AChamberGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GM->HandlePrimaryContinue();
	}
}

void AChamberPlayerController::OnKeyRestart()
{
	if (AChamberGameMode* GM = GetWorld() ? Cast<AChamberGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GM->StartNewRun();
	}
}

void AChamberPlayerController::OnKeyUseItemSlot(int32 SlotIndex)
{
	if (AChamberGameMode* GM = GetWorld() ? Cast<AChamberGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GM->HandlePlayerUseItem(SlotIndex);
	}
}