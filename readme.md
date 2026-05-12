Changelog from Doomenstein Alpha to Doomenstein Gold - Kenny Lee

MAJOR CHANGES
+ Added grayscaled height map and terrain map based on Minecraft textures (this should now generate a 100x100 3D map with height and textures based off of noise)
+ Players are now able to jump with pressing space; you can hold space to keep jumping
+ You have a game objective to kill all demons in the map (there are 50 scattered throughout the map)
	+ Upon clearing demons, you will have a top 10 "score" page that shows the time it took to kill all demons, and your kills and death stats (from left to right).
		+ This is sorted by how many deaths you acquired, followed by how many kills, followed by the time it took you to clear all demons (encourages flawless victory)
	+ Your score is persisted throughout the development of the game, stored in "Data/topscores.txt". Will be created in that directory if file does not exist
	+ If your score is top 10, your score will be shown in gold and white

OTHER NOTABLE CHANGES
* Added background images for Attraction Screen and Victory Screen
* Added Skybox (based on Minecraft skyboxes)
* Random death messages is shown every time you die
* A red damage tint will flash everytime you take damage (more red the lower your health drops)
* Added jump sound effect (randomizes pitch depending on speed)
* If you go out of the map and fall below the first z-tile layer, you die; that is not a bug, that is a feature
* Changed pistol fire cooldown to half of its original cooldown
* Plasma projectiles will no longer have an infinite lifespan (changed to 20 seconds to avoid memory issues)
* Added commands for the following
	* toggling sound effects and music
	* changing the player's fov
	* kill players and demons
* Added easter egg gamecode (hint: it may be an instrumental that I have sampled)

NOTE
* Treat this program like a single player game. Multiplayer is not supported at this time