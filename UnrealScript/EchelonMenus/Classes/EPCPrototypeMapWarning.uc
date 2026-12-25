//=============================================================================
//  EPCPrototypeMapWarning.uc : Remembers which prototype levels have shown their warning
//  Created by Joshua
//=============================================================================
class EPCPrototypeMapWarning extends Object
    config(Enhanced)
    abstract;

var config bool bViewedPowerPlant;
var config bool bViewedSeveronickel;

// Returns true only the first time it is called for a level, any part counts
static function bool ShouldShow(string MapName)
{
    if (Left(MapName, 4) == "3_2_")
    {
        if (default.bViewedPowerPlant)
            return false;
        default.bViewedPowerPlant = true;
    }
    else
    {
        if (default.bViewedSeveronickel)
            return false;
        default.bViewedSeveronickel = true;
    }

    StaticSaveConfig();
    return true;
}
