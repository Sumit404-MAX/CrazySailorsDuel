# CrazySailorsDuel — Architecture Map

| File | Responsibility | Key RPCs / OnReps / Interfaces |
|---|---|---|
| `Core/ECrazySailorsTypes.h` | Shared replicated enums (`ESailorTeam`, `ESailorRole`, `EMatchPhase`) | `UENUM(BlueprintType)` (`uint8`) |
| `Core/CrazySailorsTuningDataAsset.h/.cpp` | Single-source match balance schema (`DA_DuelTuning`) | `UPrimaryDataAsset` (10 Hull & Combat dials) |
| `Core/CrazySailorsGameState.h/.cpp` | Replicated match phase + `DuelTuning` reference | `OnRep_MatchPhase`, `DOREPLIFETIME(MatchPhase, DuelTuning)` |
| `Core/CrazySailorsPlayerState.h/.cpp` | Replicated `Team` & `SailorRole` identity per sailor | `Server_RequestSwapRole`, `Server_RequestSwapTeam`, `OnRep_Team`, `OnRep_Role`, `OnSailorIdentityChanged` |
| `Core/CrazySailorsGameMode.h/.cpp` | Server-only `DuelTuning` injection, balanced `PostLogin` team/role assignment, & tag-based team spawning | `InitGameState`, `PostLogin`, `ChoosePlayerStart_Implementation` |
| `Core/CrazySailorsPlayerController.h/.cpp` | Non-shipping `1/2/3` debug Role/Team swap & net-state HUD print | `#if !UE_BUILD_SHIPPING` key bindings |
| `Character/SailorCharacterBase.h/.cpp` | Dual-mesh FPP multiplayer character base (`DefaultMappingContexts`, PlayerState identity binding) | `BP_OnSailorIdentityUpdated`, `GetSailorTeam`, `GetSailorRole`, `PossessedBy`, `OnRep_PlayerState` |
| `Content/Data/DA_DuelTuning.uasset` | Authoritative tuning DataAsset instance | Assigned on `BP_CrazySailorsGameMode` |
| `Content/Blueprints/Core/BP_CrazySailorsGameMode.uasset` | Wired GameMode (`DA_DuelTuning` + `BP_SailorCharacter`) | `Lvl_DuelArena` GameMode Override |
| `Content/Blueprints/Characters/BP_SailorCharacter.uasset` | Sailor Pawn BP (`SKM_Manny_Simple`, `ABP_Unarmed`/`ABP_FP_Copy`, Enhanced Input, team tint hook) | `BP_OnSailorIdentityUpdated` -> `SetMaterial(0)` |
| `Content/Materials/Characters/MI_Sailor_TeamA.uasset` / `MI_Sailor_TeamB.uasset` | Team-tinted mannequin materials derived from `M_Mannequin` (`Paint Tint` Blue / Red) | Assigned on 3P `Mesh` slot 0 via `BP_OnSailorIdentityUpdated` |
| `Content/Materials/Environment/MI_Water_Graybox.uasset` / `MI_ShipA_Trim.uasset` / `MI_ShipB_Trim.uasset` | Graybox arena water & ship marker Material Instances derived from `M_FlatCol` | Assigned on `Lvl_DuelArena` water plane & bow/stern markers |
| `Content/Maps/Lvl_DuelArena.umap` | Static twin-ship graybox duel arena (`Ship A` at `Y=-900`, `Ship B` at `Y=+900`, water at `Z=-150`) | 4 tagged `PlayerStart`s (`TeamA`/`TeamB`), `BP_CrazySailorsGameMode` override |
