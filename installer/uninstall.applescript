-- "Uninstall Spiral" app, installed in /Applications/Spiral by Spiral.pkg.
set homePath to POSIX path of (path to home folder)
try
	display dialog "Remove the Spiral plugin (AU and VST3) from this Mac?" & return & return & "Your own presets in ~/Library/Audio/Presets/Spiral are kept." buttons {"Cancel", "Uninstall"} default button "Uninstall" cancel button "Cancel" with title "Uninstall Spiral" with icon caution
on error number -128
	return
end try

try
	-- copies in your user Library, if any
	do shell script "rm -rf " & quoted form of (homePath & "Library/Audio/Plug-Ins/Components/Spiral.component") & " " & quoted form of (homePath & "Library/Audio/Plug-Ins/VST3/Spiral.vst3")
	-- copies installed by Spiral.pkg (asks for your Mac password)
	do shell script "rm -rf '/Library/Audio/Plug-Ins/Components/Spiral.component' '/Library/Audio/Plug-Ins/VST3/Spiral.vst3' '/Applications/Spiral'; pkgutil --forget com.marc.spiral.plugins >/dev/null 2>&1; killall -9 AudioComponentRegistrar >/dev/null 2>&1; exit 0" with administrator privileges
	display dialog "Spiral has been removed." & return & "Restart Ableton Live to refresh its plugin list." buttons {"OK"} default button "OK" with title "Uninstall Spiral"
on error errMsg number errNum
	if errNum is not -128 then display dialog "Spiral could not be removed: " & errMsg buttons {"OK"} default button "OK" with title "Uninstall Spiral" with icon stop
end try
