# Milestone 1:

## Procedural Terrain -- Christopher Powell 
### Explanation
I implemented procedural terrain through the liberal use of fractal brownian motion in different configurations and scaling factors. Grassy lands can exist between 128 and 148 blocks, whilst mountainous regions extend from 128 to 228 blocks, with the blocks between 200 and the top of our biome(228) being snow blocks as instructed in the homework description.


The terrain we aimed to create for our milestone 1 showcase reflects grassy archipelagoes and mountain ranges, and I found that layered fractal brownian motion produced the best representation of that landscape. Our biomes have large footprints but fairly short transitions between them and a substantial difference in average biomes heights to simulate mountains with steep upslopes. An example image is included below. For the purposes of this showcase image, different biomes occur frequently(so they fit on a single 512 by 512 area), but biomes can easily be expanded in footprint through the alteration of our scaling factors for our biomeblender.
<img width="1392" alt="Screenshot 2025-04-08 at 12 45 57 AM" src="https://github.com/user-attachments/assets/f85026dd-4ba0-4427-921c-95a8f25f80bc" />

### Difficulties
Difficulties I encountered included the placement of the blocks in a chunk (global vs local space) and understanding how to appropriately scale the biomes to avoid situations like.......these: 
<div display="inline-block">
<img float="left" width="40%" alt="Screenshot 2025-04-07 at 6 30 12 PM" src="https://github.com/user-attachments/assets/82e6e8e8-4dd0-4265-9072-1b9d1e8444cf" /> 
<img float="left" width="50%" alt="Screenshot 2025-04-07 at 11 51 19 PM" src="https://github.com/user-attachments/assets/67530da5-ad96-445a-8bdd-ac52cc04b4b5" />
</div>

## Efficient Chunking -- Trini Feng 
### Explanation
### Difficulties


## Game Engine Tick Function and Player Physics -- Zach Rentala 
### Explanation
### Difficulties
