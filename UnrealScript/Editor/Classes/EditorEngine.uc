//=============================================================================
// EditorEngine: The UnrealEd subsystem.
// This is a built-in Unreal class and it shouldn't be modified.
//=============================================================================
class EditorEngine extends Engine
	native
	noexport
	transient;

#exec Texture Import File=Textures\Bad.pcx
#exec Texture Import File=Textures\BadHighlight.pcx
#exec Texture Import File=Textures\Bkgnd.pcx
#exec Texture Import File=Textures\BkgndHi.pcx
#exec Texture Import File=Textures\MaterialArrow.pcx MASKED=1
#exec Texture Import File=Textures\MaterialBackdrop.pcx

// Joshua - UnrealEd draws these over zone portal and fake backdrop surfaces (render only, never saved to maps)
#exec Texture Import File=..\Engine\Textures\Enhanced\Portal_Texture.pcx Mips=Off
#exec Texture Import File=..\Engine\Textures\Enhanced\Backdrop_Texture.pcx Mips=Off

#exec NEW StaticMesh File="models\TexPropCube.Ase" Name="TexPropCube"
#exec NEW StaticMesh File="models\TexPropSphere.Ase" Name="TexPropSphere"

// Joshua - Fonts for UnrealEd
#exec new TrueTypeFontFactory PACKAGE="Editor" Name="UnrealEdLargeFont" FontName="Arial" Height=16 AntiAlias=1 CharactersPerPage=128
#exec new TrueTypeFontFactory PACKAGE="Editor" Name="UnrealEdMediumFont" FontName="Arial" Height=14 AntiAlias=1 CharactersPerPage=128
#exec new TrueTypeFontFactory PACKAGE="Editor" Name="UnrealEdSmallFont" FontName="Arial" Height=12 AntiAlias=1 CharactersPerPage=128

// Objects.
var const int         NotifyVtbl;
var const level       Level;
var const model       TempModel;
var const texture     CurrentTexture;
var const staticmesh  CurrentStaticMesh;
var const mesh		  CurrentMesh;
var const class       CurrentClass;
var const transbuffer Trans;
var const textbuffer  Results;
var const int         Pad[8];

// Textures.
var const texture Bad, Bkgnd, BkgndHi, BadHighlight, MaterialArrow, MaterialBackdrop;

// Used in UnrealEd for showing materials
var staticmesh	TexPropCube;
var staticmesh	TexPropSphere;

// Toggles.
var const bool bFastRebuild, bBootstrapping;

// Other variables.
var const config int AutoSaveIndex;
var const int AutoSaveCount, Mode, TerrainEditBrush, ClickFlags;
var const float MovementSpeed;
var const package PackageContext;
var const vector AddLocation;
var const plane AddPlane;

// Misc.
var const array<Object> Tools;
var const class BrowseClass;

// Grid.
var const int ConstraintsVtbl;
var(Grid) config bool GridEnabled;
var(Grid) config bool SnapVertices;
var(Grid) config float SnapDistance;
var(Grid) config vector GridSize;

// Rotation grid.
var(RotationGrid) config bool RotGridEnabled;
var(RotationGrid) config rotator RotGridSize;

// Advanced.
var(Advanced) config bool UseSizingBox;
var(Advanced) config bool UseAxisIndicator;
// ***********************************************************************************************
// * BEGIN UBI MODIF
// * dchabot (23 nov. 2001)
// ***********************************************************************************************
var(Advanced) config bool UseTagDisplay;
var(Advanced) config bool ShowNavMarkers;
var actor m_currentActor;
// ***********************************************************************************************
// * END UBI MODIF
// * dchabot (23 nov. 2001)
// ***********************************************************************************************
var(Advanced) config float FovAngleDegrees;
var(Advanced) config bool GodMode;
var(Advanced) config bool AutoSave;
var(Advanced) config byte AutosaveTimeMinutes;
var(Advanced) config string GameCommandLine;
var(Advanced) config array<string> EditPackages;
var(Advanced) config bool AlwaysShowTerrain;
var(Advanced) config bool UseActorRotationGizmo;
var(Advanced) config float MatineeCurveDetail;

defaultproperties
{
    Bad=Texture'Bad'
    Bkgnd=Texture'Bkgnd'
    BkgndHi=Texture'BkgndHi'
    BadHighlight=Texture'BadHighlight'
    MaterialArrow=Texture'MaterialArrow'
    MaterialBackdrop=Texture'MaterialBackdrop'
    TexPropCube=StaticMesh'TexPropCube'
    TexPropSphere=StaticMesh'TexPropSphere'
    GridSize=(X=16.000000,Y=16.000000,Z=16.000000)
    ShowNavMarkers=True
}