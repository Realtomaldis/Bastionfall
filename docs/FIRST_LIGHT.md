# First Light

Choose **Story Mode** on the initial solo Harvest title screen. [Play-FirstLight.ps1](../Tools/Play-FirstLight.ps1) opens the same level directly using the built Unreal Editor game module. Press Enter during playback to skip. After the handoff use WASD and mouse, Tab for the command camera and P for the menu. **Main menu** returns to Harvest.

## Opening shot and handoff

The 90-second movie in `Content/Movies/FirstLight.mp4` is Bastionfall's First Light Cut 03, rendered from the project's Blender scene at 24 fps. It uses the local Footman and Waxbound gameplay animations, the Hollow resident poses, original game models and the game's soundtrack. This is a rendered use of the installed character motion. No raw third-party clips are included in the movie or the ruins.

The new level `/Game/BlackthornHollow_Story/L_FirstLight` is based on Harvest. The 18 residential, workshop and chapel sites and the Bastion use broken walls, individual timbers, debris and embers. The gate remains passable. Persistent ash fog has a lower opacity limit in command view to keep the terrain readable. The final camera in metres is (29.60, -2.63, 1.68), pointing at (7, -0.6, 2.6). The cinematic changes screen handedness to match the original Harvest layout. Multiply world coordinates by 100 to land at (2960, -263, 168) in centimetres without reversing the map. The normal player capsule settles on the road under the film. Its spring arm compensates for the paving height so the camera matches the final eye position. The 20 mm lens on a 36 mm gate gives a horizontal field of view of 83.97 degrees.

The running game renders the ruins behind the letterbox. The transition releases the normal player controls on end of media or skip. The original Harvest and Endless maps remain intact. This opening ends in free exploration of the ruins.

## Chapter I - From the Ashes / The Silence

After playback or skip, the first-person HUD stays clear for 150 seconds. The gold objective fades in at five seconds. Walk close to the sword on the right beside the roadside rubble to retrieve it. The search currently ends in free exploration.

FarCries, Winded and Rook are original synthesized effects generated with Tools/Blackthorn/silence.py. Run the existing import_audio.py Unreal import on a new checkout for these and the rest of the original audio.
