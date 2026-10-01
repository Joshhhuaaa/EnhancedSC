//=============================================================================
// FocusPoint
//
//		Marker class used by Level Designers to specify points of interest
//		for patrolling / investigating NPCs.
//
//		Presently used during NPC path-find - once the initial target is
//		visible, the NPC will search for nearby focus points and will turn
//		his attention towards any visible FocusPoints.
//
//=============================================================================


class EFocusPoint extends EInfoPoint
	native
	placeable;

// Joshua - Textures for UnrealEd
#exec Texture Import File=..\Engine\Textures\Enhanced\S_AI_Focus.pcx Name=S_AI_Focus Mips=Off MASKED=1 NOCONSOLE

var(AI) float GrenadeTime; //used by default behavior in grenade zones

defaultproperties
{
    bFocusPoint=True
	Texture=Texture'Engine.S_AI_Focus' // Joshua - Textures for UnrealEd
}