# From the controllers to the game's actions

The HD version does not ask for buttons. Its own code asks for actions by name ("LockOn", "AimPivot"), and a file in the game's content (`InputMap_game.binput`) says what each action is made of. Older code still sees a Wii Remote, which is put together from the same actions. Names in the source are ours, names in quotes are from the file.

| Source | What it is |
|---|---|
| `src/m_Do/m_Do_hd_input.cpp` | the controllers: GamePad (`VPADRead`), Wii U Pro Controller and Wii Remote (`KPADReadEx`) |
| `src/d/d_hd_controller.cpp` | which controllers are in use, alone or together |
| `src/d/d_input_map.cpp` | the map: controller, file, contexts, one step for each frame |
| `src/d/d_input_table.cpp` | the file: its lists, and how its indices become pointers |
| `src/d/d_input_value.cpp` | the calculations and comparisons |
| `src/d/d_input_action.cpp` | an action |
| `src/m_Do/m_Do_hd_kpad.cpp` | the Wii Remote for the older code (actions "KPAD...") |

A port has to replace the first file, or only the calls of the console in it. Everything after it works with plain numbers.

## What is read
- 18 buttons with the same numbers on every controller. The touch of the GamePad's screen is one of them, as is the Wii Remote pointing at the screen.
- Ten axes: two sticks, acceleration, acceleration of the Nunchuk, turning speed, angle, pointer (-1 to 1 on both axes, from the touch screen or the remote), and the three directions of the GamePad in space. Axes that a controller does not have are 0.
- A controller gives several samples in one frame. Each of them runs through the whole chain with its share of the time.

## One frame
1. `dInputMap_updateAll` asks each controller once and forgets the changes ("just pressed", "just let go") of the last frame.
2. For each sample: buttons and axes, then the calculations, the comparisons and the actions of the contexts that work, then the switches.
3. The first change of an action stays for the whole frame. What happens in a later sample is remembered and shown in the next frame, so a very short press is not lost.

**Contexts** ("InGame", "Fishing", "Hawkeye", "MenuGeneric") are a stack. The game enters and leaves them. The actions of the entered contexts work from the top down to the first exclusive one. An action that stops working counts as not held, and is not reported as let go.

**Layouts**: a button or a stick can be another one for each of three layouts: 0 GamePad alone or all controllers, 1 Pro Controller with the GamePad, 2 Wii Remote.

**Switches** are buttons that the game itself holds down ("Left Stick Aim", "FishingRod", the buttons on the touch screen), so that the file can react to them. **Factors** are what the options change: "CameraControl" and "SwimInvert" (1 or -1 for each axis), "CameraMotionControl" (2, or 0 for off).

## Calculations and comparisons
A calculation has up to three operands and gives one, two or three numbers: sum, product, difference, change since the last step, speed, choice by a button, length, combining axes. These shape a stick:

| Operation | What it does |
|---|---|
| cut | 0 inside the border, unchanged outside: it jumps at the border |
| dead zone | 0 inside the border, from there on evenly up to 1; for each axis or, with two axes, for an ellipse |
| snap | nearly level or nearly upright becomes exactly that; the directions between are spread out |
| power | bends the curve and keeps the direction |

A comparison works like a button: greater, less, and, or. Two kinds have a memory: on when both sides are on, off only when both are off, or when the first is off.

## Thresholds
- The sticks have no dead zone in the game's own code or its file: what the console's library gives is used as it is. The cut and dead zone operations exist, the file does not use them. `daAlink_c` and the menus have limits of their own.
- Stick as direction buttons in menus and maps: 0.9 on the axis.
- For the older code the pointer is gone once a touch lasts longer than 1.5 seconds.
- Wii Remote: a swing for the sword is a total acceleration about 3.5 away from rest, the Nunchuk needs 3.5 for the spin attack (first axis) and for the shield bash (third axis). Casting the fishing rod needs 2.8.

## Camera and aiming
The camera takes the right stick. While "Left Stick Aim" is on, both sticks are added, at most to length 1, and the player does not move; holding ZL ends that, then the right stick aims alone and the left one moves. With the Hawkeye only the left stick counts.

1. The factor of the option turns the axes around.
2. The effect grows from 0 to full in about 0.27 seconds after the stick leaves the middle.
3. Only for the camera: snap to level within 22.5 degrees, then the power 0.8, then a factor of about 0.9 for each axis.

Aiming ("AimPivot") takes the stick after step 2 and adds the turning speed of the GamePad: turning around the upright and around the long axis both give left and right, tilting gives up and down. The factors are 4.0 and 3.5, times "CameraMotionControl". So motion aiming is a speed that is added to the stick's and no absolute direction. There is no smoothing and no threshold for it, and the Wii Remote's layout has none of it.

`daAlink_c` multiplies the sum with 600 (left and right) and 400 (up and down) and adds it to the angles in each frame, less with the Hawkeye's zoom. It ignores both while the lock-on button is held; then, and with down on the direction pad, the view goes back to level by the factor 1.4 for each frame. The pointer ("AimCursor") is always the middle of the screen with the GamePad.
