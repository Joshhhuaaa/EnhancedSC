//=============================================================================
//  EPCLabelControl.uc : Label that passes the mouse wheel through to the list
//  Used for slider value labels so hovering the number doesn't block page scrolling
//  Created by Joshua
//=============================================================================
class EPCLabelControl extends UWindowLabelControl;

// Override mouse wheel to allow page scrolling when the mouse is over the value label
function MouseWheelDown(FLOAT X, FLOAT Y)
{
	local UWindowWindow W;

	// Find the listbox in our owner window and pass the scroll event to it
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

	// Find the listbox in our owner window and pass the scroll event to it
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
}
