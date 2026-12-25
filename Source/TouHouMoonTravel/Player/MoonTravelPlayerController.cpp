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
	if (!MoonChar) return;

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
	if (!InputComponent) return;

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

	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &AMoonTravelPlayerController::OnCabinMenuPressed);
	InputComponent->BindKey(EKeys::V, IE_Pressed, this, &AMoonTravelPlayerController::OnCampTentPressed);
	InputComponent->BindKey(EKeys::J, IE_Pressed, this, &AMoonTravelPlayerController::OnJournalMenuPressed);
	InputComponent->BindKey(EKeys::Z, IE_Pressed, this, &AMoonTravelPlayerController::OnAmbientCruisePressed);
	InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AMoonTravelPlayerController::OnMuteAudioPressed);
	InputComponent->BindKey(EKeys::F5, IE_Pressed, this, &AMoonTravelPlayerController::OnQuickSavePressed);
	InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &AMoonTravelPlayerController::OnQuickLoadPressed);
	InputComponent->BindKey(EKeys::X, IE_Pressed, this, &AMoonTravelPlayerController::OnSkipLoopPressed);
	InputComponent->BindKey(EKeys::K, IE_Pressed, this, &AMoonTravelPlayerController::OnDepartureChoicePressed);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AMoonTravelPlayerController::OnCloseMenuPressed);
}

void AMoonTravelPlayerController::OnInteractPressed()         { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->PrimaryInteract(); }
void AMoonTravelPlayerController::OnCycleDriveModePressed()   { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->CycleRoverDriveMode(); }
void AMoonTravelPlayerController::OnHornPressed()             { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->CallRoverHorn(); }
void AMoonTravelPlayerController::OnPetRabbitPressed()        { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->InteractWithRabbit(false); }
void AMoonTravelPlayerController::OnFeedDangoPressed()        { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->InteractWithRabbit(true); }
void AMoonTravelPlayerController::OnToggleRabbitFollowPressed(){ if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleRabbitFollow(); }
void AMoonTravelPlayerController::OnCycleFacilityPressed()    { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->CycleSelectedFacility(); }
void AMoonTravelPlayerController::OnBuildFacilityPressed()    { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->BuildSelectedFacility(); }
void AMoonTravelPlayerController::OnNextTapePressed()         { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->NextRoverTape(); }
void AMoonTravelPlayerController::OnPhotoPressed()            { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->TakePolaroidPhoto(false); }
void AMoonTravelPlayerController::OnUpgradeHomePressed()      { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->TryUpgradeHomeBase(); }
void AMoonTravelPlayerController::OnCabinMenuPressed()        { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleMenuMode(EMoonMenuMode::CabinInteract); }
void AMoonTravelPlayerController::OnCampTentPressed()         { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleCampTent(); }
void AMoonTravelPlayerController::OnJournalMenuPressed()      { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleMenuMode(EMoonMenuMode::JournalAlbum); }
void AMoonTravelPlayerController::OnAmbientCruisePressed()    { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleAmbientCruiseMode(); }
void AMoonTravelPlayerController::OnMuteAudioPressed()        { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ToggleAudioMute(); }
void AMoonTravelPlayerController::OnQuickSavePressed()        { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ManualSaveGame(); }
void AMoonTravelPlayerController::OnQuickLoadPressed()        { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->ManualLoadGame(); }
void AMoonTravelPlayerController::OnSkipLoopPressed()         { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->SkipSlowLoopTime(); }
void AMoonTravelPlayerController::OnDepartureChoicePressed()  { if (auto* C = Cast<AMoonTravelCharacter>(GetPawn())) C->OpenDepartureChoiceAtHome(); }
void AMoonTravelPlayerController::OnCloseMenuPressed()
{
	if (auto* C = Cast<AMoonTravelCharacter>(GetPawn()))
	{
		if (C->CurrentMenuMode == EMoonMenuMode::TitleScreen)
		{
			return; // 标题开始场景只能点【新游戏】或【继续游戏】进入
		}
		if (C->CurrentMenuMode != EMoonMenuMode::None)
		{
			C->CloseMenuMode();
		}
		else if (C->bAmbientCruiseMode)
		{
			C->ToggleAmbientCruiseMode();
		}
	}
}
