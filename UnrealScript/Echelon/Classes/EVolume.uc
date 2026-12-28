class EVolume extends PhysicsVolume
	native;

#exec OBJ LOAD FILE=..\Sounds\ThrowObject.uax
#exec OBJ LOAD FILE=..\Sounds\FisherEquipement.uax

var() enum EProximity
{
	PlayerProximity,
	NPCProximity,
	PawnProximity

} ProximityType;


var actor			  PlayerPawn;

//AI

var() array<PathNode> StrategicPoints;
var() array<Actor>    GrenadePoints;
var()  Name			  GroupTag;
var()  Name			  JumpLabel;
var() EGameplayObject LightSwitch;
var() EPawn			  PawnTrigger;
var()  Name			  ForceFocusTag;

var	   float		  TriggerTime;

var()  bool			  bTriggerOnlyOnce;
var()  bool			  bIsAnEventtrigger;
var()  bool			  bGrenadeAllowed;
var()  bool			  bUseGrenadePoints;
var()  bool			  bAffectLastZone;
var()  bool			  bForceJump;   //override disable messages of the pattern
var()  bool			  bDontUseIfPlayerSeen;
var()  bool			  bFlashlightVolume;
var()  bool			  bSavegame;
var()  bool			  bExplosiveVolume;
var()  bool			  bDetectCarriedPawn;
var	   bool			  bAlreadyVisited;

// Camera
var(Camera)	EVolumeSize VolumeSize;

// Ambient flags
var(Ambience) bool		bColdZone;
var(Ambience) bool		bLiquid;
var(Ambience) bool		bDyingZone;

var(FootPrint) int		iDirtynessFactor;

//=============================================================================
// Enhanced Variables
// Joshua - This is a native class. New variables must be added only after all original ones have been declared.
// Do NOT add variables if this class is inherited by another native class, it will shift memory and cause issues!
//=============================================================================
var(Ambience) Texture WaterSplashTexture; // Joshua - Removes the Vselka level hack by letting designers set the splash texture per volume
var() bool 			  bWaterVolume; // Joshua - NPCs can drown if unconscious in water
var() bool			  bRumbleTrigger; // Joshua - SCPT feature: trigger vibration while in this volume
var() bool			  bDestroyAirCameras; // Joshua - Destroys sticky and diversion cameras shot into this volume, like a fake backdrop surface

function PostBeginPlay()
{
	local EAIPawn P;

	Super.PostBeginPlay();

	ForEach TouchingActors(class'EAIPawn', P)
	{
		P.SetVolumeZone(true, self);
	}

	// JFPDemoPatch, november 16th 2002:
	//               With the new menu system the game freezes when we try to save from the checkpoints.
	//               We go to the save state, but we can't render the message box, so we can't continue since
	//               we're stuck in this state. Bypass all saves for now.
	// Joshua - bSaveGame must be true in order to have PC checkpoints
	//	bSavegame = false;
}

function CheckExplosive(Actor weapon, Pawn Instigator)
{
	local Actor A;
	local vector mom;
	if (bExplosiveVolume)
	{
		ForEach TouchingActors(class'Actor', A)
		{
			mom = Normal(A.Location - weapon.Location);
			A.TakeDamage(1000, Instigator, A.Location, -mom, mom * 20000, class'EBurned');
		}
		Spawn(class'EExplosion', weapon);
		PlaySound(Sound'FisherEquipement.Play_WallMineExplosion', SLOT_SFX);
	}

}

// override damage stuff from PhysicsVolume
function Trigger(actor Other, pawn EventInstigator, optional name InTag) // UBI MODIF - Additional parameter
{
	SetCollision(!bCollideActors);
}

function bool IsRelevant(actor Other)
{
	switch (ProximityType)
	{
		case PlayerProximity:
			return Other.bIsPawn && Pawn(Other).IsPlayerPawn();
		case NPCProximity:
			return Other.bIsPawn && (EAIController(Pawn(Other).controller) != None) && (Other.GetStateName() != 's_Carried' || bDetectCarriedPawn);
		case PawnProximity:
				if (Other.GetStateName() != 's_Carried' || bDetectCarriedPawn)
				{
				if (PawnTrigger != None)
				{
					if (PawnTrigger == Other)
						return true;
					else
						return false;
				}
				else
				{
					return Other.bIsPawn;
				}
				}
				else
					return false;


	}
}

function Touch(actor Other)
{
	local Pawn Player;
	local EGroupAI Group;
	local EGameplayObject EGO;
	local string CheckpointName;
	local EAIController AIController;
	local EPawn Killer;

	Super.Touch(Other);

	if ((bSavegame)
     && (Other.bIsPlayerPawn)
     && (EPawn(Other).Controller != None)
	 && ((!EchelonGameInfo(Level.Game).bEliteMode && EchelonLevelInfo(Level).AlarmStage < 4)
	 || (EchelonGameInfo(Level.Game).bEliteMode && EchelonLevelInfo(Level).AlarmStage < 3)) // Joshua - Elite only allows for 3 alarms
	 && !IsGameOver()) // Do not save if the player is about to be put GameOver because of the alarm stage
	{
		// Joshua - New method to add PC checkpoints with rotating 3-slot system
		if (EchelonGameInfo(Level.Game).bEnableCheckpoints)
		{
			EPlayerController(EPawn(Other).Controller).bAutoSaveLoad = true;
			EPlayerController(EPawn(Other).Controller).bSavingTraining = true;
			EPlayerController(EPawn(Other).Controller).bCheckpoint = true;

			// Joshua - Get the oldest checkpoint to overwrite (rotates between CHECKPOINT1, CHECKPOINT2, CHECKPOINT3)
			CheckpointName = EPlayerController(EPawn(Other).Controller).GetOldestCheckpointName();

			// Joshua - Update LastSaveName for checkpoint before saving
			EPlayerController(EPawn(Other).Controller).LastSaveName = CheckpointName;
			ConsoleCommand("SAVEGAME FILENAME=" $ CheckpointName $ " OVERWRITE=TRUE");
		}
		bSavegame = false;
	}
	else if (bIsAnEventtrigger)
	{
		if (!((bAlreadyVisited) && (bTriggerOnlyOnce)))
		{
			if (IsRelevant(Other))
			{
				//if (Level.TimeSeconds - TriggerTime < 0.2)
				//	return;
				//TriggerTime = Level.TimeSeconds;

				//set visited flag
				bAlreadyVisited = true;

				foreach DynamicActors(class'EGroupAI', Group, GroupTag)
				{
					Group.SendJumpEvent(JumpLabel, bAffectLastZone, bForceJump);
					break;
				}
			}

		}

	}
	else if (!bFlashlightVolume)
	{
		// make sure not touching through wall
		Player = Pawn(Other);
		if (Player != None && Player.Controller != None)
		{
			//be sure it's only the player
			if (Player.controller.bIsPlayer)
			{
				//set the current zone in the player controller
				EPlayerController(Player.controller).CurrentVolume = self;
			}
		}
	}

	// As soon as cylinder touches, let go of camera and pop message
	// Perhaps player is dead, always use a valid EPlayerController pointer
	if (bDyingZone && Other.bIsPlayerPawn)
	{
		EchelonGameInfo(Level.Game).pPlayer.bInvincible = true;
		EchelonGameInfo(Level.Game).pPlayer.m_camera.GotoState('s_Fixed');
		EchelonGameInfo(Level.Game).pPlayer.EndMission(false, 0);
	}
	// Joshua - NPCs die in a dying zone too, counted against Sam if he knocked them out or dropped them from a grab
	else if (bDyingZone && EPawn(Other) != None && EPawn(Other).Health > 0)
	{
		AIController = EAIController(EPawn(Other).Controller);
		if (AIController != None)
		{
			if ((AIController.bWasKnockedOut || AIController.bGrabFall) && EchelonGameInfo(Level.Game).pPlayer != None)
				Killer = EchelonGameInfo(Level.Game).pPlayer.ePawn;
			EPawn(Other).TakeDamage(1000, Killer, Other.Location, vect(0, 0, 0), vect(0, 0, 0), class'EAmbientPain', 0);
		}
	}

	EGO = EGameplayObject(Other);
	if (EGO != None && bLiquid)
	{
		if (EGO.bIsProjectile)
			EGO.PlaySound(Sound'ThrowObject.Play_WaterImpact', SLOT_SFX);
	}

	// Joshua - After the liquid splash above, since this destroys the camera
	if (bDestroyAirCameras && EGO != None && EGO.IsA('EAirCamera') && EGO.GetStateName() == 's_Flying')
		EGO.HitFakeBackDrop();

	// Joshua - SCPT vibration support
	if ((bRumbleTrigger) && (Other.bIsPlayerPawn))
		EchelonLevelInfo(Level).RumbleTrigger(RUMBLE_HEARTBEAT, 3000, true, 0.5, 1.0);
}

function UnTouch(actor Other)
{
	local Pawn       Player;

	Super.UnTouch(Other);

	if (!bIsAnEventtrigger && !bFlashlightVolume)
	{
		Player = Pawn(Other);
		if (Player != None && Player.Controller != None)
		{
			if (Player.controller.bIsPlayer)
			{
				//set the current zone in the player controller
				if (EPlayerController(Player.controller).CurrentVolume == self)
					EPlayerController(Player.controller).CurrentVolume = none;
			}
		}
	}

	// Joshua - SCPT vibration support
	if ((bRumbleTrigger) && (Other.bIsPlayerPawn))
		EchelonLevelInfo(Level).RumbleTrigger(RUMBLE_HEARTBEAT, -1, true, 0.5, 1.0);
}

function PawnEnteredVolume(Pawn P)
{
	local EPawn ePawn;
	local EAIController AIController;

	ePawn = EPawn(P);
	AIController = EAIController(ePawn.Controller);

	Super.PawnEnteredVolume(P);

	if (ePawn == None)
	{
		Log(self $ " ERROR: Pawn entering volume is not a Pawn!" @ P);
		return;
	}

	ePawn.SetVolumeZone(true, self);

	if ((LightSwitch != None) && (AIController != None) && (PawnTrigger != None))
	{
		if (PawnTrigger == ePawn)
		{
			if (AIController.pattern != None)
			{
				if (AIController.pattern.GetStateName() == 'search')
					AIController.pattern.CheckSwitchAlreadyLocked(1, LightSwitch);
			}
		}
	}
}

function PawnLeavingVolume(Pawn P)
{
	local EPawn ePawn;

	ePawn = EPawn(P);

	Super.PawnLeavingVolume(P);

	if (ePawn == None)
	{
		Log(self $ " ERROR: Pawn leaving volume is not a Pawn!" @ P);
		return;
	}

	ePawn.SetVolumeZone(false, self);
}

defaultproperties
{
    bAffectLastZone=True
    bDetectCarriedPawn=True
    bStatic=False
	//=============================================================================
	// Enhanced Variables
	//=============================================================================
	WaterSplashTexture=Texture'1_3_CaspianOilRefinery_TEX.1_3_FX.Oilwater'
}