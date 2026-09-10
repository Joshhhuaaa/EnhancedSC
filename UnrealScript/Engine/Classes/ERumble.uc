class ERumble extends Object native;

var	float heavyRumble;
var	float heavyDuration;

var	float lightRumble;
var	float lightDuration;

var bool lightSet;
var bool heavySet;

//=============================================================================
// Enhanced Variables
// Joshua - This is a native class. New variables must be added only after all original ones have been declared.
// Do NOT add variables if this class is inherited by another native class, it will shift memory and cause issues!
//=============================================================================
var float	RumbleTimer;
var	int		RumbleMode;		// 0: Mix, default
							// 1: Max
							// 2: Highest priority only, only the one with highest priority affects
							// 3: Only latest one works

struct RBInfo
{
	var float	lightRumble;
	var float	heavyRumble;
	var float	Time;
};

struct RBItem
{
	var		int				iRBItemType;
	var		float			fRBItemStrength;
	var		float			fRBItemTimeScale;
	var		bool			bRBItemIsCircle;
	var		int				iRBItemPriority;

	var		float			fStartTimer;

	var		Array<RBInfo>	RBItemInfoArray;
};

var	Array<RBItem>	RBItemsArray;

function Shake(float Duration, float Strenth)
{
	if (heavySet)
	{
		heavyRumble = FMax(heavyRumble, FClamp(Strenth, 0.0, 1.0));
	}
	else
	{
		heavyRumble = FClamp(Strenth, 0.0, 1.0);
		heavySet = true;
	}
	heavyDuration = Duration;
}

function Vibrate(float Duration, float Strenth)
{
	if (lightSet)
	{
		lightRumble = FMax(lightRumble, FClamp(Strenth, 0.0, 1.0));
	}
	else
	{
		lightRumble = FClamp(Strenth, 0.0, 1.0);
		lightSet = true;
	}
	lightDuration = Duration;
}

function Reset()
{
	heavyRumble = 0.0;
	heavyDuration = 0.0;
	lightRumble = 0.0;
	lightDuration = 0.0;

	if (RBItemsArray.Length != 0)
		RBItemsArray.Remove(0, RBItemsArray.Length);
}

//=============================================================================
// Joshua - SCPT vibration support
//=============================================================================

// Change Rumble Mode through this function
function SetRumbleMode(int iMode)
{
	if (iMode < 0 || iMode > 3)
		return;

	RumbleMode = iMode;
}

//
// TRBpriority : -1 remove; others add
//
function AddRemoveOneRBItem(int type, int TRBpriority, bool IsCycle, float NewStrength, float TimeScale)
{
	local int i;
	local RBItem Item;

	if (type == 0 && RBItemsArray.Length != 0) // RUMBLE_STOP
	{
		RBItemsArray.Remove(0, RBItemsArray.Length);
		return;
	}

	for (i = 0; i < RBItemsArray.Length; i++)
	{
		if (RBItemsArray[i].iRBItemType == type
			&& RBItemsArray[i].fRBItemStrength == NewStrength
			&& RBItemsArray[i].bRBItemIsCircle == IsCycle
			&& RBItemsArray[i].fRBItemTimeScale == TimeScale)
		{
			if (TRBpriority == -1) // Remove
			{
				RBItemsArray.Remove(i, 1);
				return;
			}
			else
			{
				Log("ERumble: AddRemoveOneRBItem: Rumble already exists! Type: " $ type $ " NewStrength: " $ NewStrength $ " IsCycle: " $ IsCycle $ " TimeScale: " $ TimeScale);
				return;		// Not add duplicate
			}
		}
	}

	// Remove, not found in array
	if (TRBpriority == -1)
	{
		Log("ERumble: AddRemoveOneRBItem: Rumble is not found! Type: " $ type $ " NewStrength: " $ NewStrength $ " IsCycle: " $ IsCycle $ " TimeScale: " $ TimeScale);
		return;
	}

	Item.iRBItemType = type;
	Item.fRBItemStrength = NewStrength;
	Item.fRBItemTimeScale = TimeScale;
	Item.bRBItemIsCircle = IsCycle;
	Item.iRBItemPriority = TRBpriority;

	Item.fStartTimer = RumbleTimer;

	CheckRubleInfo(Item.iRBItemType, Item.RBItemInfoArray);
	PackRBItem(Item);

	RBItemsArray[RBItemsArray.Length] = Item;
}

function CheckRubleInfo(int type, out Array<RBInfo> RBInfoArray)
{
	// RUMBLE_STOP, 0
	// RUMBLE_LEFT, 1
	// RUMBLE_RIGHT, 2
	// RUMBLE_ALL, 3
	// RUMBLE_HURT, 4
	// RUMBLE_SHOOT, 5
	// RUMBLE_HANDGUN, 6
	// RUMBLE_INTERACTION, 7
	// RUMBLE_LAND, 8
	// RUMBLE_SLIDE, 9
	// RUMBLE_ZIPSLIDE, 10
	// RUMBLE_LADDERSLIDE, 11
	// RUMBLE_PIPESLIDE, 12
	// RUMBLE_POLESLIDE, 13
	// RUMBLE_ROLLLEFT, 14
	// RUMBLE_ROLLRIGHT, 15
	// RUMBLE_TURNCAMERA, 16
	// RUMBLE_ZOOMCAMERA, 17
	// RUMBLE_PICKLOCK, 18
	// RUMBLE_HEARTBEAT, 19

	switch(type)
	{
	case 0: //RUMBLE_STOP
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		break;
	case 1: //RUMBLE_LEFT
		AddRBInfo(0 , 1 , 0, RBInfoArray);
		AddRBInfo(0 , 1 , 1, RBInfoArray);
		break;
	case 2: //RUMBLE_RIGHT
		AddRBInfo(1 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 1, RBInfoArray);
		break;
	case 3: //RUMBLE_ALL
		AddRBInfo(1 , 1 , 0, RBInfoArray);
		AddRBInfo(1 , 1 , 1, RBInfoArray);
		break;
	case 4: //RUMBLE_HURT:
		AddRBInfo(1 , 0.5 , 0, RBInfoArray);
		AddRBInfo(1 , 1 , 0.2, RBInfoArray);
		AddRBInfo(1 , 1 , 0.8, RBInfoArray);
		AddRBInfo(1 , 0.5 , 1, RBInfoArray);
		break;
	case 5: //RUMBLE_SHOOT:
		AddRBInfo(1 , 1 , 0, RBInfoArray);
		AddRBInfo(1 , 1 , 0.2, RBInfoArray);
		AddRBInfo(1 , 0.5 , 0.3, RBInfoArray);
		break;
	case 6: // RUMBLE_HANDGUN,
		AddRBInfo(1 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 0.1, RBInfoArray);
		break;
	case 7: //RUMBLE_INTERACTION:
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(0 , 0 , 0.2, RBInfoArray);
		AddRBInfo(0 , 0.4 , 0.2, RBInfoArray);
		AddRBInfo(1 , 1 , 0.3, RBInfoArray);
		AddRBInfo(0 , 0.8 , 0.35, RBInfoArray);
		AddRBInfo(0 , 1 , 0.4, RBInfoArray);
		AddRBInfo(0 , 0 , 0.45, RBInfoArray);
		break;
	case 8: //RUMBLE_LAND
		AddRBInfo(0 , 0.1 , 0, RBInfoArray);
		AddRBInfo(1 , 1 , 0.05, RBInfoArray);
		AddRBInfo(1 , 1 , 0.1, RBInfoArray);
		AddRBInfo(0 , 0.1 , 0.2, RBInfoArray);
		break;
	case 9: //RUMBLE_SLIDE:
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0.5 , 0.2, RBInfoArray);
		AddRBInfo(1 , 0.9 , 0.3, RBInfoArray);
		AddRBInfo(0 , 0.7 , 0.4, RBInfoArray);
		AddRBInfo(1 , 0.9 , 0.5, RBInfoArray);
		AddRBInfo(1 , 0 , 0.6, RBInfoArray);
		AddRBInfo(1 , 0 , 1.5, RBInfoArray);
		break;
	case 10: //RUMBLE_ZIPSLIDE:
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 0.1, RBInfoArray);
		AddRBInfo(0 , 0 , 0.15, RBInfoArray);
		AddRBInfo(0 , 0.4 , 0.2, RBInfoArray);
		AddRBInfo(1 , 0 , 0.3, RBInfoArray);
		AddRBInfo(0 , 0 , 0.35, RBInfoArray);
		AddRBInfo(0 , 0 , 0.4, RBInfoArray);
		AddRBInfo(1 , 0 , 0.5, RBInfoArray);
		AddRBInfo(0 , 0 , 0.55, RBInfoArray);
		AddRBInfo(0 , 0 , 0.6, RBInfoArray);
		AddRBInfo(1 , 0 , 0.7, RBInfoArray);
		AddRBInfo(0 , 0.7 , 0.75, RBInfoArray);
		AddRBInfo(0 , 0 , 0.8, RBInfoArray);
		AddRBInfo(1 , 0 , 0.9, RBInfoArray);
		AddRBInfo(0 , 0 , 0.95, RBInfoArray);
		AddRBInfo(0 , 0 , 1, RBInfoArray);
		break;
	case 11: // RUMBLE_LADDERSLIDE,
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 0.2, RBInfoArray);
		AddRBInfo(0 , 0 , 0.25, RBInfoArray);
		AddRBInfo(0 , 0.7 , 0.3, RBInfoArray);
		AddRBInfo(1 , 0.3 , 0.4, RBInfoArray);
		AddRBInfo(0 , 0.7 , 0.45, RBInfoArray);
		AddRBInfo(0 , 0 , 0.55, RBInfoArray);
		AddRBInfo(1 , 0 , 0.6, RBInfoArray);
		AddRBInfo(0 , 0 , 0.7, RBInfoArray);
		break;
	case 12: // RUMBLE_PIPESLIDE,
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(0 , 0.1 , 0.1, RBInfoArray);
		AddRBInfo(0 , 0.5 , 0.2, RBInfoArray);
		AddRBInfo(1 , 0 , 0.3, RBInfoArray);
		AddRBInfo(0 , 0 , 0.4, RBInfoArray);
		AddRBInfo(0 , 0.4 , 0.5, RBInfoArray);
		AddRBInfo(1 , 0 , 0.6, RBInfoArray);
		AddRBInfo(0 , 0 , 0.7, RBInfoArray);
		break;
	case 13: // RUMBLE_POLESLIDE
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0.5 , 0.1, RBInfoArray);
		AddRBInfo(1 , 0.5 , 0.15, RBInfoArray);
		AddRBInfo(1 , 0 , 0.15, RBInfoArray);
		AddRBInfo(1 , 0 , 1, RBInfoArray);
		break;
	case 14: //RUMBLE_ROLLLEFT
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(0 , 0.6 , 0.5, RBInfoArray);
		AddRBInfo(0 , 0.4 , 0.55, RBInfoArray);
		AddRBInfo(0 , 0.6 , 0.65, RBInfoArray);
		AddRBInfo(0 , 0.3 , 0.7, RBInfoArray);
		break;
	case 15: //RUMBLE_ROLLRIGHT
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 0.5, RBInfoArray);
		AddRBInfo(0 , 0 , 0.55, RBInfoArray);
		AddRBInfo(1 , 0 , 0.65, RBInfoArray);
		AddRBInfo(0 , 0 , 0.7, RBInfoArray);
		break;
	case 16: //RUMBLE_TURNCAMERA
		AddRBInfo(1 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 1, RBInfoArray);
		break;
	case 17: //RUMBLE_ZOOMCAMERA
		AddRBInfo(1 , 0 , 0, RBInfoArray);
		AddRBInfo(1 , 0 , 1, RBInfoArray);
		break;
	case 18: //RUMBLE_PICKLOCK
		AddRBInfo(0 , 0.1 , 0, RBInfoArray);
		AddRBInfo(1 , 1 , 0.05, RBInfoArray);
		AddRBInfo(1 , 1 , 0.1, RBInfoArray);
		AddRBInfo(0 , 0.1 , 0.2, RBInfoArray);
		break;
	case 19: //RUMBLE_HEARTBEAT:
		AddRBInfo(0 , 0 , 0, RBInfoArray);
		AddRBInfo(0 , 0 , 0.5, RBInfoArray);
		AddRBInfo(1 , 0.7 , 0.5, RBInfoArray);
		AddRBInfo(0 , 0.4 , 0.55, RBInfoArray);
		AddRBInfo(0 , 0.9 , 0.8, RBInfoArray);
		AddRBInfo(0 , 0 , 1, RBInfoArray);
		AddRBInfo(0 , 0 , 1.5, RBInfoArray);
		break;
	}
}

function AddRBInfo(float lightRumble, float heavyRumble, float Time, out Array<RBInfo> RBInfoArray)
{
	local RBInfo RI;

	RI.lightRumble = lightRumble;
	RI.heavyRumble = heavyRumble;
	RI.Time = Time;
	RBInfoArray[RBInfoArray.Length] = RI;
}

function PackRBItem(out RBItem Item)
{
	local int i;
	for (i = 0; i < Item.RBItemInfoArray.Length; i++)
	{
		Item.RBItemInfoArray[i].lightRumble *= Item.fRBItemStrength;
		Item.RBItemInfoArray[i].heavyRumble *= Item.fRBItemStrength;
		Item.RBItemInfoArray[i].Time *= Item.fRBItemTimeScale;
	}
}

function bool RBItemUpdate(out RBItem Item, out float lRumble, out float hRumble)
{
	local int i;
	if (Item.RBItemInfoArray.Length == 0)
	{
		lRumble = 0;
		hRumble = 0;
		return false;		// Remove empty one
	}

	if (Item.bRBItemIsCircle)
	{
		if (RumbleTimer > Item.fStartTimer + Item.RBItemInfoArray[Item.RBItemInfoArray.Length-1].Time)
		{
			Item.fStartTimer = RumbleTimer;

			lRumble = 0;
			hRumble = 0;
			return true;	// Reset cycle one
		}
	}
	else
	{
		if (RumbleTimer > Item.fStartTimer + Item.RBItemInfoArray[Item.RBItemInfoArray.Length-1].Time)
		{
			lRumble = 0;
			hRumble = 0;
			return false;	// Remove rumble once one
		}
	}

	// Find the correct position
	i = -1;
	do {
		i++;
	} until(RumbleTimer >= Item.fStartTimer + Item.RBItemInfoArray[i].Time
		&& RumbleTimer <= Item.fStartTimer + Item.RBItemInfoArray[i+1].Time);

	// Calculate the correct lRumble and hRumble (linear interpolation between keyframes)
	lRumble = (RumbleTimer - Item.RBItemInfoArray[i].Time - Item.fStartTimer)
		* (Item.RBItemInfoArray[i+1].lightRumble - Item.RBItemInfoArray[i].lightRumble)
		/ (Item.RBItemInfoArray[i+1].Time - Item.RBItemInfoArray[i].Time)
		+ Item.RBItemInfoArray[i].lightRumble;

	hRumble = (RumbleTimer - Item.RBItemInfoArray[i].Time - Item.fStartTimer)
		* (Item.RBItemInfoArray[i+1].heavyRumble - Item.RBItemInfoArray[i].heavyRumble)
		/ (Item.RBItemInfoArray[i+1].Time - Item.RBItemInfoArray[i].Time)
		+ Item.RBItemInfoArray[i].heavyRumble;

	return true;
}

//=============================================================================
// Joshua - Called every frame from native APlayerController::Tick
// Signature is identical to stock SC1, so the native caller is unaffected
//=============================================================================
event Update(float deltaTime, out float lRumble, out float hRumble)
{
	local int i;
	local float lCurRB, hCurRB;
	local float lRB, hRB;
	local int iPriority, iHighPriorityIndex;

	lCurRB = 0.0;
	hCurRB = 0.0;

	RumbleTimer += deltaTime;

	// Joshua - SCPT vibration support
	switch(RumbleMode)
	{
	case 0:
	case 1:
		for(i = 0; i < RBItemsArray.Length; i++)
		{
			if (!RBItemUpdate(RBItemsArray[i], lRB, hRB))
			{
				// Remove expired one
				RBItemsArray.Remove(i, 1);
				i--;
				continue;
			}

			if (RumbleMode == 0) // Mix
			{
				lCurRB += lRB;
				hCurRB += hRB;
			}
			else // Max (RumbleMode == 1)
			{
				lCurRB = FMax(lCurRB, lRB);
				hCurRB = FMax(hCurRB, hRB); // Joshua - SCPT used lRB here by mistake
			}

			// Do not calculate any more
			if (lCurRB >= 1.0 && hCurRB >= 1.0)
				break;
		}
		break;

	case 2: // Highest priority only
		if (RBItemsArray.Length != 0)
		{
			iPriority = RBItemsArray[0].iRBItemPriority;
			iHighPriorityIndex = 0;
			for (i = 1; i < RBItemsArray.Length; i++)
			{
				if (RBItemsArray[i].iRBItemPriority > iPriority)
				{
					iPriority = RBItemsArray[i].iRBItemPriority;
					iHighPriorityIndex = i;
				}
			}

			if (!RBItemUpdate(RBItemsArray[iHighPriorityIndex], lRB, hRB))
			{
				RBItemsArray.Remove(iHighPriorityIndex, 1);	// Joshua - SCPT removed wrong index
			}
			else
			{
				lCurRB = lRB;
				hCurRB = hRB;
			}
		}
		break;

	case 3: // Latest one works (as the old version)
		if (RBItemsArray.Length != 0)
		{
			if (!RBItemUpdate(RBItemsArray[RBItemsArray.Length - 1], lRB, hRB))
			{
				RBItemsArray.Remove(RBItemsArray.Length - 1, 1); // Joshua - SCPT removed wrong index
			}
			else
			{
				lCurRB = lRB;
				hCurRB = hRB;
			}
		}
		break;
	}

	// Joshua - Backwards compatability for SC1's Shake()/Vibrate()
	lCurRB += lightRumble;
	hCurRB += heavyRumble;

	lightDuration -= deltaTime;
	if (lightDuration <= 0.0)
	{
		lightDuration = 0.0;
		lightRumble = 0.0;
	}

	heavyDuration -= deltaTime;
	if (heavyDuration <= 0.0)
	{
		heavyDuration = 0.0;
		heavyRumble = 0.0;
	}
	lightSet = false;
	heavySet = false;

	lRumble = FMin(1.0, lCurRB);
	hRumble = FMin(1.0, hCurRB);
}
