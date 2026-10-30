//=============================================================================
// TerrainBuilder: Builds a 3D cube brush, with a tessellated bottom.
//=============================================================================
class TerrainBuilder
	extends BrushBuilder;

// Joshua - Renamed to X, Y, Z and declared in that order, the builder dialog lists properties in declaration order
//var() float Height, Width, Breadth;
var() float X, Y, Z;
//var() int WidthSegments, DepthSegments;		// How many breaks to have in each direction
var() int XSegments, YSegments;		// How many breaks to have in each direction
var() name GroupName;

function BuildTerrain(int Direction, float dx, float dy, float dz, int WidthSeg, int DepthSeg)
{
	local int n, nbottom, ntop, i, j, k, idx;
	local float WidthStep, DepthStep;

	//
	// TOP
	//

	n = GetVertexCount();

	// Create vertices
	for (i = -1; i < 2; i += 2)
		for (j = -1; j < 2; j += 2)
			for (k = -1; k < 2; k += 2)
				Vertex3f(i * dx / 2, j * dy / 2, k * dz / 2);

	// Create the top
	Poly4i(Direction, n + 3, n + 1, n + 5, n + 7, 'sky');

	//
	// BOTTOM
	//

	nbottom = GetVertexCount();

	// Create vertices
	WidthStep = dx / WidthSeg;
	DepthStep = dy / DepthSeg;

	for (i = 0; i < WidthSeg + 1; i++)
		for (j = 0; j < DepthSeg + 1; j++)
			Vertex3f((WidthStep * i) - dx / 2, (DepthStep * j) - dy / 2, -(dz / 2));

	ntop = GetVertexCount();

	for (i = 0; i < WidthSeg + 1; i++)
		for (j = 0; j < DepthSeg + 1; j++)
			Vertex3f((WidthStep * i) - dx / 2, (DepthStep * j) - dy / 2, dz / 2);

	// Create the bottom as a mesh of triangles
	for (i = 0; i < WidthSeg; i++)
		for (j = 0; j < DepthSeg; j++)
		{
			Poly3i(-Direction,
				(nbottom + j)		+ ((DepthSeg + 1) * i),
				(nbottom + j)		+ ((DepthSeg + 1) * (i + 1)),
				((nbottom + 1) + j)	+ ((DepthSeg + 1) * (i + 1)),
				'ground');
			Poly3i(-Direction,
				(nbottom + j)		+ ((DepthSeg + 1) * i),
				((nbottom + 1) + j) + ((DepthSeg + 1) * (i + 1)),
				((nbottom + 1) + j) + ((DepthSeg + 1) * i),
				'ground');
		}

	//
	// SIDES
	//
	// The bottom poly of each side is basically a triangle fan.
	//
	for (i = 0; i < WidthSeg; i++)
	{
		Poly4i(-Direction,
			nbottom + DepthSeg + ((DepthSeg + 1) * i),
			nbottom + DepthSeg + ((DepthSeg + 1) * (i + 1)),
			ntop + DepthSeg + ((DepthSeg + 1) * (i + 1)),
			ntop + DepthSeg + ((DepthSeg + 1) * i),
			'sky');
		Poly4i(-Direction,
			nbottom + ((DepthSeg + 1) * (i + 1)),
			nbottom + ((DepthSeg + 1) * i),
			ntop + ((DepthSeg + 1) * i),
			ntop + ((DepthSeg + 1) * (i + 1)),
			'sky');
	}
	for (j = 0; j < DepthSeg; j++)
	{
		Poly4i(-Direction,
			nbottom + j,
			nbottom + (j + 1),
			ntop + (j + 1),
			ntop + j,
			'sky');
		Poly4i(-Direction,
			nbottom + ((DepthSeg + 1) * WidthSeg) + (j + 1),
			nbottom + ((DepthSeg + 1) * WidthSeg) + j,
			ntop + ((DepthSeg + 1) * WidthSeg) + j,
			ntop + ((DepthSeg + 1) * WidthSeg) + (j + 1),
			'sky');
	}
}

event bool Build()
{
	if (Z <= 0 || Y <= 0 || X <= 0 || XSegments <= 0 || YSegments <= 0)
		return BadParameters();

	BeginBrush(false, GroupName);
	BuildTerrain(+1, X, Y, Z, XSegments, YSegments);
	return EndBrush();
}

defaultproperties
{
	X=512.000000
    Y=256.000000
    Z=256.000000
    XSegments=4
    YSegments=2
    GroupName="Terrain"
    BitmapFilename="BBTerrain"
    ToolTip="BSP Based Terrain"
}