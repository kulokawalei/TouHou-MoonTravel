// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

#if WITH_EDITOR
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionSubtract.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionNormalize.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "AssetRegistry/AssetRegistryModule.h"
#endif

namespace
{
	const TCHAR* HD2DMaterialObjectPath = TEXT("/Game/Materials/M_PixelHD2DSprite.M_PixelHD2DSprite");
	const TCHAR* FlatNormalObjectPath   = TEXT("/Game/Materials/T_PixelFlatNormal.T_PixelFlatNormal");
}

void UMoonPixelArtSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureSpriteBaseMaterial();
}

void UMoonPixelArtSubsystem::Deinitialize()
{
	TextureCache.Empty();
	SpriteBaseMaterial = nullptr;
	DefaultFlatNormalTex = nullptr;
	DefaultBlackEmissiveTex = nullptr;
	Super::Deinitialize();
}

UMaterialInterface* UMoonPixelArtSubsystem::EnsureOrBuildHD2DMaterialAsset()
{
	if (UMaterialInterface* Existing = LoadObject<UMaterialInterface>(nullptr, HD2DMaterialObjectPath))
	{
		return Existing;
	}

#if WITH_EDITOR
	// 1. 构建并持久化 4x4 线性平面法线贴图 (/Game/Materials/T_PixelFlatNormal) 供材质默认槽位使用
	UTexture2D* FlatNormAsset = LoadObject<UTexture2D>(nullptr, FlatNormalObjectPath);
	if (!FlatNormAsset)
	{
		UPackage* TexPkg = CreatePackage(TEXT("/Game/Materials/T_PixelFlatNormal"));
		TexPkg->FullyLoad();

		FlatNormAsset = NewObject<UTexture2D>(TexPkg, TEXT("T_PixelFlatNormal"), RF_Public | RF_Standalone);
		uint8 FlatPixels[4 * 4 * 4];
		for (int32 i = 0; i < 16; ++i)
		{
			FlatPixels[i * 4 + 0] = 255; // B = Z (+1.0)
			FlatPixels[i * 4 + 1] = 128; // G = Y (0.0)
			FlatPixels[i * 4 + 2] = 128; // R = X (0.0)
			FlatPixels[i * 4 + 3] = 255; // A
		}

		FlatNormAsset->PreEditChange(nullptr);
		FlatNormAsset->SRGB = false;
		FlatNormAsset->Filter = TF_Nearest;
		FlatNormAsset->CompressionSettings = TC_VectorDisplacementmap;
		FlatNormAsset->MipGenSettings = TMGS_NoMipmaps;
		FlatNormAsset->Source.Init(4, 4, 1, 1, TSF_BGRA8, FlatPixels);
		FlatNormAsset->PostEditChange();

		FAssetRegistryModule::AssetCreated(FlatNormAsset);
		TexPkg->MarkPackageDirty();

		const FString TexFile = FPackageName::LongPackageNameToFilename(TEXT("/Game/Materials/T_PixelFlatNormal"), FPackageName::GetAssetPackageExtension());
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(TexFile), true);
		FSavePackageArgs TexSaveArgs;
		TexSaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		UPackage::SavePackage(TexPkg, FlatNormAsset, *TexFile, TexSaveArgs);
	}

	// 2. 构建并持久化 HD-2D 像素受光主材质 (/Game/Materials/M_PixelHD2DSprite)
	UPackage* MatPkg = CreatePackage(TEXT("/Game/Materials/M_PixelHD2DSprite"));
	MatPkg->FullyLoad();

	UMaterial* Mat = NewObject<UMaterial>(MatPkg, TEXT("M_PixelHD2DSprite"), RF_Public | RF_Standalone);
	Mat->BlendMode = BLEND_Masked;
	Mat->SetShadingModel(MSM_DefaultLit);
	Mat->TwoSided = true;
	Mat->OpacityMaskClipValue = 0.333f;
	Mat->bTangentSpaceNormal = true;

	auto AddExpr = [Mat](UMaterialExpression* E, int32 X, int32 Y)
	{
		E->MaterialExpressionEditorX = X;
		E->MaterialExpressionEditorY = Y;
		Mat->GetExpressionCollection().AddExpression(E);
	};

	UTexture2D* WhiteDef = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	UTexture2D* BlackDef = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/Black.Black"));

	// ---- BaseColor & OpacityMask: AlbedoTexture * VertexColor ----
	auto* AlbedoParam = NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
	AlbedoParam->ParameterName = TEXT("AlbedoTexture");
	AlbedoParam->SamplerType = SAMPLERTYPE_Color;
	if (WhiteDef) AlbedoParam->Texture = WhiteDef;
	AddExpr(AlbedoParam, -720, -280);

	auto* VertCol = NewObject<UMaterialExpressionVertexColor>(Mat);
	AddExpr(VertCol, -720, -60);

	auto* BaseMul = NewObject<UMaterialExpressionMultiply>(Mat);
	BaseMul->A.Connect(0, AlbedoParam);
	BaseMul->B.Connect(0, VertCol);
	AddExpr(BaseMul, -380, -220);

	// ---- Normal Map: Unpack (LinearRGB * 2 - 1), scale XY by NormalStrength, Normalize ----
	auto* NormalParam = NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
	NormalParam->ParameterName = TEXT("NormalTexture");
	NormalParam->SamplerType = SAMPLERTYPE_LinearColor;
	if (FlatNormAsset) NormalParam->Texture = FlatNormAsset;
	AddExpr(NormalParam, -960, 180);

	auto* NormMul2 = NewObject<UMaterialExpressionMultiply>(Mat);
	NormMul2->A.Connect(0, NormalParam);
	NormMul2->ConstB = 2.0f;
	AddExpr(NormMul2, -740, 180);

	auto* NormSub1 = NewObject<UMaterialExpressionSubtract>(Mat);
	NormSub1->A.Connect(0, NormMul2);
	NormSub1->ConstB = 1.0f;
	AddExpr(NormSub1, -580, 180);

	auto* MaskXY = NewObject<UMaterialExpressionComponentMask>(Mat);
	MaskXY->R = 1; MaskXY->G = 1; MaskXY->B = 0; MaskXY->A = 0;
	MaskXY->Input.Connect(0, NormSub1);
	AddExpr(MaskXY, -420, 140);

	auto* MaskZ = NewObject<UMaterialExpressionComponentMask>(Mat);
	MaskZ->R = 0; MaskZ->G = 0; MaskZ->B = 1; MaskZ->A = 0;
	MaskZ->Input.Connect(0, NormSub1);
	AddExpr(MaskZ, -420, 260);

	auto* NormStrengthParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
	NormStrengthParam->ParameterName = TEXT("NormalStrength");
	NormStrengthParam->DefaultValue = 1.05f;
	AddExpr(NormStrengthParam, -420, 40);

	auto* ScaleXY = NewObject<UMaterialExpressionMultiply>(Mat);
	ScaleXY->A.Connect(0, MaskXY);
	ScaleXY->B.Connect(0, NormStrengthParam);
	AddExpr(ScaleXY, -240, 120);

	auto* AppendXYZ = NewObject<UMaterialExpressionAppendVector>(Mat);
	AppendXYZ->A.Connect(0, ScaleXY);
	AppendXYZ->B.Connect(0, MaskZ);
	AddExpr(AppendXYZ, -120, 180);

	auto* NormNormalize = NewObject<UMaterialExpressionNormalize>(Mat);
	NormNormalize->VectorInput.Connect(0, AppendXYZ);
	AddExpr(NormNormalize, 20, 180);

	// ---- Emissive: EmissiveTexture * EmissiveStrength + Albedo * AmbientLift ----
	auto* EmissiveParam = NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
	EmissiveParam->ParameterName = TEXT("EmissiveTexture");
	EmissiveParam->SamplerType = SAMPLERTYPE_Color;
	if (BlackDef) EmissiveParam->Texture = BlackDef;
	AddExpr(EmissiveParam, -720, 460);

	auto* EmissiveStrengthParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
	EmissiveStrengthParam->ParameterName = TEXT("EmissiveStrength");
	EmissiveStrengthParam->DefaultValue = 2.2f;
	AddExpr(EmissiveStrengthParam, -720, 680);

	auto* EmissiveMul = NewObject<UMaterialExpressionMultiply>(Mat);
	EmissiveMul->A.Connect(0, EmissiveParam);
	EmissiveMul->B.Connect(0, EmissiveStrengthParam);
	AddExpr(EmissiveMul, -440, 520);

	auto* AmbientLiftParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
	AmbientLiftParam->ParameterName = TEXT("AmbientLift");
	AmbientLiftParam->DefaultValue = 0.12f;
	AddExpr(AmbientLiftParam, -720, 780);

	auto* AmbientMul = NewObject<UMaterialExpressionMultiply>(Mat);
	AmbientMul->A.Connect(0, BaseMul);
	AmbientMul->B.Connect(0, AmbientLiftParam);
	AddExpr(AmbientMul, -440, 700);

	auto* EmissiveAdd = NewObject<UMaterialExpressionAdd>(Mat);
	EmissiveAdd->A.Connect(0, EmissiveMul);
	EmissiveAdd->B.Connect(0, AmbientMul);
	AddExpr(EmissiveAdd, -220, 560);

	// ---- Matte Pixel PBR Params (Roughness / Specular / Metallic) ----
	auto* RoughnessParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
	RoughnessParam->ParameterName = TEXT("Roughness");
	RoughnessParam->DefaultValue = 0.78f;
	AddExpr(RoughnessParam, -240, -100);

	auto* SpecularParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
	SpecularParam->ParameterName = TEXT("Specular");
	SpecularParam->DefaultValue = 0.24f;
	AddExpr(SpecularParam, -240, -20);

	auto* MetallicParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
	MetallicParam->ParameterName = TEXT("Metallic");
	MetallicParam->DefaultValue = 0.05f;
	AddExpr(MetallicParam, -240, -180);

	// Connect outputs to UE 5.9 MaterialEditorOnlyData
	UMaterialEditorOnlyData* EditorData = Mat->GetEditorOnlyData();
	EditorData->BaseColor.Connect(0, BaseMul);
	EditorData->OpacityMask.Connect(4, AlbedoParam); // Output 4 = Alpha!
	EditorData->Normal.Connect(0, NormNormalize);
	EditorData->EmissiveColor.Connect(0, EmissiveAdd);
	EditorData->Roughness.Connect(0, RoughnessParam);
	EditorData->Specular.Connect(0, SpecularParam);
	EditorData->Metallic.Connect(0, MetallicParam);

	Mat->PreEditChange(nullptr);
	Mat->PostEditChange();

	FAssetRegistryModule::AssetCreated(Mat);
	MatPkg->MarkPackageDirty();

	const FString MatFile = FPackageName::LongPackageNameToFilename(TEXT("/Game/Materials/M_PixelHD2DSprite"), FPackageName::GetAssetPackageExtension());
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(MatFile), true);
	FSavePackageArgs MatSaveArgs;
	MatSaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	UPackage::SavePackage(MatPkg, Mat, *MatFile, MatSaveArgs);

	UE_LOG(LogTemp, Display, TEXT("[MoonPixelArt] Built and saved HD-2D pixel sprite material: %s"), *MatFile);
	return Mat;
#else
	return nullptr;
#endif
}

UMaterialInterface* UMoonPixelArtSubsystem::EnsureSpriteBaseMaterial()
{
	if (SpriteBaseMaterial)
	{
		return SpriteBaseMaterial;
	}

	SpriteBaseMaterial = EnsureOrBuildHD2DMaterialAsset();
	if (SpriteBaseMaterial)
	{
		bUsingCustomHD2DMaterial = true;
		return SpriteBaseMaterial;
	}

	// 兜底：若定制材质未就绪，自动降级至 Paper2D 受光材质 / 无光照材质
	bUsingCustomHD2DMaterial = false;
	SpriteBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Paper2D/MaskedLitSpriteMaterial.MaskedLitSpriteMaterial"));
	if (!SpriteBaseMaterial)
	{
		SpriteBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Paper2D/MaskedUnlitSpriteMaterial.MaskedUnlitSpriteMaterial"));
	}
	return SpriteBaseMaterial;
}

UTexture2D* UMoonPixelArtSubsystem::EnsureDefaultFlatNormal()
{
	if (DefaultFlatNormalTex) return DefaultFlatNormalTex;
	DefaultFlatNormalTex = LoadObject<UTexture2D>(nullptr, FlatNormalObjectPath);
	if (!DefaultFlatNormalTex)
	{
		DefaultFlatNormalTex = UTexture2D::CreateTransient(2, 2, PF_B8G8R8A8);
		if (DefaultFlatNormalTex)
		{
			DefaultFlatNormalTex->SRGB = false;
			DefaultFlatNormalTex->Filter = TF_Nearest;
			void* MipData = DefaultFlatNormalTex->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
			uint8* Bytes = static_cast<uint8*>(MipData);
			for (int32 i = 0; i < 4; ++i)
			{
				Bytes[i * 4 + 0] = 255; Bytes[i * 4 + 1] = 128; Bytes[i * 4 + 2] = 128; Bytes[i * 4 + 3] = 255;
			}
			DefaultFlatNormalTex->GetPlatformData()->Mips[0].BulkData.Unlock();
			DefaultFlatNormalTex->UpdateResource();
		}
	}
	return DefaultFlatNormalTex;
}

UTexture2D* UMoonPixelArtSubsystem::EnsureDefaultBlackEmissive()
{
	if (DefaultBlackEmissiveTex) return DefaultBlackEmissiveTex;
	DefaultBlackEmissiveTex = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/Black.Black"));
	return DefaultBlackEmissiveTex;
}

UTexture2D* UMoonPixelArtSubsystem::GetPixelTexture(const FString& PngFileName, bool bIsLinearData)
{
	if (PngFileName.IsEmpty())
	{
		return nullptr;
	}

	const FString CacheKey = bIsLinearData ? (PngFileName + TEXT("|LIN")) : PngFileName;
	if (TObjectPtr<UTexture2D>* Found = TextureCache.Find(CacheKey))
	{
		if (IsValid(Found->Get()))
		{
			return Found->Get();
		}
	}

	const FString FullPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("PixelArt"), PngFileName);
	if (!FPlatformFileManager::Get().GetPlatformFile().FileExists(*FullPath))
	{
		return nullptr;
	}

	UTexture2D* LoadedTex = FImageUtils::ImportFileAsTexture2D(FullPath);
	if (!LoadedTex)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MoonPixelArt] Failed to import PNG: %s"), *FullPath);
		return nullptr;
	}

	// 核心像素风参数：纯近邻点采样（TF_Nearest），法线关闭 sRGB 保持线性几何精确！
	LoadedTex->Filter = TF_Nearest;
	LoadedTex->SRGB = !bIsLinearData;
	LoadedTex->AddressX = TA_Clamp;
	LoadedTex->AddressY = TA_Clamp;
	LoadedTex->NeverStream = true;
	LoadedTex->UpdateResource();

	TextureCache.Add(CacheKey, LoadedTex);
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
		// 贴在 XY 月面上（Tangent=+X, Bitangent=+Y, Normal=+Z）
		const float HalfH = WorldHeight * 0.5f;
		Vertices = {
			FVector(-HalfW,  HalfH, 0.0f),
			FVector( HalfW,  HalfH, 0.0f),
			FVector( HalfW, -HalfH, 0.0f),
			FVector(-HalfW, -HalfH, 0.0f)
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
		// 竖立在 XZ 平面（Tangent=+X, Bitangent=-Z, Normal=+Y 指向相机，左手坐标系完全自洽！）
		const float MinZ = bBottomCenterPivot ? 0.0f : (-WorldHeight * 0.5f);
		const float MaxZ = bBottomCenterPivot ? WorldHeight : (WorldHeight * 0.5f);

		Vertices = {
			FVector(-HalfW, 0.0f, MinZ),
			FVector( HalfW, 0.0f, MinZ),
			FVector( HalfW, 0.0f, MaxZ),
			FVector(-HalfW, 0.0f, MaxZ)
		};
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

	VertexColors = {
		FLinearColor::White,
		FLinearColor::White,
		FLinearColor::White,
		FLinearColor::White
	};

	Comp->ClearAllMeshSections();
	Comp->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, VertexColors, Tangents, false);
}

void UMoonPixelArtSubsystem::ApplyHD2DMaterialParameters(UProceduralMeshComponent* Comp, const FString& PngFileName, UTexture2D* AlbedoTex)
{
	UMaterialInterface* BaseMat = EnsureSpriteBaseMaterial();
	if (!Comp || !BaseMat || !AlbedoTex)
	{
		return;
	}

	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(0));
	if (!MID || MID->Parent != BaseMat)
	{
		MID = UMaterialInstanceDynamic::Create(BaseMat, Comp);
		Comp->SetMaterial(0, MID);
	}
	if (!MID)
	{
		return;
	}

	if (!bUsingCustomHD2DMaterial)
	{
		MID->SetTextureParameterValue(TEXT("SpriteTexture"), AlbedoTex);
		return;
	}

	const FString BaseName = FPaths::GetBaseFilename(PngFileName);
	UTexture2D* NormalTex   = GetPixelTexture(BaseName + TEXT("_n.png"), true);
	UTexture2D* EmissiveTex = GetPixelTexture(BaseName + TEXT("_e.png"), false);

	MID->SetTextureParameterValue(TEXT("AlbedoTexture"), AlbedoTex);
	MID->SetTextureParameterValue(TEXT("NormalTexture"), NormalTex ? NormalTex : EnsureDefaultFlatNormal());
	MID->SetTextureParameterValue(TEXT("EmissiveTexture"), EmissiveTex ? EmissiveTex : EnsureDefaultBlackEmissive());

	// 按精灵类型精细调校 HD-2D 物理受光与自发光参数，杜绝塑料反光与死黑剪影！
	float NormalStrength = 1.05f;
	float EmissiveStrength = 2.4f;
	float AmbientLift = 0.12f;
	float Roughness = 0.78f;
	float Specular = 0.24f;
	float Metallic = 0.05f;

	if (BaseName == TEXT("blue_earth"))
	{
		NormalStrength = 1.0f;
		EmissiveStrength = 1.25f;
		AmbientLift = 0.14f;
		Roughness = 0.85f;
		Specular = 0.18f;
	}
	else if (BaseName.StartsWith(TEXT("landship_")))
	{
		NormalStrength = 1.18f;
		EmissiveStrength = 2.65f;
		AmbientLift = 0.13f;
		Roughness = 0.66f;
		Specular = 0.34f;
		Metallic = 0.16f;
	}
	else if (BaseName.StartsWith(TEXT("rabbit_")) || BaseName == TEXT("player_astronaut"))
	{
		NormalStrength = 1.05f;
		EmissiveStrength = 1.5f;
		AmbientLift = 0.18f; // 角色暗部略柔和，极寒月夜下仍清晰可爱！
		Roughness = 0.86f;
		Specular = 0.16f;
		Metallic = 0.02f;
	}
	else if (BaseName == TEXT("home_dome") || BaseName == TEXT("dango_stall") || BaseName == TEXT("secret_sealing_club") || BaseName == TEXT("camp_tent"))
	{
		NormalStrength = 1.12f;
		EmissiveStrength = 2.85f;
		AmbientLift = 0.13f;
		Roughness = 0.76f;
	}
	else if (BaseName == TEXT("moon_crater"))
	{
		NormalStrength = 1.35f;
		EmissiveStrength = 0.0f;
		AmbientLift = 0.05f;
		Roughness = 0.94f;
		Specular = 0.10f;
	}
	else if (BaseName == TEXT("yukari_gap"))
	{
		NormalStrength = 0.6f;
		EmissiveStrength = 3.2f;
		AmbientLift = 0.25f;
	}

	MID->SetScalarParameterValue(TEXT("NormalStrength"), NormalStrength);
	MID->SetScalarParameterValue(TEXT("EmissiveStrength"), EmissiveStrength);
	MID->SetScalarParameterValue(TEXT("AmbientLift"), AmbientLift);
	MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
	MID->SetScalarParameterValue(TEXT("Specular"), Specular);
	MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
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

	UTexture2D* Tex = GetPixelTexture(PngFileName, false);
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

	UTexture2D* Tex = GetPixelTexture(PngFileName, false);
	if (!Tex)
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
	ApplyHD2DMaterialParameters(SpriteComp, PngFileName, Tex);
	return true;
}

int32 UBuildHD2DAssetsCommandlet::Main(const FString& Params)
{
	UMaterialInterface* Mat = UMoonPixelArtSubsystem::EnsureOrBuildHD2DMaterialAsset();
	if (Mat)
	{
		UE_LOG(LogTemp, Display, TEXT("[BuildHD2DAssets] SUCCESS: %s"), *Mat->GetPathName());
		return 0;
	}
	UE_LOG(LogTemp, Error, TEXT("[BuildHD2DAssets] FAILED to create HD-2D material!"));
	return 1;
}
