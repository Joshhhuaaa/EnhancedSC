@echo off

:: Create Inc folders if they don't exist
if not exist .\Core\Inc\ mkdir .\Core\Inc
if not exist .\Echelon\Inc\ mkdir .\Echelon\Inc
if not exist .\EchelonCharacter\Inc\ mkdir .\EchelonCharacter\Inc
if not exist .\EchelonEffect\Inc\ mkdir .\EchelonEffect\Inc
if not exist .\EchelonGameObject\Inc\ mkdir .\EchelonGameObject\Inc
if not exist .\EchelonHUD\Inc\ mkdir .\EchelonHUD\Inc
if not exist .\EchelonIngredient\Inc\ mkdir .\EchelonIngredient\Inc
if not exist .\EchelonMenus\Inc\ mkdir .\EchelonMenus\Inc
if not exist .\EchelonPattern\Inc\ mkdir .\EchelonPattern\Inc
if not exist .\Editor\Inc\ mkdir .\Editor\Inc
if not exist .\Engine\Inc\ mkdir .\Engine\Inc
if not exist .\UDebugMenu\Inc\ mkdir .\UDebugMenu\Inc
if not exist .\UWindow\Inc\ mkdir .\UWindow\Inc

del ".\System\Echelon.u"
del ".\System\EchelonIngredient.u"
del ".\System\EchelonCharacter.u"
del ".\System\EchelonGameObject.u"
del ".\System\EchelonHUD.u"
del ".\System\EchelonPattern.u"
del ".\System\EchelonMenus.u"
del ".\System\Editor.u"
del ".\System\Engine.u"
del ".\System\UWindow.u"

:: Not needed yet, currently using v1.3
:: del ".\System\Core.u"
:: del ".\System\EchelonEffect.u"
:: del ".\System\UDebugMenu.u"

echo Compiling scripts for Enhanced SC

:: UCC's TrueType font import only sees fonts registered with Windows
powershell -NoProfile -Command "Add-Type -Name G -Namespace F -MemberDefinition '[DllImport(\"gdi32.dll\", CharSet=CharSet.Unicode)] public static extern int AddFontResourceW(string f);'; Get-ChildItem '.\Textures\Font\*.ttf' | ForEach-Object { [void][F.G]::AddFontResourceW($_.FullName) }"

cd .\System\
UCC.exe make -nobind -silent
cd ..

powershell -NoProfile -Command "Add-Type -Name G -Namespace F -MemberDefinition '[DllImport(\"gdi32.dll\", CharSet=CharSet.Unicode)] public static extern bool RemoveFontResourceW(string f);'; Get-ChildItem '.\Textures\Font\*.ttf' | ForEach-Object { [void][F.G]::RemoveFontResourceW($_.FullName) }"

echo Finished compiling Enhanced SC

PAUSE