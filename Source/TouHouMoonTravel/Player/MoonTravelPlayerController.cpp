// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Player/MoonTravelPlayerController.h"
#include "Player/MoonTravelCharacter.h"
#include "InputCoreTypes.h"

AMoonTravelPlayerController::AMoonTravelPlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void AMoonTravelPlayerController::BeginPlay()
{
	Super::BeginPlay();
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void AMoonTravelPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	AMoonTravelCharacter* MoonChar = Cast<AMoonTravelCharacter>(GetPawn());
	if (!MoonChar)
	{
		return;
	}

	float RightX = 0.0f;
	float UpNegY = 0.0f;
	if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) RightX += 1.0f;
	if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left))  RightX -= 1.0f;
	if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up))    UpNegY += 1.0f;
	if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down))  UpNegY -= 1.0f;

	MoonChar->ApplyPlanarMoveInput(RightX, UpNegY);
}

void AMoonTravelPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AMoonTravelPlayerController::OnInteractPressed);
	InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AMoonTravelPlayerController::OnCycleDriveModePressed);
	InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AMoonTravelPlayerController::OnHornPressed);
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &AMoonTravelPlayerController::OnPetRabbitPressed);
	InputComponent->BindKey(EKeys::Y, IE_Pressed, this, &AMoonTravelPlayerController::OnFeedDangoPressed);
	InputComponent->BindKey(EKeys::G, IE_Pressed, this, &AMoonTravelPlayerController::OnToggleRabbitFollowPressed);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AMoonTravelPlayerController::OnCycleFacilityPressed);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AMoonTravelPlayerController::OnBuildFacilityPressed);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMoonTravelPlayerController::OnNextTapePressed);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AMoonTravelPlayerController::OnPhotoPressed);
	InputComponent->BindKey(EKeys::U, IE_Pressed, this, &AMoonTravelPlayerController::OnUpgradeHomePressed);
}

void AMoonTravelPlayerController::OnInteractPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->PrimaryInteract();
}

void AMoonTravelPlayerController::OnCycleDriveModePressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->CycleRoverDriveMode();
}

void AMoonTravelPlayerController::OnHornPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->CallRoverHorn();
}

void AMoonTravelPlayerController::OnPetRabbitPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->InteractWithRabbit(false);
}

void AMoonTravelPlayerController::OnFeedDangoPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->InteractWithRabbit(true);
}

void AMoonTravelPlayerController::OnToggleRabbitFollowPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleRabbitFollow();
}

void AMoonTravelPlayerController::OnCycleFacilityPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->CycleSelectedFacility();
}

void AMoonTravelPlayerController::OnBuildFacilityPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->BuildSelectedFacility();
}

void AMoonTravelPlayerController::OnNextTapePressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->NextRoverTape();
}

void AMoonTravelPlayerController::OnPhotoPressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->TakePolaroidPhoto(false);
}

void AMoonTravelPlayerController::OnUpgradeHomePressed()
{
	if (AMoonTravelCharacter* C = Cast<AMoonTravelCharacter>(GetPawn())) C->TryUpgradeHomeBase();
}
