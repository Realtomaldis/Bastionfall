# Blackthorn Hollow music and effects

Original Bastionfall compositions and synthesized effects, generated for this project. No sampled recordings or third-party audio libraries are embedded. Source WAVs are 32 kHz signed 16-bit PCM. The launcher imports missing assets into /Game/BlackthornAudio before opening the selected level. Existing imports are preserved. Reimport manually in Unreal if you edit a WAV.

Lanterns carries the title and peaceful village in 6/8. AshMarch recasts its melody in 4/4 during active waves. Both stereo masters wrap the room tails through the loop boundary. The 25 mono cues cover the buildings, transactions, roster, recruit movement and attacks, masonry damage and defeat.

In Play, listen through the title loop, enter Endless and wait for the countdown. Check the crossfade on the first spawn and after a wave clears. Compare successes and refusals in each shop. Walk away from a patrol to check falloff. In command view check that a hit on the Bastion is audible and that defeat stops the score.

Ten additional mono cues are synthesised by [combat_audio.py](../Tools/Blackthorn/combat_audio.py) using Python's standard library. Sweep and Lunge accompany attack motion. Buckler, Ring, Rivet, Crush and Fletch distinguish blocks, parries or counters, armour, heavy blows and arrow impacts. Kindle and Cinder are paired Wisp release and impact cues. Alarm rings at each muster. Running the generator rewrites those ten WAVs. No external samples or attribution are required.
