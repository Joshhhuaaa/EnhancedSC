class EBaseCam extends ESensor
	abstract;

var name			BaseBone;
var EGameplayObject CameraHead, CameraBase;
var StaticMesh		CameraHeadMesh, CameraBaseMesh;

var bool bHasBeenJammed; // Joshua - Achievement support

function PostBeginPlay()
{
	// Head
	if (CameraHeadMesh != None)
	{
		CameraHead = spawn(class'EGameplayObject', self);
		CameraHead.SetStaticMesh(None);
		CameraHead.SetCollisionPrim(CameraHeadMesh);
		CameraHead.bBlockBullet = false;
		CameraHead.bBlockNPCVision = false;
		CameraHead.bCPBlockBullet = true;
		CameraHead.bCPBlockNPCVision = false;
		CameraHead.bDamageable = true;
		CameraHead.bDestroyWhenDestructed = false;
		CameraHead.HitPoints = HitPoints;	// When this object is destroyed, destroy camera too
		AttachToBone(CameraHead, HeadBone);
	}

	// Base
	if (CameraBaseMesh != None)
	{
		CameraBase = spawn(class'EGameplayObject', self);
		CameraBase.SetStaticMesh(None);
		CameraBase.SetCollisionPrim(CameraBaseMesh);
		CameraBase.bBlockPlayers = false;
		CameraBase.bBlockBullet = false;
		//CameraBase.bCPBlockPlayers = true;
		CameraBase.bCPBlockBullet = true;
		CameraBase.bDamageable = false;
		AttachToBone(CameraBase, 'cam_01');
	}

	Super.PostBeginPlay();
}

function Jammed()
{   //Lil Hitpoint hack to stop the ambient sound of the cam when jammed.
	//Actors with 0 Hitpoints don't get checked for ambient sound triggering.
	StopAllSoundsActor(false);
	bInAmbientRange = false;
	HitPoints = 0;
	GotoState('s_jammed');
}

function UnJammed()
{
	HitPoints = 100;
	GotoState('s_Patrol');
}

function ReceiveMessage(EGameplayObject Sender, EGOMsgEvent Event)
{
	Super.ReceiveMessage(Sender, Event);

	if (bDamageable && Event == GOEV_Destructed && Sender == CameraHead)
		DestroyObject();
}

//------------------------------------------------------------------------
// Description
//		May be called from a Pattern to deactivate camera
//------------------------------------------------------------------------
function Trigger(Actor Other, Pawn EventInstigator, optional name InTag)
{
	Super.Trigger(Other, EventInstigator, InTag);

	if (!Other.IsA('EPattern'))
		return;

	ChangeListWhenDamaged = false;

	// cazzhmir - Same trick as Jammed(), otherwise the scan sound restarts when the player comes back in range
	StopAllSoundsActor(false);
	bInAmbientRange = false;
	HitPoints = 0;

	GotoState('s_Deactivated');
}

function Destructed()
{
	// cazzhmir - The stop event alone is not heard when the camera is shot from far away, so the hum carried on
	StopAllSoundsActor(false);
	bInAmbientRange = false;

	Super.Destructed();
	GotoState('s_Destructed');
}

state s_Alert
{
	function bool ProcessDetectedPawn()
	{
		Super.ProcessDetectedPawn();

		return true;
	}
}

state s_Jammed
{
	function BeginState()
	{
		// change camera look to reflect jamming
		Style = STY_Translucent;

		SetTimer(1, true);
	}

	function EndState()
	{
		Style = default.Style;
	}

	function Timer()
	{
		Spawn(class'EWallSpark', self, , location + (FRand() * Vect(10, 8, 5)));
	}
}

// Accomplish the same thing as destructed
state s_Destructed
{
	Ignores TakeDamage;

	function BeginState()
	{
		local EAchievement AchObj; // Joshua - Achievement support

		AchObj = EchelonGameInfo(Level.Game).pPlayer.AchievementObj;
		if (AchObj != None && !AchObj.IsUnlocked(Achievement_Bronze_PrivacyMatters))
		{
			AchObj.StepUpCountQuiet(Achievement_Bronze_PrivacyMatters);
			if (AchObj.GetCount(Achievement_Bronze_PrivacyMatters) >= 25)
				AchObj.UnlockAchievement(Achievement_Bronze_PrivacyMatters);
		}

		Super.BeginState();

		StopSound(Sound_Rot_Loop);
		PlaySound(Sound'DestroyableObjet.Play_CameraDestroyed');

		// Should always be deactivated from Player for this AddChange to be valid
		Level.AddChange(self, CHANGE_DisabledTurret);
	}
}

defaultproperties
{
    PatrolSpeed=10
    RotationVelocity=3000
    SensorDetectionType=SCAN_ChangedPawns
    FollowUponDetection=True
    ZoomUponDetection=True
    AlarmDetectionDelay=1.000000
    SoundAlert=Sound'Electronic.Play_CameraZoom'
    SoundReverse=Sound'Electronic.Play_CameraScanSwitch'
    bDestroyWhenDestructed=False
    SpawnableObjects(0)=(SpawnClass=Class'EchelonEffect.EBreakLockEmitter',SpawnAtDamagePercent=100.000000)
    AlarmLinkType=EAlarm_Trigger
    bBlockBullet=False
    HeatIntensity=0.800000
}