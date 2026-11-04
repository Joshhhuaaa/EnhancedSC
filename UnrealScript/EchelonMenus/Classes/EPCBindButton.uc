//=============================================================================
//  EPCBindButton.uc : Controller binding button that passes the mouse wheel through to the list
//  Created by Joshua
//=============================================================================
class EPCBindButton extends EPCTextButton;

// Joshua - Same box and text as UEPCOptionKeysListBox::RenderItem draws for the keyboard rows: black at 50 alpha (100 selected),
// list TextColor (SelectionColor selected). The button's own paint is skipped since it recolors on hover and press.
function Paint(Canvas C, float X, float Y)
{
	local EPCControlsConfigArea Area;
	local bool bSelected;
	local float TextW, TextH;

	Area = EPCControlsConfigArea(NotifyWindow);
	bSelected = Area != None && Area.IsBindRowSelected(self);

	C.Style = 5; // STY_Alpha
	if (bSelected)
		C.SetDrawColor(0, 0, 0, 100);
	else
		C.SetDrawColor(0, 0, 0, 50);
	DrawStretchedTexture(C, 0, 1, WinWidth, WinHeight - 2, Texture'UWindow.WhiteTexture');

	if (Area == None)
		return;

	if (bSelected)
		C.DrawColor = Area.m_ListBox.SelectionColor;
	else
		C.DrawColor = Area.m_ListBox.TextColor;
	C.Font = Root.Fonts[Font];
	TextSize(C, Text, TextW, TextH);
	ClipText(C, (WinWidth - TextW) / 2, (WinHeight - TextH) / 2, Text);
}

// Joshua - Skips EPCTextButton's click sound, the keyboard rows select silently
function Click(float X, float Y)
{
	super(UWindowButton).Click(X, Y);
}

function MouseWheelDown(FLOAT X, FLOAT Y)
{
	local UWindowWindow W;

	if (NotifyWindow != None)
	{
		W = NotifyWindow.FirstChildWindow;
		while (W != None)
		{
			if (UWindowListBox(W) != None)
			{
				W.MouseWheelDown(X, Y);
				return;
			}
			W = W.NextSiblingWindow;
		}
	}
}

function MouseWheelUp(FLOAT X, FLOAT Y)
{
	local UWindowWindow W;

	if (NotifyWindow != None)
	{
		W = NotifyWindow.FirstChildWindow;
		while (W != None)
		{
			if (UWindowListBox(W) != None)
			{
				W.MouseWheelUp(X, Y);
				return;
			}
			W = W.NextSiblingWindow;
		}
	}
}

defaultproperties
{
    bIgnoreLDoubleClick=False
}
