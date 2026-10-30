//=============================================================================
// SheetBuilder: Builds a simple sheet.
//=============================================================================
class SheetBuilder
	extends BrushBuilder;

// Joshua - Renamed to X, Y and declared in that order, the builder dialog lists properties in declaration order
//var() int Height, Width, HorizBreaks, VertBreaks;
var() int X, Y, XSegments, YSegments;
var() enum ESheetAxis
{
	AX_Horizontal,
	AX_XAxis,
	AX_YAxis,
} Axis;
var() name GroupName;

event bool Build()
{
	local int i, j, XStep, YStep, idx, count;

	if (Y <= 0 || X <= 0 || XSegments <= 0 || YSegments <= 0)
		return BadParameters();

	BeginBrush(false, GroupName);
	XStep = X / XSegments;
	YStep = Y / YSegments;

	count = 0;
	for (i = 0; i < XSegments; i++)
	{
		for (j = 0; j < YSegments; j++)
		{
			if (Axis == AX_Horizontal)
			{
				Vertex3f((i * XStep) - X / 2, (j * YStep) - Y / 2, 0);
				Vertex3f((i * XStep) - X / 2, ((j + 1) * YStep) - Y / 2, 0);
				Vertex3f(((i + 1) * XStep) - X / 2, ((j + 1) * YStep) - Y / 2, 0);
				Vertex3f(((i + 1) * XStep) - X / 2, (j * YStep) - Y / 2, 0);
			}
			else if (Axis == AX_XAxis)
			{
				Vertex3f(0, (i * XStep) - X / 2, (j * YStep) - Y / 2);
				Vertex3f(0, (i * XStep) - X / 2, ((j + 1) * YStep) - Y / 2);
				Vertex3f(0, ((i + 1) * XStep) - X / 2, ((j + 1) * YStep) - Y / 2);
				Vertex3f(0, ((i + 1) * XStep) - X / 2, (j * YStep) - Y / 2);
			}
			else
			{
				Vertex3f((i * XStep) - X / 2, 0, (j * YStep) - Y / 2);
				Vertex3f((i * XStep) - X / 2, 0, ((j + 1) * YStep) - Y / 2);
				Vertex3f(((i + 1) * XStep) - X / 2, 0, ((j + 1) * YStep) - Y / 2);
				Vertex3f(((i + 1) * XStep) - X / 2, 0, (j * YStep) - Y / 2);
			}

			Poly4i(+1, count, count + 1, count + 2, count + 3, 'Sheet', 0x00000108); // PF_TwoSided|PF_NotSolid.
			count = GetVertexCount();
		}
	}

	return EndBrush();
}

defaultproperties
{
    X=256
    Y=256
    XSegments=1
    YSegments=1
    GroupName="Sheet"
    BitmapFilename="BBSheet"
    ToolTip="Sheet"
}