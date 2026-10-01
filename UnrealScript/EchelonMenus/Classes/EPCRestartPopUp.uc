//=============================================================================
//  EPCRestartPopUp.uc : Pop up controller for restarting a profile's progression
//  Created by Joshua
//=============================================================================
class EPCRestartPopUp extends EPCPopUpController;

function Created()
{
    MessageBox = EPCMessageBox(CreateWindow(class'EPCRestartBox', m_IMessageBoxXpos, m_IMessageBoxYpos, m_IMessageBoxWidth, m_IMessageBoxHeight, Self));

    MessageBox.SetupLabel(m_ILabelXpos, m_ILabelYpos, m_ILabelWidth, m_ILabelHeight, m_ITitleTextFont, TXT_CENTER, m_TitleTextColor);
    MessageBox.SetupMessageArea(m_IMessageAreaXpos, m_IMessageAreaYpos, m_IMessageAreaWidth, m_IMessageAreaHeight, m_IMessageAreaXTextOffset, m_IMessageAreaYTextOffset, m_IMessageTextFont, true, true, m_MessageTextColor);
    MessageBox.SetupButtons(m_RButtonLeft, m_RButtonMid, m_RButtonRight, m_IButtonTextFont, TXT_CENTER, m_ButtonTextColor);
}

defaultproperties
{
    m_IMessageBoxYpos=145
    m_IMessageBoxHeight=190
    m_IMessageAreaHeight=130
    m_IMessageAreaYTextOffset=62
    m_RButtonLeft=(X=92,Y=158,W=100,H=20)
    m_RButtonMid=(X=112,Y=158,W=150,H=20)
    m_RButtonRight=(X=207,Y=158,W=100,H=20)
}
