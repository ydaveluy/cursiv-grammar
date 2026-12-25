// Spawns pickups around an arena, tracks who collected them and keeps a score.
// Written for the Hazelight flavour of AngelScript.

enum EPickupKind
{
	Health,
	Ammo,
	Shield,
	Coin = 10
}

USTRUCT()
struct FPickupSettings
{
	UPROPERTY()
	EPickupKind Kind = EPickupKind::Coin;

	UPROPERTY(ClampMin = "0.0", ClampMax = "60.0")
	float RespawnSeconds = 8.0;

	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	FString DisplayName = "Coin";
}

struct FScoreLine
{
	FString PlayerName;
	int Score = 0;
	int Collected = 0;
}

delegate void FOnPickupCollected(AArenaPickup Pickup, AActor Collector);
event void FOnScoreChanged(FString PlayerName, int NewScore);

class AArenaPickup : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Collision;
	default Collision.SphereRadius = 64.0;

	UPROPERTY(DefaultComponent, Attach = Collision)
	UStaticMeshComponent Mesh;
	default Mesh.RelativeLocation = FVector(0.0, 0.0, -32.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FPickupSettings Settings;

	UPROPERTY()
	FOnPickupCollected OnCollected;

	private bool bAvailable = true;
	private float HiddenFor = 0.0;
	private float SpinSpeed = 90.0;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Collision.OnComponentBeginOverlap.AddUFunction(this, n"OnOverlap");
		SetAvailable(true);
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		if (bAvailable)
		{
			Mesh.AddLocalRotation(FRotator(0.0, SpinSpeed * DeltaSeconds, 0.0));
			return;
		}

		HiddenFor += DeltaSeconds;
		if (HiddenFor >= Settings.RespawnSeconds && Settings.RespawnSeconds > 0.0)
			SetAvailable(true);
	}

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent Component, AActor Other, UPrimitiveComponent OtherComponent, int BodyIndex, bool bFromSweep, const FHitResult&in Hit)
	{
		if (!bAvailable || Other == nullptr)
			return;

		ACharacter Character = Cast<ACharacter>(Other);
		if (Character == nullptr)
			return;

		SetAvailable(false);
		OnCollected.ExecuteIfBound(this, Character);
	}

	void SetAvailable(bool bNewAvailable)
	{
		bAvailable = bNewAvailable;
		HiddenFor = 0.0;
		SetActorHiddenInGame(!bNewAvailable);
		SetActorEnableCollision(bNewAvailable);
	}

	bool IsAvailable() const
	{
		return bAvailable;
	}
}

class AArenaPickupSpawner : AActor
{
	UPROPERTY(EditAnywhere, Category = "Spawning")
	TSubclassOf<AArenaPickup> PickupClass;

	UPROPERTY(EditAnywhere, Category = "Spawning")
	TArray<FPickupSettings> Waves;

	UPROPERTY(EditAnywhere, Category = "Spawning", ClampMin = "1", ClampMax = "32")
	int PickupsPerWave = 8;

	UPROPERTY(EditAnywhere, Category = "Spawning")
	float ArenaRadius = 1200.0;

	UPROPERTY()
	FOnScoreChanged OnScoreChanged;

	private TArray<AArenaPickup> Spawned;
	private TMap<FString, int> Scores;
	private TMap<FString, int> Counts;
	private int WaveIndex = 0;
	private int Remaining = 0;

	UFUNCTION(BlueprintOverride)
	void ConstructionScript()
	{
		PickupsPerWave = Math::Clamp(PickupsPerWave, 1, 32);
	}

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Waves.Num() == 0)
		{
			FPickupSettings Fallback;
			Fallback.DisplayName = "Fallback coin";
			Waves.Add(Fallback);
		}
		SpawnWave();
	}

	UFUNCTION(BlueprintCallable)
	void SpawnWave()
	{
		ClearWave();
		const FPickupSettings Settings = Waves[WaveIndex % Waves.Num()];
		const float Step = 360.0 / float(PickupsPerWave);

		for (int Index = 0; Index < PickupsPerWave; ++Index)
		{
			float Angle = Math::DegreesToRadians(Step * Index);
			float Radius = ArenaRadius * (Index % 2 == 0 ? 1.0 : 0.6);
			FVector Offset(Math::Cos(Angle) * Radius, Math::Sin(Angle) * Radius, 50.0);

			AArenaPickup Pickup = Cast<AArenaPickup>(SpawnActor(PickupClass, ActorLocation + Offset));
			if (Pickup == nullptr)
				continue;

			Pickup.Settings = Settings;
			Pickup.OnCollected.BindUFunction(this, n"HandleCollected");
			Spawned.Add(Pickup);
		}

		Remaining = Spawned.Num();
		Print(f"Wave {WaveIndex + 1}: {Remaining} x {Settings.DisplayName}", 3.0);
	}

	UFUNCTION()
	private void HandleCollected(AArenaPickup Pickup, AActor Collector)
	{
		FString Name = Collector.GetName().ToString();
		int Points = ScoreFor(Pickup.Settings.Kind, Pickup.Settings.Value);

		int Total = Points;
		if (Scores.Find(Name, Total))
			Total += Points;
		Scores.Add(Name, Total);

		int Count = 0;
		Counts.Find(Name, Count);
		Counts.Add(Name, Count + 1);

		OnScoreChanged.Broadcast(Name, Total);

		Remaining -= 1;
		if (Remaining <= 0)
		{
			WaveIndex++;
			System::SetTimer(this, n"SpawnWave", 2.0, false);
		}
	}

	int ScoreFor(EPickupKind Kind, int Value) const
	{
		switch (Kind)
		{
			case EPickupKind::Health:
				return 5 * Value;
			case EPickupKind::Ammo:
				return 2 * Value;
			case EPickupKind::Shield:
				return 8 * Value;
			case EPickupKind::Coin:
				return Value;
		}
		return 0;
	}

	UFUNCTION(BlueprintPure)
	TArray<FScoreLine> GetScoreboard() const
	{
		TArray<FScoreLine> Lines;
		for (auto Entry : Scores)
		{
			FScoreLine Line;
			Line.PlayerName = Entry.Key;
			Line.Score = Entry.Value;
			Counts.Find(Entry.Key, Line.Collected);
			Lines.Add(Line);
		}

		// Highest score first; a simple insertion sort is enough here.
		for (int i = 1; i < Lines.Num(); i++)
		{
			int j = i;
			while (j > 0 && Lines[j].Score > Lines[j - 1].Score)
			{
				Lines.Swap(j, j - 1);
				j--;
			}
		}
		return Lines;
	}

	void ClearWave()
	{
		for (AArenaPickup Pickup : Spawned)
		{
			if (IsValid(Pickup))
				Pickup.DestroyActor();
		}
		Spawned.Empty();
		Remaining = 0;
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		ClearWave();
		Scores.Reset();
		Counts.Reset();
	}
}

namespace ArenaDebug
{
	const int MaxLines = 5;

	void PrintScoreboard(AArenaPickupSpawner Spawner)
	{
		TArray<FScoreLine> Lines = Spawner.GetScoreboard();
		int Shown = Math::Min(Lines.Num(), MaxLines);
		for (int i = 0; i < Shown; ++i)
		{
			const FScoreLine& Line = Lines[i];
			Log(f"{i + 1}. {Line.PlayerName}: {Line.Score} ({Line.Collected})");
		}
		if (Lines.Num() == 0)
			Log("No score yet \"so far\"");
	}
}

UFUNCTION(BlueprintCallable)
void ReportArena(AArenaPickupSpawner Spawner)
{
	check(Spawner != nullptr);
	ArenaDebug::PrintScoreboard(Spawner);
}
