#include "Gameplay/ChamberTabletopActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AChamberTabletopActor::AChamberTabletopActor()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (CubeFinder.Succeeded())     { CubeMesh = CubeFinder.Object; }
	if (CylFinder.Succeeded())      { CylinderMesh = CylFinder.Object; }
	if (SphereFinder.Succeeded())   { SphereMesh = SphereFinder.Object; }
	if (MatFinder.Succeeded())      { BaseColorMaterial = MatFinder.Object; }

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	TableCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TableCamera"));
	TableCamera->SetupAttachment(RootScene);
	TableCamera->SetRelativeLocation(BaseCameraLoc);
	TableCamera->SetRelativeRotation(BaseCameraRot);
	TableCamera->FieldOfView = 52.0f;

	// Atmospheric Victorian-noir lighting
	OverheadSpot = CreateDefaultSubobject<USpotLightComponent>(TEXT("OverheadSpot"));
	OverheadSpot->SetupAttachment(RootScene);
	OverheadSpot->SetRelativeLocation(FVector(0.0f, 0.0f, 240.0f));
	OverheadSpot->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	OverheadSpot->SetIntensity(16000.0f);
	OverheadSpot->SetLightColor(FLinearColor(1.0f, 0.84f, 0.58f));
	OverheadSpot->SetInnerConeAngle(26.0f);
	OverheadSpot->SetOuterConeAngle(52.0f);
	OverheadSpot->SetAttenuationRadius(650.0f);

	RimLightLeft = CreateDefaultSubobject<UPointLightComponent>(TEXT("RimLightLeft"));
	RimLightLeft->SetupAttachment(RootScene);
	RimLightLeft->SetRelativeLocation(FVector(40.0f, -150.0f, 85.0f));
	RimLightLeft->SetIntensity(5500.0f);
	RimLightLeft->SetAttenuationRadius(450.0f);

	RimLightRight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RimLightRight"));
	RimLightRight->SetupAttachment(RootScene);
	RimLightRight->SetRelativeLocation(FVector(40.0f, 150.0f, 85.0f));
	RimLightRight->SetIntensity(5500.0f);
	RimLightRight->SetAttenuationRadius(450.0f);

	// Obsidian table + crimson velvet baize + gilded brass rails
	const FLinearColor Obsidian(0.03f, 0.03f, 0.04f, 1.0f);
	const FLinearColor Velvet(0.16f, 0.025f, 0.035f, 1.0f);
	const FLinearColor Brass(0.68f, 0.50f, 0.19f, 1.0f);
	const FLinearColor Gunmetal(0.11f, 0.12f, 0.14f, 1.0f);
	const FLinearColor Walnut(0.18f, 0.09f, 0.04f, 1.0f);

	SpawnPart(TEXT("TableBase"), CubeMesh, RootScene, FVector(0.0f, 0.0f, -12.0f), FRotator::ZeroRotator, FVector(3.2f, 4.4f, 0.24f), Obsidian);
	SpawnPart(TEXT("VelvetMat"), CubeMesh, RootScene, FVector(0.0f, 0.0f, 0.6f), FRotator::ZeroRotator, FVector(2.5f, 3.6f, 0.02f), Velvet);
	SpawnPart(TEXT("RailFront"), CubeMesh, RootScene, FVector(-130.0f, 0.0f, 2.5f), FRotator::ZeroRotator, FVector(0.08f, 3.7f, 0.06f), Brass);
	SpawnPart(TEXT("RailBack"),  CubeMesh, RootScene, FVector(130.0f, 0.0f, 2.5f), FRotator::ZeroRotator, FVector(0.08f, 3.7f, 0.06f), Brass);
	SpawnPart(TEXT("RailLeft"),  CubeMesh, RootScene, FVector(0.0f, -184.0f, 2.5f), FRotator::ZeroRotator, FVector(2.68f, 0.08f, 0.06f), Brass);
	SpawnPart(TEXT("RailRight"), CubeMesh, RootScene, FVector(0.0f, 184.0f, 2.5f), FRotator::ZeroRotator, FVector(2.68f, 0.08f, 0.06f), Brass);

	// Centerpiece brass coaster medallion
	SpawnPart(TEXT("CenterCoaster"), CylinderMesh, RootScene, FVector(0.0f, 0.0f, 1.8f), FRotator::ZeroRotator, FVector(0.95f, 0.95f, 0.02f), Brass);

	// Revolver Assembly (+X points toward Dealer)
	RevolverPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RevolverPivot"));
	RevolverPivot->SetupAttachment(RootScene);
	RevolverPivot->SetRelativeLocation(BaseRevolverLoc);

	// Frame, Barrel, Sight, Grip
	SpawnPart(TEXT("RevFrame"),  CubeMesh, RevolverPivot, FVector(0.0f, 0.0f, -4.0f), FRotator::ZeroRotator, FVector(0.38f, 0.14f, 0.16f), Gunmetal);
	SpawnPart(TEXT("RevTopStrap"), CubeMesh, RevolverPivot, FVector(2.0f, 0.0f, 13.5f), FRotator::ZeroRotator, FVector(0.36f, 0.10f, 0.04f), Brass);
	SpawnPart(TEXT("RevBarrel"), CylinderMesh, RevolverPivot, FVector(34.0f, 0.0f, 7.5f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.09f, 0.09f, 0.42f), Gunmetal);
	SpawnPart(TEXT("RevBarrelBand"), CylinderMesh, RevolverPivot, FVector(52.0f, 0.0f, 7.5f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.11f, 0.11f, 0.05f), Brass);
	SpawnPart(TEXT("RevGrip"),   CubeMesh, RevolverPivot, FVector(-22.0f, 0.0f, -12.0f), FRotator(-28.0f, 0.0f, 0.0f), FVector(0.16f, 0.11f, 0.28f), Walnut);
	SpawnPart(TEXT("RevHammer"), CubeMesh, RevolverPivot, FVector(-16.0f, 0.0f, 9.0f), FRotator(30.0f, 0.0f, 0.0f), FVector(0.07f, 0.05f, 0.11f), Brass);

	// Rotating 6-Chamber Cylinder
	CylinderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("CylinderPivot"));
	CylinderPivot->SetupAttachment(RevolverPivot);
	CylinderPivot->SetRelativeLocation(FVector(2.0f, 0.0f, 5.5f));

	SpawnPart(TEXT("CylinderBody"), CylinderMesh, CylinderPivot, FVector::ZeroVector, FRotator(90.0f, 0.0f, 0.0f), FVector(0.21f, 0.21f, 0.24f), Brass);

	const float OrbitRadius = 6.2f;
	for (int32 i = 0; i < 6; ++i)
	{
		const float AngleRad = FMath::DegreesToRadians(i * 60.0f);
		const FVector ShellLoc(0.0f, FMath::Sin(AngleRad) * OrbitRadius, FMath::Cos(AngleRad) * OrbitRadius);
		const FString PartName = FString::Printf(TEXT("ChamberShell_%d"), i);
		UStaticMeshComponent* ShellComp = SpawnPart(*PartName, CylinderMesh, CylinderPivot,
			ShellLoc, FRotator(90.0f, 0.0f, 0.0f), FVector(0.055f, 0.055f, 0.255f), FLinearColor(0.85f, 0.65f, 0.22f, 1.0f));
		ChamberShellMeshes.Add(ShellComp);
	}

	// Ejected Shell (hidden until triggered)
	EjectedShellMesh = SpawnPart(TEXT("EjectedShell"), CylinderMesh, RootScene,
		FVector(0.0f, 0.0f, -50.0f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.16f), FLinearColor(0.82f, 0.15f, 0.18f, 1.0f), &EjectedShellMid);
	if (EjectedShellMesh)
	{
		EjectedShellMesh->SetVisibility(false);
	}

	// 3D HP Pips (Player near edge -X, Dealer far edge +X)
	for (int32 i = 0; i < 6; ++i)
	{
		const float YPos = (i - 2.5f) * 24.0f;
		UMaterialInstanceDynamic* Mid = nullptr;
		const FString Name = FString::Printf(TEXT("PlayerPip_%d"), i);
		UStaticMeshComponent* Comp = SpawnPart(*Name, SphereMesh, RootScene,
			FVector(-82.0f, YPos, 7.5f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.09f), FLinearColor(0.15f, 0.85f, 0.50f, 1.0f), &Mid);
		PlayerPipMeshes.Add(Comp);
		PlayerPipMaterials.Add(Mid);
	}

	for (int32 i = 0; i < 8; ++i)
	{
		const float YPos = (i - 3.5f) * 22.0f;
		UMaterialInstanceDynamic* Mid = nullptr;
		const FString Name = FString::Printf(TEXT("DealerPip_%d"), i);
		UStaticMeshComponent* Comp = SpawnPart(*Name, SphereMesh, RootScene,
			FVector(82.0f, YPos, 7.5f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.09f), FLinearColor(0.88f, 0.18f, 0.22f, 1.0f), &Mid);
		DealerPipMeshes.Add(Comp);
		DealerPipMaterials.Add(Mid);
	}
}

UStaticMeshComponent* AChamberTabletopActor::SpawnPart(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent,
	const FVector& RelLoc, const FRotator& RelRot, const FVector& RelScale, const FLinearColor& Color,
	UMaterialInstanceDynamic** OutMid)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetRelativeScale3D(RelScale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (Mesh)
	{
		Comp->SetStaticMesh(Mesh);
	}
	if (BaseColorMaterial)
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseColorMaterial, this);
		if (Mid)
		{
			Mid->SetVectorParameterValue(FName(TEXT("Color")), Color);
			Comp->SetMaterial(0, Mid);
			if (OutMid)
			{
				*OutMid = Mid;
			}
		}
	}
	return Comp;
}

void AChamberTabletopActor::BeginPlay()
{
	Super::BeginPlay();
}

void AChamberTabletopActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Smoothly rotate revolver toward target + recoil spring
	CurrentAimYaw = FMath::FInterpTo(CurrentAimYaw, TargetAimYaw, DeltaTime, 7.5f);
	CurrentCylinderRoll = FMath::FInterpTo(CurrentCylinderRoll, TargetCylinderRoll, DeltaTime, 9.0f);
	RecoilAlpha = FMath::FInterpTo(RecoilAlpha, 0.0f, DeltaTime, 11.0f);
	CameraShakeAlpha = FMath::FInterpTo(CameraShakeAlpha, 0.0f, DeltaTime, 9.5f);

	if (RevolverPivot)
	{
		const float HoverZ = FMath::Sin(GetWorld()->GetTimeSeconds() * 2.2f) * 0.85f;
		const float RecoilPitch = RecoilAlpha * 24.0f;
		const FVector AimDir = FRotator(0.0f, CurrentAimYaw, 0.0f).Vector();
		RevolverPivot->SetRelativeLocation(BaseRevolverLoc + FVector(0.0f, 0.0f, HoverZ) - AimDir * (RecoilAlpha * 14.0f));
		RevolverPivot->SetRelativeRotation(FRotator(RecoilPitch, CurrentAimYaw, 0.0f));
	}

	if (CylinderPivot)
	{
		CylinderPivot->SetRelativeRotation(FRotator(0.0f, 0.0f, CurrentCylinderRoll));
	}

	// Dynamic mood lighting
	CurrentRimColor = FMath::CInterpTo(CurrentRimColor, TargetRimColor, DeltaTime, 3.5f);
	if (RimLightLeft)  { RimLightLeft->SetLightColor(CurrentRimColor); }
	if (RimLightRight) { RimLightRight->SetLightColor(CurrentRimColor); }

	// Camera recoil shake
	if (TableCamera)
	{
		const FVector ShakeOffset = (CameraShakeAlpha > 0.01f)
			? FVector(
				FMath::FRandRange(-1.0f, 1.0f) * CameraShakeAlpha * 5.0f,
				FMath::FRandRange(-1.0f, 1.0f) * CameraShakeAlpha * 5.0f,
				FMath::FRandRange(-1.0f, 1.0f) * CameraShakeAlpha * 4.0f)
			: FVector::ZeroVector;
		TableCamera->SetRelativeLocation(BaseCameraLoc + ShakeOffset);
		TableCamera->SetRelativeRotation(BaseCameraRot);
	}

	// Ejected shell ballistic arc
	if (bEjectAnimActive && EjectedShellMesh)
	{
		EjectAnimTime += DeltaTime;
		const FVector Pos = EjectStartLoc + EjectVelocity * EjectAnimTime + FVector(0.0f, 0.0f, -490.0f * EjectAnimTime * EjectAnimTime);
		if (Pos.Z <= 4.0f)
		{
			EjectedShellMesh->SetRelativeLocation(FVector(Pos.X, Pos.Y, 4.0f));
			bEjectAnimActive = false;
		}
		else
		{
			EjectedShellMesh->SetRelativeLocation(Pos);
			EjectedShellMesh->AddRelativeRotation(FRotator(540.0f * DeltaTime, 320.0f * DeltaTime, 410.0f * DeltaTime));
		}
	}
}

void AChamberTabletopActor::SetAimPose(ERevolverAimPose NewPose)
{
	switch (NewPose)
	{
	case ERevolverAimPose::Neutral:     TargetAimYaw = -25.0f; break;
	case ERevolverAimPose::AimAtDealer: TargetAimYaw = 0.0f;   break;
	case ERevolverAimPose::AimAtPlayer: TargetAimYaw = 180.0f; break;
	}
}

void AChamberTabletopActor::TriggerCylinderSpin(float ExtraDegrees)
{
	TargetCylinderRoll += ExtraDegrees;
}

void AChamberTabletopActor::AdvanceChamberStep()
{
	TargetCylinderRoll += 60.0f;
}

void AChamberTabletopActor::TriggerGunshotRecoil(bool bWasLive)
{
	RecoilAlpha = bWasLive ? 1.0f : 0.22f;
	CameraShakeAlpha = bWasLive ? 1.0f : 0.12f;
	AdvanceChamberStep();
}

void AChamberTabletopActor::TriggerShellEject(bool bWasLive)
{
	if (!EjectedShellMesh)
	{
		return;
	}
	if (EjectedShellMid)
	{
		const FLinearColor ShellCol = bWasLive
			? FLinearColor(0.84f, 0.12f, 0.16f, 1.0f)
			: FLinearColor(0.55f, 0.62f, 0.72f, 1.0f);
		EjectedShellMid->SetVectorParameterValue(FName(TEXT("Color")), ShellCol);
	}
	EjectStartLoc = BaseRevolverLoc + FVector(0.0f, 12.0f, 10.0f);
	EjectVelocity = FVector(FMath::FRandRange(-35.0f, 35.0f), FMath::FRandRange(95.0f, 145.0f), 140.0f);
	EjectAnimTime = 0.0f;
	bEjectAnimActive = true;
	EjectedShellMesh->SetRelativeLocation(EjectStartLoc);
	EjectedShellMesh->SetVisibility(true);
	AdvanceChamberStep();
}

void AChamberTabletopActor::UpdateTableState(int32 PlayerHP, int32 PlayerMaxHP, int32 DealerHP, int32 DealerMaxHP,
	float LiveProbability, bool bAnyOvercharge, int32 RemainingShells)
{
	for (int32 i = 0; i < ChamberShellMeshes.Num(); ++i)
	{
		if (ChamberShellMeshes[i])
		{
			ChamberShellMeshes[i]->SetVisibility(i < RemainingShells);
		}
	}

	const FLinearColor LivePip(0.18f, 0.85f, 0.52f, 1.0f);
	const FLinearColor BossPip(0.90f, 0.18f, 0.24f, 1.0f);
	const FLinearColor DeadPip(0.08f, 0.08f, 0.10f, 1.0f);

	for (int32 i = 0; i < PlayerPipMeshes.Num(); ++i)
	{
		if (PlayerPipMeshes[i])
		{
			PlayerPipMeshes[i]->SetVisibility(i < PlayerMaxHP);
		}
		if (PlayerPipMaterials[i])
		{
			PlayerPipMaterials[i]->SetVectorParameterValue(FName(TEXT("Color")), i < PlayerHP ? LivePip : DeadPip);
		}
	}

	for (int32 i = 0; i < DealerPipMeshes.Num(); ++i)
	{
		if (DealerPipMeshes[i])
		{
			DealerPipMeshes[i]->SetVisibility(i < DealerMaxHP);
		}
		if (DealerPipMaterials[i])
		{
			DealerPipMaterials[i]->SetVectorParameterValue(FName(TEXT("Color")), i < DealerHP ? BossPip : DeadPip);
		}
	}

	const FLinearColor WarmAmber(0.95f, 0.68f, 0.28f, 1.0f);
	const FLinearColor TensionCrimson(0.95f, 0.12f, 0.16f, 1.0f);
	const float Blend = bAnyOvercharge ? 1.0f : FMath::Clamp((LiveProbability - 0.35f) / 0.50f, 0.0f, 1.0f);
	TargetRimColor = FMath::Lerp(WarmAmber, TensionCrimson, Blend);
}