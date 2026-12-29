ZERO RPM OFF
============
Keeps the "Zero RPM" fan mode switched OFF on AMD Radeon graphics cards,
so the fans never stop. If AMD Software turns Zero RPM back on (after a
restart, a driver update or a settings reset), this switches it off again
within 2 minutes.

HOW TO USE
1. Unzip this folder anywhere.
2. Double-click "Install.bat".
   A small window tells you what it found on your graphics card.
3. That's it. It runs quietly in the background every 2 minutes while
   you are signed in to Windows. Nothing stays open.

"Check now.bat"  - checks immediately and shows the result.
"Uninstall.bat"  - removes it completely.

GOOD TO KNOW
- Windows may warn about an unknown publisher the first time
  (More info > Run anyway). The program is not signed.
- It needs AMD Software: Adrenalin Edition installed, Windows 10 or 11, 64-bit.
- It only touches the Zero RPM switch. Your fan curve and other tuning
  stay as they are. If Tuning is on an automatic preset, AMD may refuse the
  change; the result window then tells you to set Tuning to Manual once.
- Other fan tools (for example MSI Afterburner) can fight over fan
  settings. Close them if Zero RPM keeps coming back.
- A short history is kept in %LOCALAPPDATA%\ZeroRpmOff\log.txt
  (only when something was changed or went wrong).
- The source code is in the "source" folder.
