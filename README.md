# PERIGEE (internal codename)

Elite Dangerous-feel cockpit space sim using mike's HELION art asset sheets
as visual basis. Release title later. Clean-room: mechanics/HUD principles
reimplemented, original names/art/lore.

Target: HP EliteBook 8460p (i5-2410M, HD 3000, 1366x768), C++17/SDL2/OpenGL cel.

## v0.0.0.10
Cockpit + HUD (radar disc, pips SYS/ENG/WEP, throttle/blue zone, heat/fuel,
target panel, compass), Aster starter ship, weak-yaw flight (mouse pitch/roll,
A/D yaw, Q/E strafe, R/F vertical, W/S throttle, Tab boost, Z FA on/off),
rotating Cinder Ring station, mailslot (green right), Pad 7 landing, docked
services shell, directional planet/star/nebula sky, traffic + asteroid field,
procedural engine/UI audio, F1 help, F10 settings.

Design: DESIGN.md  Roadmap: ROADMAP.md  Harness: HARNESS.md

## Run
    chmod +x run.sh install.sh scripts/elitebook_harness.sh
    ./run.sh
Note: snapshot pushes do not carry executable bits; chmod once after clone.
Also: git config core.fileMode false  (prevents chmod blocking pulls)


## v0.0.0.2
Feel polish: rotational correction, speed/landing warnings, boost FOV/shake, external zoom, target cycling. (v0.0.0.1 = v0.0.0.10.)
