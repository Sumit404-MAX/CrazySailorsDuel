# CrazySailorsDuel — Architecture Map

| File | Responsibility | Key RPCs / OnReps / Interfaces |
|---|---|---|
| `Core/ECrazySailorsTypes.h` | Shared replicated enums (`ESailorTeam`, `ESailorRole`, `EMatchPhase`) | `UENUM(BlueprintType)` (`uint8`) |
| `Core/CrazySailorsTuningDataAsset.h/.cpp` | Single-source match balance schema (`DA_DuelTuning`) | `UPrimaryDataAsset` (10 Hull & Combat dials) |
| `Core/CrazySailorsGameState.h/.cpp` | Replicated match phase + `DuelTuning` reference | `OnRep_MatchPhase`, `DOREPLIFETIME(MatchPhase, DuelTuning)` |
| `Core/CrazySailorsPlayerState.h/.cpp` | Replicated `Team` & `SailorRole` identity per sailor | `Server_RequestSwapRole`, `Server_RequestSwapTeam`, `OnRep_Team`, `OnRep_Role`, `OnSailorIdentityChanged` |
| `Core/CrazySailorsGameMode.h/.cpp` | Server-only `DuelTuning` injection & balanced `PostLogin` team/role assignment | `InitGameState`, `PostLogin` |
| `Core/CrazySailorsPlayerController.h/.cpp` | Non-shipping `1/2/3` debug Role/Team swap & net-state HUD print | `#if !UE_BUILD_SHIPPING` key bindings |
| `Content/Data/DA_DuelTuning.uasset` | Authoritative tuning DataAsset instance | Assigned on `BP_CrazySailorsGameMode` |
| `Content/Blueprints/Core/BP_CrazySailorsGameMode.uasset` | Wired GameMode (`DA_DuelTuning` + `BP_FirstPersonCharacter`) | Default GameMode + `Lvl_FirstPerson` Override |
