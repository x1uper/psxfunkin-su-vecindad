/*
  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include "vecindad.h"

#include "psx/archive.h"
#include "psx/mem.h"

//Stage background structure
typedef struct
{
	//Stage background base structure
	StageBack back;
	
	//Textures
	Gfx_Tex tex_back0; //Vecindad background

	//Kept in memory so the scene can change during the song without disc access
	IO_Data arc_back;
	IO_Data tim[2]; //0: courtyard, 1: POV scene
	u8 scene;
} Back_Vecindad;

//Stage functions
void Back_Vecindad_Tick(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	
	//Scene changed by an event (XD)? Reload the background art into the same VRAM slot
	if (stage.event_scene != this->scene && stage.event_scene < 2)
	{
		this->scene = stage.event_scene;
		Gfx_LoadTex(&this->tex_back0, this->tim[this->scene], 0);
	}
}

void Back_Vecindad_DrawBG(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	
	//Slow parallax so the whole picture always covers the screen
	fixed_t fx = stage.camera.x / 2;
	fixed_t fy = stage.camera.y / 2;
	
	//The texture is 256x192, drawn at ~2x
	RECT bg_src = {0, 0, 255, 191};
	RECT_FIXED bg_dst = {
		FIXED_DEC(-260,1) - fx,
		FIXED_DEC(-210,1) - fy,
		FIXED_DEC(520,1),
		FIXED_DEC(390,1)
	};
	
	Stage_DrawTex(&this->tex_back0, &bg_src, &bg_dst, stage.camera.bzoom);
}

void Back_Vecindad_Free(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	
	//Free structure
	Mem_Free(this->arc_back);
	Mem_Free(this);
}

StageBack *Back_Vecindad_New(void)
{
	//Allocate background structure
	Back_Vecindad *this = (Back_Vecindad*)Mem_Alloc(sizeof(Back_Vecindad));
	if (this == NULL)
		return NULL;
	
	//Set background functions
	this->back.tick = Back_Vecindad_Tick;
	this->back.draw_fg = NULL;
	this->back.draw_md = NULL;
	this->back.draw_bg = Back_Vecindad_DrawBG;
	this->back.free = Back_Vecindad_Free;
	
	//Load background textures
	this->arc_back = IO_Read("\\WEEK2\\BACK.ARC;1");
	this->tim[0] = Archive_Find(this->arc_back, "back0.tim");
	this->tim[1] = Archive_Find(this->arc_back, "back1.tim");
	this->scene = 0;
	Gfx_LoadTex(&this->tex_back0, this->tim[0], 0);
	
	return (StageBack*)this;
}
