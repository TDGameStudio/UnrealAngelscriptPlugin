FString StartupLabel = "runtime";
FVector StartupOrigin = FVector(23.0, 0.0, 0.0);
int StartupSeed = StartupLabel.Len() + int(StartupOrigin.X) - 7;
int ActorBeginTotal; int ActorEndTotal; int ComponentBeginTotal; int ComponentEndTotal;
class ARuntimePIEActor : AActor {
 UPROPERTY() int BeginCount = 0; UPROPERTY() int TickCount = 0; UPROPERTY() int Seed = StartupSeed - 6;
 UFUNCTION(BlueprintOverride) void BeginPlay() { BeginCount += 1; ActorBeginTotal += 1; }
 UFUNCTION(BlueprintOverride) void Tick(float DeltaSeconds) { TickCount += 1; }
 UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason) { ActorEndTotal += 1; }
}
class URuntimePIEComponent : UActorComponent {
 UPROPERTY() int BeginCount = 0; UPROPERTY() int TickCount = 0;
 UFUNCTION(BlueprintOverride) void BeginPlay() { BeginCount += 1; ComponentBeginTotal += 1; }
 UFUNCTION(BlueprintOverride) void Tick(float DeltaSeconds) { TickCount += 1; }
 UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason) { ComponentEndTotal += 1; }
}
class URuntimePIEProbe {
 UFUNCTION() int StartupValue() { return StartupSeed; }
 UFUNCTION() int StartupLabelLength() { return StartupLabel.Len(); }
 UFUNCTION() int StartupOriginX() { return int(StartupOrigin.X); }
 UFUNCTION() int ActorBegins() { return ActorBeginTotal; } UFUNCTION() int ActorEnds() { return ActorEndTotal; }
 UFUNCTION() int ComponentBegins() { return ComponentBeginTotal; } UFUNCTION() int ComponentEnds() { return ComponentEndTotal; }
}
