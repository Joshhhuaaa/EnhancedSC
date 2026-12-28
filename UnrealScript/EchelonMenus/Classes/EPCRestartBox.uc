//=============================================================================
//  EPCRestartBox.uc : Message box for restarting a profile's progression
//  Created by Joshua
//=============================================================================
class EPCRestartBox extends EPCMessageBox;

var UWindowLabelControl m_LName, m_LDiff, m_LPerma;   // left column
var UWindowLabelControl m_VName;                      // the profile, not editable
var EPCComboControl     m_CDiff;
var EPCCheckBox         m_KPerma;

var int  m_row;           // 0 = difficulty, 1 = permadeath, 2 = the OK / CANCEL row
var int  m_difficulty;    // 0 Easy, 1 Normal, 2 Hard, 3 Elite - snapshot taken on OK
var bool m_bPermadeath;

var bool            m_bComboOpen;    // the drop-down owns input while it is up
var EPCComboControl m_ActiveCombo;

var Color m_RowTextColor, m_SelTextColor, m_BarColor;
var INT   m_ILabelX, m_ILabelW, m_IValueX, m_IValueW, m_ICheckW, m_INameW;
var INT   m_IRowY, m_IRowStep, m_IRowH;

function Created()
{
    Super.Created();

    m_LName  = UWindowLabelControl(CreateWindow(class'UWindowLabelControl', m_ILabelX, m_IRowY,                  m_ILabelW, m_IRowH, self));
    m_VName  = UWindowLabelControl(CreateWindow(class'UWindowLabelControl', m_IValueX, m_IRowY,                  m_INameW,  m_IRowH, self));
    m_LDiff  = UWindowLabelControl(CreateWindow(class'UWindowLabelControl', m_ILabelX, m_IRowY + m_IRowStep,     m_ILabelW, m_IRowH, self));
    m_LPerma = UWindowLabelControl(CreateWindow(class'UWindowLabelControl', m_ILabelX, m_IRowY + m_IRowStep * 2, m_ILabelW, m_IRowH, self));

    m_CDiff  = EPCComboControl(CreateControl(class'EPCComboControl', m_IValueX, m_IRowY + m_IRowStep,     m_IValueW, m_IRowH, self));
    m_KPerma = EPCCheckBox(CreateControl(class'EPCCheckBox',     m_IValueX, m_IRowY + m_IRowStep * 2, m_ICheckW, m_IRowH, self));

    m_CDiff.SetFont(F_Normal);
    m_CDiff.SetEditable(false);
    m_CDiff.AddItem(Localize("HUD", "Easy", "Localization\\HUD"));
    m_CDiff.AddItem(Localize("HUD", "Normal", "Localization\\HUD"));
    m_CDiff.AddItem(Localize("HUD", "Hard", "Localization\\HUD"));
    m_CDiff.AddItem(Localize("Common", "Elite", "Localization\\Enhanced"));

    m_KPerma.ImageX = 5;
    m_KPerma.ImageY = 5;

    m_LName.SetLabelText(Localize("HUD", "PLAYERNAME", "Localization\\HUD"),             TXT_LEFT);
    m_LDiff.SetLabelText(Localize("HUD", "DIFFICULTY", "Localization\\HUD"),             TXT_LEFT);
    m_LPerma.SetLabelText(Localize("Common", "PermadeathMode", "Localization\\Enhanced"), TXT_LEFT);

    m_LName.Font  = F_Normal;
    m_VName.Font  = F_Normal;
    m_LDiff.Font  = F_Normal;
    m_LPerma.Font = F_Normal;

    m_LName.TextColor  = m_RowTextColor;
    m_VName.TextColor  = m_RowTextColor;
    m_LDiff.TextColor  = m_RowTextColor;
    m_LPerma.TextColor = m_RowTextColor;
}

function CancelMouseFocus(BOOL _CancelMouseFocus)
{
    Super.CancelMouseFocus(_CancelMouseFocus);

    m_TitleLabel.bAcceptsMouseFocus  = false;
    m_MessageArea.bAcceptsMouseFocus = false;
}

function SetupRestart(string ProfileName, int Difficulty, bool bPermadeath)
{
    m_difficulty     = Difficulty;
    m_bPermadeath    = bPermadeath;
    m_row            = 0;
    m_heldKey        = 0;
    m_keyHoldTime    = 0;
    m_nextRepeatTime = 0;
    m_bComboOpen     = false;
    m_ActiveCombo    = None;

    m_VName.SetLabelText(ProfileName, TXT_LEFT);
    m_CDiff.SetSelectedIndex(Difficulty);
    m_KPerma.m_bSelected = bPermadeath;
}

function SnapshotValues()
{
    m_difficulty  = m_CDiff.GetSelectedIndex();
    m_bPermadeath = m_KPerma.m_bSelected;
}

function OpenCombo(EPCComboControl ComboBox)
{
    if (ComboBox == None || ComboBox.List == None)
        return;

    m_bComboOpen  = true;
    m_ActiveCombo = ComboBox;
    ComboBox.DropDown();
    Root.PlayClickSound();

    m_heldKey     = 0;
    m_keyHoldTime = 0;
}

function MoveRow(int Step)
{
    Root.PlayClickSound();

    m_row = m_row + Step;

    if (m_row < 0)
        m_row = 2;
    else if (m_row > 2)
        m_row = 0;

    // Joshua - Arriving at the button row lands on OK, B and Escape still cancel
    if (m_row == 2)
    {
        m_selectedButton = 0;
        HighlightSelectedItem(m_selectedButton);
    }
}

function HandleKeyAction(int Key)
{
    // The dropdown owns input while it is open
    if (m_bComboOpen)
        return;

    // DPadUp (212) or AnalogUp (196)
    if (Key == 212 || Key == 196)
    {
        MoveRow(-1);
        return;
    }
    // DPadDown (213) or AnalogDown (197)
    if (Key == 213 || Key == 197)
    {
        MoveRow(1);
        return;
    }

    if (m_row < 2)
    {
        // A (200)
        if (Key == 200)
        {
            if (m_row == 0)
            {
                OpenCombo(m_CDiff);
            }
            else if (!m_KPerma.bDisabled)
            {
                m_KPerma.m_bSelected = !m_KPerma.m_bSelected;
                Root.PlayClickSound();
            }
            return;
        }

        // Ignore horizontal input
        if (Key == 214 || Key == 198 || Key == 215 || Key == 199)
            return;
    }

    Super.HandleKeyAction(Key);
}

function BeforePaint(Canvas C, float X, float Y)
{
    local bool bPad;

    Super.BeforePaint(C, X, Y);

    // The list closed itself, so clear the combo state.
    if (m_bComboOpen && m_ActiveCombo != None && !m_ActiveCombo.bListVisible)
    {
        m_bComboOpen  = false;
        m_ActiveCombo = None;
    }

    bPad = EPCMainMenuRootWindow(Root).m_bControllerModeActive;

    // Clear button selection while the pad is focused on a picker row.
    if (m_row < 2 || !bPad)
    {
        m_OKButton.m_bSelected     = false;
        m_CancelButton.m_bSelected = false;
    }

    if (bPad && m_row == 0)
        m_LDiff.TextColor = m_SelTextColor;
    else
        m_LDiff.TextColor = m_RowTextColor;

    if (bPad && m_row == 1)
        m_LPerma.TextColor = m_SelTextColor;
    else
        m_LPerma.TextColor = m_RowTextColor;
}

function Paint(Canvas C, float X, float Y)
{
    local UWindowLabelControl L;
    local float TextWidth, TextHeight;
    local int i;

    Super.Paint(C, X, Y);

    if (!EPCMainMenuRootWindow(Root).m_bControllerModeActive || m_row > 1)
        return;

    if (m_row == 0)
        L = m_LDiff;
    else
        L = m_LPerma;

    C.Font = Root.Fonts[F_Normal];
    TextSize(C, L.Text, TextWidth, TextHeight);

    C.Style = 5; // STY_Alpha
    C.DrawColor = m_BarColor;

    for (i = L.WinLeft - 2; i < L.WinLeft + TextWidth + 4; i++)
    {
        C.SetPos(i, L.WinTop);
        C.DrawTile(Texture'UWindow.ETPixel', 1, L.WinHeight, 0, 0, 1, 1);
    }
}

function Notify(UWindowDialogControl C, byte E)
{
    if (E == DE_Click)
    {
        switch (C)
        {
        case m_CDiff:
            m_row = 0;
            return;
        case m_KPerma:
            m_row = 1;
            return;
        case m_OKButton:
            SnapshotValues();
            break;
        }
    }

    Super.Notify(C, E);
}

defaultproperties
{
    m_RowTextColor=(R=51,G=51,B=51,A=255)
    m_SelTextColor=(R=255,G=255,B=255,A=255)
    m_BarColor=(R=71,G=71,B=71,A=180)
    m_ILabelX=30
    m_ILabelW=115
    m_IValueX=150
    m_IValueW=150
    m_ICheckW=20
    m_INameW=200
    m_IRowY=30
    m_IRowStep=18
    m_IRowH=18
}
