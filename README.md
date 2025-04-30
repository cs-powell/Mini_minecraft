# Milestone 3:
## -- Christopher Powell -- Sky Box & Day/Night Cycle
### Explanation
I implemented the skybox and various aspects of procedural terrain generation[caves, biomes, etc.] (and a tiny bit of NPC placement using noise functions). Overall, the skybox depends quite heavily on the various uniform variables passed into it. In order to sync the skybox and Lambert shaders, it was most efficient to pass many of the variables in from mygl so that they remained consistent between the shaders rather than defining them locally. The sky is currently composed of a few different hard coded values. A subtle morning effect is presented by the morning color array mixed with the early day colors. 
<img width="1392" alt="Screenshot 2025-04-29 at 11 22 57 PM" src="https://github.com/user-attachments/assets/bb18a4e5-fae9-4078-8b09-10fa56e402e4" />

The early day colors quickly give way to the much brighter sky blue and aesthetically pleasing purple haze horizon (giving the world a kind of toon-esque feel, which we emphasized with our sun and moon being mostly bright and constant colors). 
<img width="1392" alt="Screenshot 2025-04-29 at 11 22 45 PM" src="https://github.com/user-attachments/assets/117b8a3c-d961-4b3d-81db-10c9a3b77a86" />

The evening gives way to night, which is then populated by the subtle fading in of many stars generated with Worley noise(which you only see once in a "blue" moon). 
<img width="1392" alt="Screenshot 2025-04-29 at 11 23 07 PM" src="https://github.com/user-attachments/assets/9e79d5bb-5042-4112-9a36-7b39e775a968" />

<img width="1392" alt="Screenshot 2025-04-29 at 11 23 12 PM" src="https://github.com/user-attachments/assets/50a14bde-e9a9-4396-afba-c05a63bea209" />

The day night cycle and skybox as a whole was a complex undertaking requiring quite an interesting blend of artistic aspects that had to be made convincing and immersive through careful and measured application of various heavy-hitting mathematical techniques.

### Difficulties

Overall, the sky was by far the most challenging aspect of the project to manipulate for the desired effects. Overall, the use of the ray casting method was difficult to understand at first, but over time, through trial and error, it became more apparent how I could leverage the technique to solve problems that required variation whilst retaining spatial consistency. Specifically, I noted that raycasting was a perfect basis for the stars, as it would allow the stars to stay relatively fixed in the sky and not follow the camera around. Sky blending also as quite difficult, as it required a lot of understanding regarding not only the built-in functions like mix, but also my own variables and transformations.

## QSound and Onscreen GUI -- Trini Feng
### Explanation
I first implemented sound effects through QSound. One sound effect is footsteps when the player is walking on the ground, which specifically checks that WASD keys are pressed while on a block that is not water. Another sound effect is water whenever the player is in water, which also only plays when the player is moving. This is done by checking if the velocity is above a certain threshold. Another sound effect is tied into our custom feature of "I hate this tree". This semester I played in the pit orchestra for Sunday in the Park with George, and I clipped the audio from one of our shows. This audio will play when typing "I hate ____" into the text GUI (part of the player info window), which also ties in with Zach's feature of making some entity, based on whatever the "I hate this ____" string names, fly up into the air.

I also implemented an onscreen GUI inventory feature. The GUI can be enabled or disabled by pressing "I" on the keyboard, which will pop up the hotbar inventory. Whenever a player destroys a block, that block will appear in the inventory - the inventory caps at 9 items, so if the inventory is full, destroying additional blocks will not add them to the inventory. The player can then select a block in their inventory to place. If the selected place in the inventory does not have an item and the player tries to place the block, it will not work. The player can select different GUI items through the Z and X keys (Z for left, X for right). I chose these keys to avoid conflicts with the arrow keys for changing camera position. I chose to have functionality where the player can still destroy and place blocks even when the inventory is not displaying as well - it's just that the player cannot see what block they have selected when the inventory is not displayed.

### Difficulties
The biggest difficulty in implementing the GUI was adding different shader programs and textures and integrating it with the other shader programs. I added two new textures for the GUI, one for the hotbar and one for the selected hotbar item. Because the GUI is supposed to be displayed in "screen space" rather than world space, it was difficult at first to figure out how to initialize the matrices to draw the GUI relative to the screen rather than the camera. I also had to create different shader programs for each part of the GUI (the hotbar, the inventory items, and the selected items), and I had to make sure that the correct textures were used with the GUI in contrast to the textures for the rest of the project.

## NPCS and I Hate this Tree -- Zach Rentala 
### Explanation
For my section, I completed NPCs/Entities as well as our custom feature "I hate this tree" where any object can be sent flying in the air after typing in "i hate this" alongside the name of the object. I first took all the physics handling in the player class and put it into a new entityphysics class which handles the physics for each object. Each object including Tree, Snail, and Snowman all inherit from this class. To draw NPCs I created a InstEntityManager class which inheirts from InstancedDrawable and controls the entities for each mob. It stores a vector of physic entities and their collision points. It also creates the VBO data, textures the model, and creates the offsets buffer to allow for instanced drawing. This structure allows for the total encapsulation of the CPU physics to be performed in the entityphysics class and the GPU side drawing to be done in the manager class which stores a single model and offsets it. Additionally, it allowed us to have terrain create all the positions for procedural generation and then those positions get inputted into the manager to create the actual entities. Finally, if entitiy is not within the radius of the player, it will not draw and will not calculate its physics. This helps optimize the code to run faster.

For the entities, I made sure that whenever they bounce into walls they will jump up in the air. The player also has this functionality. Additionally, I made them have AI where the snail follow you (but very slowly), by taking the difference in positions between the player and snail position, then finding the length of the difference which allows us to find the angle between the two using the dot product, and then moving and rotating the snail based on these values. For the snowman, I allowed them to wander by having them walk in one direction for a random time then pause for a random time, choose a new direction, and finally walk in that new direction.

The snail also has a custom texture.

I hate this tree was surprisingly tricky as it forced us to reconsider the organization of our code. Now every object in the game had to be compatible with the entityphysics objects, not just NPCs. To activate this feature, we check the text entered from Trini's GUI to see whether it matches "I hate this *object name." If it matches the name held in the entity manager, we toggle a isHated boolean in each of the entities which adds a value to the y component of the acceleration to make them fly in the air. You can also do this to yourself if you type in "I hate myself." This feature was inspired by the opening scene from Sunday in the Park with George.

### Difficulties
The largest difficulty we had was with the instanced rendering. Initially, I tried to make the entityphysics objects inherit from instanceddrawable and have all the vbo data be static variables. However, this quickly became unweildy and had to switch the manager structure we used. Another bug, was that the terrain texture wasn't drawing when we drew the entity textures. This was fixed by changing the divisor of the OffsetInstanced buffer to 0 and correctly binding the right textures to the right shader program.

# Milestone 2:
## Caves -- Christopher Powell
### Explanation
In order to implement caves, perlin noise was used as a basis. 3D Perlin noise based on the current x, y, and z, coordinate was used in order to create perlin noise.

I chose to use perlin noise in two variations, then multiplied by a scaling factor and divided by each other, in order to get caves that were cavernous, yet still had a large horizontal expanse. 

Filter's for water and lava were applied based on a checked performed for player position that allowed for the filter to be applied in the shader (based on the lambertian shader).
The movement speed and "swimming" were implemented in a collaboration between the expertise of the milestone 1 terrain team member and milestone 1 physics team member in order to scale the movement appropriately based on the block type. 

<img width="1392" alt="Screenshot 2025-04-18 at 6 39 02 PM" src="https://github.com/user-attachments/assets/b4b08380-d9ed-417c-a0df-052ba19084d9" />

### Difficulties
Difficulties were in large part understanding 3d perlin noise and sampling the correct values. Following that, it was mainly a matter of finding the right balance of scaling parameters to make the caves not to expansive, yet also not so narrow that a player could not fit.

## Multithreading -- Trini Feng
### Explanation
In this milestone, I implemented multithreading to more smoothly populate new blocks and generate VBO data. Most of this functionality took place in Terrain::addNewChunk(), which I called with every tick to expand new terrain generation zones and spawn new threads. First, we iterate through the 5x5 nearby zones (in both directions) and add chunks that need to be populated to a vector, while adding chunks that already exist but need re-generated VBO data to another vector.

The method then is separated into a few parts. First, the chunks that need to be populated each spawn a BlockTypeWorker thread that populates the chunk and its BlockTypes. These chunks are also added to the vector of chunks that need VBO data after completion. Second, the chunks that need VBO data each spawn a VBOWorker to create VBO data and add it to another vector of VBO data. Finally, we iterate through the VBO data vector in another method to buffer this VBO data to the GPU.

I chose to use QThreadPool, QRunnable, and QMutex as my basis for multithreading because Qt's built-in classes automatically deallocate each worker thread, so I would not have to handle this case by myself. I also chose to use a struct of VBO data as it would make it easier to iterate through when buffering the data to the GPU. Additionally, I added checks to the Terrain::draw() method to only draw a chunk when its VBO data was finally buffered.
### Difficulties
My main difficulty was understanding the flow of logic through the different vectors and outputs. At first, I wasn't sure which properties and data was being handled concurrently and how we should wait (or not wait) for threads to finish. This also made it difficult to handle the order of certain events, especially buffering to OpenGL. I also had some difficulty in refactoring methods that we used in Milestone 1.

## Texturing -- Zach Rentala 
### Explanation
In this milestone, I implemented texturing. First, I used the code from class to import the texture image and set up the sampler in the fragment shader. I then figured out how to pass in the UV coordinates instead of the colors for each fragment. I did so in my createVBOData function which, for each block, found the type of the block and determined the bottom left corner of the texture tile that correlates to that block. Then, for each vertex, I make its u v coordinate to be some combination of <u, v> and <u+1/16, v+1/16>. These get buffered into two separate index and PosUVNor buffers for opaque and transparent blocks. I use two different createVBOdata functions to make the boolean logic easier. In ShaderPointer's drawInterleaved, I make sure to flag if we are trying to render transparent or opaque objects to tell it what buffer to read from. In Terrain's draw call, I use two passes to draw the opaque blocks first then the transparent blocks after so the opaque blocks would be rendered underneath. We checked many isssues listed in the difficulties section to make sure the water would render correctly. Finally, to deal with texture animation, the z coordinate of the vec4 used to input UV values was used as a binary flag to indicate whether the texture should be animated. If so, a u coordinate offset was added to the u coord of the fragment which changed over time and circled back onto itself using the mod function to look like continuously running water or lava.

### Difficulties
My only difficulty with this section was correctly rendering the water such that it only drew faces if the neighbor block is EMPTY. Originally, the borders of the chunks were visible because the water would render the faces since it did not detect the edge in the neighbor chunk. Initially, I checked whether the chunk neighbor existed and if so, it did not render it. This got rid of the borders, but would not render it if we are at the edge of our world. I then checked whether the neighboring block in the neighbor chunk was water and if so do not render the face. This seemed to have solved the issue.



# Milestone 1:

## Procedural Terrain -- Christopher Powell 
### Explanation
I implemented procedural terrain through the liberal use of fractal brownian motion in different configurations and scaling factors. Grassy lands can exist between 128 and 148 blocks, whilst mountainous regions extend from 128 to 228 blocks, with the blocks between 200 and the top of our biome(228) being snow blocks as instructed in the homework description.


The terrain we aimed to create for our milestone 1 showcase reflects grassy archipelagoes and mountain ranges, and I found that layered fractal brownian motion produced the best representation of that landscape. Our biomes have large footprints but fairly short transitions between them and a substantial difference in average biomes heights to simulate mountains with steep upslopes. An example image is included below. For the purposes of this showcase image, different biomes occur frequently(so they fit on a single 256 by 256 area), but biomes can easily be expanded in footprint through the alteration of our scaling factors for our biomeblender.
<img width="1392" alt="Screenshot 2025-04-08 at 12 45 57 AM" src="https://github.com/user-attachments/assets/f85026dd-4ba0-4427-921c-95a8f25f80bc" />

### Difficulties
Difficulties I encountered included the placement of the blocks in a chunk (global vs local space) and understanding how to appropriately scale the biomes to avoid situations like.......these: 
<div display="inline-block">
<img float="left" width="40%" alt="Screenshot 2025-04-07 at 6 30 12 PM" src="https://github.com/user-attachments/assets/82e6e8e8-4dd0-4265-9072-1b9d1e8444cf" /> 
<img float="left" width="50%" alt="Screenshot 2025-04-07 at 11 51 19 PM" src="https://github.com/user-attachments/assets/67530da5-ad96-445a-8bdd-ac52cc04b4b5" />
</div>

## Efficient Chunking -- Trini Feng 
### Explanation
I implemented efficient terrain rendering through chunking. I did this by implementing methods in the Chunk class that would create and buffer its VBO data, checking each block to draw faces that were on the intersection of an empty and filled block (two filled blocks next to each other would not be seen, so they were not drawn). For this method, to efficiently check the neighbors of each block, I created a struct of each cardinal direction we were checking (a total of 6) and vertex position data constructed from these directions. I then iterated over this struct. For each neighbor, if the block was either on the border of the chunk or had a neighbor that was empty, I would push data onto the interleaved vertex data buffer and the index buffer. After finishing this process for each block in the chunk, I buffered the data in. From there, I made a new method in the ShaderProgram to draw from an interleaved VBO and refactored code in Terrain to draw by chunks rather than by each block. I also decided to draw the blocks with a Lambert shader because these were not instanced drawable objects and I preferred to have the Lambertian shading for the blocks.
### Difficulties
The most difficult part was refactoring Terrain to make it suitable for drawing by chunks rather than the instanced blocks that we started with. I wasn't sure what variables would still be necessary to use in Terrain, such as the boolean variable that tracked if VBOs needed to be updated, which caused the rendering not to draw if kept. I also struggled with understanding indices for triangulation and how an interleaved VBO would be parsed.

## Game Engine Tick Function and Player Physics -- Zach Rentala 
### Explanation
I implemented player physics, camera motion, and gamer enginer tick function. For the camera, I used the center mouse function and found the difference between the current mouse position and the center position. Then I multiplied that difference with sensitivity and returned the pitch and yaw to rotate the camera. For player locomotion, I took into the keyboard inputs and multiplied the corresponding vector the player moves along with a speed member variable and stored that into a member acceleration function. Acceleration is then multiplied by dT to get velocity which is multiplied by dT to get the new position.

For each component of the new position vector, I grid march a ray from the 12 origin points of character's collision mesh. For each component, I found the min collision distance and replaced the new position vector's component to that. If the bottom layer of the mesh collides with the ground, I update that we are on the ground.

Finally, for jump, I implemented a Mario-like hold-space-bar-for-variable-height jumping mechanism for better game feel. This was done by detecting when the player is on the ground and holding the space bar to begin the jump, then setting a timer that limits how long the player accelerates upwards. When the player reaches the peak of the jump, the game goes into hang time where the player's gravity is weakened so it feels more natural.

### Difficulties
The primary difficulty for me was implementing collision detection because I misinterpreted the lectures and would break whenever a collision is deteceted instead of letting the for loop run and getting the min distance. Because of this, my character would erroneously collide with empty blocks and was 1 block too high.
