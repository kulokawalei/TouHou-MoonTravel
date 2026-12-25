// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

void UMoonPixelArtSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureSpriteBaseMaterial();
}

void UMoonPixelArtSubsystem::Deinitialize()
{
	TextureCache.Empty();
	SpriteBaseMaterial = nullptr;
	Super::Deinitialize();
}

UMaterialInterface* UMoonPixelArtSubsystem::EnsureSpriteBaseMaterial()
{
	if (!SpriteBaseMaterial)
	{
		SpriteBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Paper2D/MaskedUnlitSpriteMaterial.MaskedUnlitSpriteMaterial"));
	}
	if (!SpriteBaseMaterial)
	{
		SpriteBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Paper2D/TranslucentUnlitSpriteMaterial.TranslucentUnlitSpriteMaterial"));
	}
	return SpriteBaseMaterial;
}

UTexture2D* UMoonPixelArtSubsystem::GetPixelTexture(const FString& PngFileName)
{
	if (PngFileName.IsEmpty())
	{
		return nullptr;
	}

	if (TObjectPtr<UTexture2D>* Found = TextureCache.Find(PngFileName))
	{
		if (IsValid(Found->Get()))
		{
			return Found->Get();
		}
	}

	const FString FullPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("PixelArt"), PngFileName);
	if (!FPlatformFileManager::Get().GetPlatformFile().FileExists(*FullPath))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MoonPixelArt] PNG file not found: %s"), *FullPath);
		return nullptr;
	}

	UTexture2D* LoadedTex = FImageUtils::ImportFileAsTexture2D(FullPath);
	if (!LoadedTex)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MoonPixelArt] Failed to import PNG: %s"), *FullPath);
		return nullptr;
	}

	// 核心像素风参数：纯近邻点采样（TF_Nearest），绝不模糊发糊！
	LoadedTex->Filter = TF_Nearest;
	LoadedTex->SRGB = true;
	LoadedTex->AddressX = TA_Clamp;
	LoadedTex->AddressY = TA_Clamp;
	LoadedTex->NeverStream = true;
	LoadedTex->UpdateResource();

	TextureCache.Add(PngFileName, LoadedTex);
	return LoadedTex;
}

void UMoonPixelArtSubsystem::BuildQuadGeometry(
	UProceduralMeshComponent* Comp,
	float WorldWidth,
	float WorldHeight,
	bool bBottomCenterPivot,
	bool bLayFlatOnGround)
{
	if (!Comp)
	{
		return;
	}

	const float HalfW = WorldWidth * 0.5f;
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> VertexColors;
	TArray<FProcMeshTangent> Tangents;

	if (bLayFlatOnGround)
	{
		// 贴在 XY 月面上（面向 +Z，相机在 +Y 看向 -Y，故 -Y 在屏幕上朝上对应 V=0，+Y 在屏幕上朝下对应 V=1）
		const float HalfH = WorldHeight * 0.5f;
		Vertices = {
			FVector(-HalfW,  HalfH, 0.0f), // 左下
			FVector( HalfW,  HalfH, 0.0f), // 右下
			FVector( HalfW, -HalfH, 0.0f), // 右上
			FVector(-HalfW, -HalfH, 0.0f)  // 左上
		};
		Triangles = { 0, 1, 2,  0, 2, 3 };
		Normals = { FVector::UpVector, FVector::UpVector, FVector::UpVector, FVector::UpVector };
		Tangents = {
			FProcMeshTangent(1, 0, 0), FProcMeshTangent(1, 0, 0),
			FProcMeshTangent(1, 0, 0), FProcMeshTangent(1, 0, 0)
		};
	}
	else
	{
		// 竖立在 XZ 平面（屏幕右=+X，屏幕上=+Z，正面向相机=+Y）
		const float MinZ = bBottomCenterPivot ? 0.0f : (-WorldHeight * 0.5f);
		const float MaxZ = bBottomCenterPivot ? WorldHeight : (WorldHeight * 0.5f);

		Vertices = {
			FVector(-HalfW, 0.0f, MinZ), // 0: 左下 (U=0, V=1)
			FVector( HalfW, 0.0f, MinZ), // 1: 右下 (U=1, V=1)
			FVector( HalfW, 0.0f, MaxZ), // 2: 右上 (U=1, V=0)
			FVector(-HalfW, 0.0f, MaxZ)  // 3: 左上 (U=0, V=0)
		};
		// 左手坐标系中 (V3-V0) x (V1-V0) = (+Z) x (+X) = +Y（法线直指正交镜头！）
		Triangles = { 0, 3, 1,  1, 3, 2 };
		const FVector FaceCam(0.0f, 1.0f, 0.0f);
		Normals = { FaceCam, FaceCam, FaceCam, FaceCam };
		Tangents = {
			FProcMeshTangent(1, 0, 0), FProcMeshTangent(1, 0, 0),
			FProcMeshTangent(1, 0, 0), FProcMeshTangent(1, 0, 0)
		};
	}

	UVs = {
		FVector2D(0.0f, 1.0f),
		FVector2D(1.0f, 1.0f),
		FVector2D(1.0f, 0.0f),
		FVector2D(0.0f, 0.0f)
	};

	// MaskedUnlitSpriteMaterial 会乘以顶点色，必须传纯白 FLinearColor::White 保持原画 100% 鲜明色彩！
	VertexColors = {
		FLinearColor::White,
		FLinearColor::White,
		FLinearColor::White,
		FLinearColor::White
	};

	Comp->ClearAllMeshSections();
	Comp->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, VertexColors, Tangents, false);
}

UProceduralMeshComponent* UMoonPixelArtSubsystem::CreatePixelSpriteQuad(
	AActor* Owner,
	USceneComponent* Parent,
	const FName& CompName,
	const FString& PngFileName,
	float TargetWorldWidth,
	float TargetWorldHeight,
	bool bBottomCenterPivot,
	bool bLayFlatOnGround,
	const FVector& RelLocation)
{
	if (!Owner || !Parent)
	{
		return nullptr;
	}

	UTexture2D* Tex = GetPixelTexture(PngFileName);
	UMaterialInterface* BaseMat = EnsureSpriteBaseMaterial();
	if (!Tex || !BaseMat)
	{
		return nullptr;
	}

	UProceduralMeshComponent* Comp = NewObject<UProceduralMeshComponent>(Owner, CompName);
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeLocation(RelLocation);
	Comp->SetCastShadow(false);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->bUseComplexAsSimpleCollision = false;
	Comp->RegisterComponent();

	UpdatePixelSpriteQuad(Comp, PngFileName, TargetWorldWidth, TargetWorldHeight, bBottomCenterPivot, bLayFlatOnGround);
	return Comp;
}

bool UMoonPixelArtSubsystem::UpdatePixelSpriteQuad(
	UProceduralMeshComponent* SpriteComp,
	const FString& PngFileName,
	float TargetWorldWidth,
	float TargetWorldHeight,
	bool bBottomCenterPivot,
	bool bLayFlatOnGround)
{
	if (!SpriteComp)
	{
		return false;
	}

	UTexture2D* Tex = GetPixelTexture(PngFileName);
	UMaterialInterface* BaseMat = EnsureSpriteBaseMaterial();
	if (!Tex || !BaseMat)
	{
		return false;
	}

	const float TexW = FMath::Max(1.0f, static_cast<float>(Tex->GetSizeX()));
	const float TexH = FMath::Max(1.0f, static_cast<float>(Tex->GetSizeY()));
	const float Aspect = TexW / TexH;

	float FinalW = TargetWorldWidth;
	float FinalH = TargetWorldHeight;
	if (FinalW > 0.0f && FinalH <= 0.0f)
	{
		FinalH = FinalW / Aspect;
	}
	else if (FinalH > 0.0f && FinalW <= 0.0f)
	{
		FinalW = FinalH * Aspect;
	}
	else if (FinalW <= 0.0f && FinalH <= 0.0f)
	{
		FinalW = TexW;
		FinalH = TexH;
	}

	BuildQuadGeometry(SpriteComp, FinalW, FinalH, bBottomCenterPivot, bLayFlatOnGround);

	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(SpriteComp->GetMaterial(0));
	if (!MID || MID->Parent != BaseMat)
	{
		MID = UMaterialInstanceDynamic::Create(BaseMat, SpriteComp);
		SpriteComp->SetMaterial(0, MID);
	}
	if (MID)
	{
		MID->SetTextureParameterValue(TEXT("SpriteTexture"), Tex);
	}
	return true;
}
