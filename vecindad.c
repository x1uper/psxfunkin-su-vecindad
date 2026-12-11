/*
  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include "vecindad.h"

#include "psx/archive.h"
#include "psx/mem.h"

//Scene timeline, in chart steps (same moments as the original script.lua / XD / Change Character events)
#define VEC_POV_START     640 //Switch to the POV view: Chavo2 close-up, BF hidden
#define VEC_POV_END       895 //Back to the courtyard
#define VEC_BARS_START    895 //Cinematic bars slide in
#define VEC_BARS_END     1439 //Cinematic bars slide out
#define VEC_BLACK_START  1954 //Game view goes black (end of the song)

#define VEC_ASUSTADO_START 896  //BF -> BF Asustado
#define VEC_ASUSTADO_END  1439  //BF Asustado -> BF
#define VEC_GF_START       895  //GF becomes visible (it is hidden before this)
#define VEC_QUICO_START   1764  //GF -> Quico (mami animation, then Quico down)
#define VEC_TOMA_START    1759  //Chavo -> Chavo Toma
#define VEC_TOMA_END      1776  //Chavo Toma -> Chavo

//Opponent health icon / bar colour is Quico's ("ChavoQ") inside these step ranges
static const s16 vec_quico_icon[][2] = {
	{ 899, 1440}, {1504, 1568}, {1580, 1596}, {1610, 1628}, {1644, 1660},
	{1703, 1712}, {1719, 1728}, {1735, 1744}, {1751, 1759}, {1776, 1782},
};
#define VEC_QUICO_HEALTH_I  8          //Icon index in hud1 (x152,y76)
#define VEC_QUICO_HEALTH_B  0xE9F07D

//Feature switches (set to 0 to disable a part, e.g. if the PS1 runs out of RAM)
#define VEC_BAR_H          20 //Cinematic bar height in pixels (0 = no bars)
#define VEC_BAR_SLIDE      12 //Steps the bars take to slide in / out
#define VEC_FLASH_STEPS    18 //Steps a white flash takes to fade out
#define VEC_FLASH_MAX     200 //Peak flash brightness (0-255)

#define VEC_HIDE_BF         1 //Move BF off screen during the POV
#define VEC_CHAVO2          1 //Chavo -> Chavo2 close-up during the POV      (CHAVO2.CHR/ARC)
#define VEC_ASUSTADO        1 //BF -> BF Asustado                            (ASUSTADO.CHR/ARC)
#define VEC_TOMA            1 //Chavo -> Chavo Toma                          (TOMA.CHR/ARC)
#define VEC_GF              1 //GF (GFCHAVO.CHR) then Quico (QUICO.CHR)      (+ GF.ARC)
#define VEC_QUICO_ICON      1 //"ChavoQ" icon / bar colour changes
#define VEC_FREE_UNUSED     1 //Free characters that will not be used again (saves RAM)

#define VEC_BF_OFFSET FIXED_DEC(1200,1)

//GF / Quico position (original: x -340, y 400, left of Chavo)
#define VEC_GF_X     FIXED_DEC(-166,1)
#define VEC_GFCHAVO_Y FIXED_DEC(80,1)
#define VEC_QUICO_Y   FIXED_DEC(100,1)

//White flashes happen at these steps
static const s32 vec_flash_steps[] = {640, 895, 1439};

//Character roles
enum { OPP_CHAVO, OPP_CHAVO2, OPP_TOMA, OPP_MAX };
enum { PLR_LUIGI, PLR_ASUSTADO, PLR_MAX };
enum { GF_NONE, GF_CHAVO, GF_QUICO, GF_MAX };

//Stage background structure
typedef struct
{
	//Stage background base structure
	StageBack back;
	
	//Textures (both backgrounds share the same VRAM slot, the POV one is re-uploaded on demand)
	IO_Data arc_back;
	Gfx_Tex tex_back0;
	
	//Scene state
	u8 pov;         //0 = courtyard, 1 = POV
	u8 bf_hidden;   //BF currently moved off screen
	u8 started;     //Stage characters have been captured
	u8 cur_opp, cur_plr, cur_gf;
	
	//Every character is kept in RAM so no CD read happens during the song (it would cut the XA audio)
	Character *opp[OPP_MAX];
	Character *plr[PLR_MAX];
	Character *gf[GF_MAX];
	
	//BF camera focus saved while the POV camera is locked
	fixed_t bf_focus_x, bf_focus_y, bf_focus_zoom;
} Back_Vecindad;

//Character helpers
static void Back_Vecindad_Retire(Character **slot)
{
	#if VEC_FREE_UNUSED
		if (*slot != NULL && *slot != stage.opponent && *slot != stage.player && *slot != stage.gf)
		{
			Character_Free(*slot);
			*slot = NULL;
		}
	#else
		(void)slot;
	#endif
}

static void Back_Vecindad_SetOpponent(Character *ch)
{
	Character *old = stage.opponent;
	if (old == NULL || ch == NULL || old == ch)
		return;
	
	//Same spot, fresh idle
	ch->x = old->x;
	ch->y = old->y;
	ch->set_anim(ch, CharAnim_Idle);
	
	stage.opponent = ch;
	for (u8 i = 0; i < 2; i++)
		if (stage.player_state[i].character == old)
			stage.player_state[i].character = ch;
}

static void Back_Vecindad_SetPlayer(Character *ch)
{
	Character *old = stage.player;
	if (old == NULL || ch == NULL || old == ch)
		return;
	
	//Same spot, keep the held buttons
	ch->x = old->x;
	ch->y = old->y;
	ch->pad_held = old->pad_held;
	ch->set_anim(ch, CharAnim_Idle);
	
	stage.player = ch;
	for (u8 i = 0; i < 2; i++)
		if (stage.player_state[i].character == old)
			stage.player_state[i].character = ch;
}

static void Back_Vecindad_HideBF(Back_Vecindad *this, boolean hide)
{
	#if VEC_HIDE_BF
		if (stage.player == NULL || this->bf_hidden == hide)
			return;
		
		if (hide)
		{
			//Slide BF off screen and remember where the camera was looking at
			this->bf_focus_x = stage.player->focus_x;
			this->bf_focus_y = stage.player->focus_y;
			this->bf_focus_zoom = stage.player->focus_zoom;
			stage.player->x += VEC_BF_OFFSET;
		}
		else
		{
			stage.player->x -= VEC_BF_OFFSET;
			stage.player->focus_x = this->bf_focus_x;
			stage.player->focus_y = this->bf_focus_y;
			stage.player->focus_zoom = this->bf_focus_zoom;
		}
		this->bf_hidden = hide;
	#else
		(void)this;
		(void)hide;
	#endif
}

//Stage functions
void Back_Vecindad_Tick(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	s32 step = stage.song_step;
	
	//The stage characters are loaded after the background, so grab them on the first tick
	if (!this->started)
	{
		this->started = 1;
		this->opp[OPP_CHAVO] = stage.opponent;
		this->plr[PLR_LUIGI] = stage.player;
	}
	
	//Which scene should be showing
	u8 pov = (step >= VEC_POV_START && step < VEC_POV_END) ? 1 : 0;
	
	if (pov != this->pov)
	{
		this->pov = pov;
		
		//Swap the background texture (same VRAM slot, so just upload the other one)
		Gfx_LoadTex(&this->tex_back0, Archive_Find(this->arc_back, pov ? "back1.tim" : "back0.tim"), 0);
		
		//BF is not visible in the POV
		Back_Vecindad_HideBF(this, pov);
	}
	
	//Opponent body: Chavo, Chavo2 (POV) or Chavo Toma
	u8 want_opp = OPP_CHAVO;
	#if VEC_CHAVO2
		if (pov)
			want_opp = OPP_CHAVO2;
	#endif
	#if VEC_TOMA
		if (!pov && step >= VEC_TOMA_START && step < VEC_TOMA_END)
			want_opp = OPP_TOMA;
	#endif
	if (this->opp[want_opp] == NULL)
		want_opp = OPP_CHAVO;
	
	if (want_opp != this->cur_opp)
	{
		u8 from = this->cur_opp;
		Back_Vecindad_SetOpponent(this->opp[want_opp]);
		this->cur_opp = want_opp;
		
		//Chavo Toma plays his drinking animation as soon as he shows up
		if (want_opp == OPP_TOMA)
			stage.opponent->set_anim(stage.opponent, CharAnim_Special1);
		
		//Chavo2 and Chavo Toma are not needed again
		if (from != OPP_CHAVO)
			Back_Vecindad_Retire(&this->opp[from]);
	}
	
	//Player: BF or BF Asustado
	u8 want_plr = PLR_LUIGI;
	#if VEC_ASUSTADO
		if (step >= VEC_ASUSTADO_START && step < VEC_ASUSTADO_END)
			want_plr = PLR_ASUSTADO;
	#endif
	if (this->plr[want_plr] == NULL)
		want_plr = PLR_LUIGI;
	
	if (want_plr != this->cur_plr)
	{
		u8 from = this->cur_plr;
		Back_Vecindad_SetPlayer(this->plr[want_plr]);
		this->cur_plr = want_plr;
		
		if (from != PLR_LUIGI)
			Back_Vecindad_Retire(&this->plr[from]);
	}
	
	//Girlfriend: hidden, then GF, then Quico
	#if VEC_GF
		u8 want_gf = GF_NONE;
		if (step >= VEC_QUICO_START)
			want_gf = GF_QUICO;
		else if (step >= VEC_GF_START)
			want_gf = GF_CHAVO;
		if (this->gf[want_gf] == NULL)
			want_gf = this->cur_gf;
		
		if (want_gf != this->cur_gf)
		{
			u8 from = this->cur_gf;
			Character *ch = this->gf[want_gf];
			
			ch->x = VEC_GF_X;
			ch->y = (want_gf == GF_QUICO) ? VEC_QUICO_Y : VEC_GFCHAVO_Y;
			ch->set_anim(ch, CharAnim_Idle);
			if (want_gf == GF_QUICO)
				ch->set_anim(ch, CharAnim_Special1); //Mami animation, then he stays down
			
			stage.gf = ch;
			this->cur_gf = want_gf;
			Back_Vecindad_Retire(&this->gf[from]);
		}
	#endif
	
	//Opponent icon / bar colour ("ChavoQ" is Chavo with Quico's icon)
	#if VEC_QUICO_ICON
		if (stage.opponent != NULL && stage.opponent->file != NULL)
		{
			u8 quico = 0;
			for (u8 i = 0; i < (sizeof(vec_quico_icon) / sizeof(vec_quico_icon[0])); i++)
				if (step >= vec_quico_icon[i][0] && step < vec_quico_icon[i][1])
					quico = 1;
			
			if (quico)
			{
				stage.opponent->health_i = VEC_QUICO_HEALTH_I;
				stage.opponent->health_b = VEC_QUICO_HEALTH_B;
			}
			else
			{
				stage.opponent->health_i = stage.opponent->file->health_i;
				stage.opponent->health_b = stage.opponent->file->health_b;
			}
		}
	#endif
	
	#if VEC_HIDE_BF
		//Lock the camera on the opponent while the POV is on, whoever the section focuses
		if (pov && this->bf_hidden && stage.player != NULL && stage.opponent != NULL)
		{
			stage.player->focus_x = (stage.opponent->x + stage.opponent->focus_x) - stage.player->x;
			stage.player->focus_y = (stage.opponent->y + stage.opponent->focus_y) - stage.player->y;
			stage.player->focus_zoom = stage.opponent->focus_zoom;
		}
	#endif
}

void Back_Vecindad_DrawFG(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	s32 step = stage.song_step;
	
	static const RECT bg_src = {0, 0, 255, 191};
	static const RECT screen = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
	
	//White flashes
	for (u8 i = 0; i < (sizeof(vec_flash_steps) / sizeof(vec_flash_steps[0])); i++)
	{
		s32 d = step - vec_flash_steps[i];
		if (d >= 0 && d < VEC_FLASH_STEPS)
		{
			u8 col = ((VEC_FLASH_STEPS - d) * VEC_FLASH_MAX) / VEC_FLASH_STEPS;
			Gfx_BlendRect(&screen, col, col, col, 1);
			break;
		}
	}
	
	//Cinematic bars (slide in at VEC_BARS_START, slide out at VEC_BARS_END)
	#if VEC_BAR_H > 0
		s32 amt;
		if (step < VEC_BARS_START)
			amt = 0;
		else if (step < VEC_BARS_END)
			amt = step - VEC_BARS_START;
		else
			amt = VEC_BAR_SLIDE - (step - VEC_BARS_END);
		if (amt > VEC_BAR_SLIDE)
			amt = VEC_BAR_SLIDE;
		
		if (amt > 0)
		{
			s16 h = (VEC_BAR_H * amt) / VEC_BAR_SLIDE;
			RECT bar_top = {0, 0, SCREEN_WIDTH, h};
			RECT bar_bot = {0, SCREEN_HEIGHT - h, SCREEN_WIDTH, h};
			Gfx_DrawTexCol(&this->tex_back0, &bg_src, &bar_top, 0, 0, 0);
			Gfx_DrawTexCol(&this->tex_back0, &bg_src, &bar_bot, 0, 0, 0);
		}
	#endif
	
	//End of song: game view hidden
	if (step >= VEC_BLACK_START)
		Gfx_DrawTexCol(&this->tex_back0, &bg_src, &screen, 0, 0, 0);
}

void Back_Vecindad_DrawBG(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	
	//The texture is 256x192 (4:3)
	RECT bg_src = {0, 0, 255, 191};
	RECT_FIXED bg_dst;
	
	if (this->pov)
	{
		//POV close-up: fixed, covers the whole screen
		bg_dst.x = FIXED_DEC(-200 - SCREEN_WIDEADD2,1);
		bg_dst.y = FIXED_DEC(-150,1);
		bg_dst.w = FIXED_DEC(400 + SCREEN_WIDEADD,1);
		bg_dst.h = FIXED_DEC(300,1);
	}
	else
	{
		//Courtyard, zoomed out from the BF poster (left) to door 14 and the plant (right).
		//Slow parallax, and big enough to cover the screen with either camera position.
		fixed_t fx = stage.camera.x / 2;
		fixed_t fy = stage.camera.y / 2;
		bg_dst.x = FIXED_DEC(-180 - SCREEN_WIDEADD2,1) - fx;
		bg_dst.y = FIXED_DEC(-144,1) - fy;
		bg_dst.w = FIXED_DEC(392 + SCREEN_WIDEADD,1);
		bg_dst.h = FIXED_DEC(294,1);
	}
	
	Stage_DrawTex(&this->tex_back0, &bg_src, &bg_dst, stage.camera.bzoom);
}

static void Back_Vecindad_FreeChar(Character *ch)
{
	//The stage frees whatever is active when it unloads, so only free the rest
	if (ch != NULL && ch != stage.opponent && ch != stage.player && ch != stage.gf)
		Character_Free(ch);
}

void Back_Vecindad_Free(StageBack *back)
{
	Back_Vecindad *this = (Back_Vecindad*)back;
	
	//Put BF back where he belongs (the death screen and retries use his position)
	Back_Vecindad_HideBF(this, false);
	
	//Free the characters that are not on stage right now
	for (u8 i = 0; i < OPP_MAX; i++)
		Back_Vecindad_FreeChar(this->opp[i]);
	for (u8 i = 0; i < PLR_MAX; i++)
		Back_Vecindad_FreeChar(this->plr[i]);
	for (u8 i = 0; i < GF_MAX; i++)
		Back_Vecindad_FreeChar(this->gf[i]);
	
	//Free the archive (kept in memory for the POV swap)
	Mem_Free(this->arc_back);
	
	//Free structure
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
	this->back.draw_fg = Back_Vecindad_DrawFG;
	this->back.draw_md = NULL;
	this->back.draw_bg = Back_Vecindad_DrawBG;
	this->back.free = Back_Vecindad_Free;
	
	//Scene state
	this->pov = 0;
	this->bf_hidden = 0;
	this->started = 0;
	this->cur_opp = OPP_CHAVO;
	this->cur_plr = PLR_LUIGI;
	this->cur_gf = GF_NONE;
	for (u8 i = 0; i < OPP_MAX; i++)
		this->opp[i] = NULL;
	for (u8 i = 0; i < PLR_MAX; i++)
		this->plr[i] = NULL;
	for (u8 i = 0; i < GF_MAX; i++)
		this->gf[i] = NULL;
	
	//Load background textures (start on the courtyard, keep the archive for the POV)
	this->arc_back = IO_Read("\\WEEK4\\BACK.ARC;1");
	Gfx_LoadTex(&this->tex_back0, Archive_Find(this->arc_back, "back0.tim"), 0);
	
	//Preload every character now, while the CD is free
	#if VEC_CHAVO2
		this->opp[OPP_CHAVO2] = CharacterData_New(NULL, "\\CHAR\\CHAVO2.CHR;1", FIXED_DEC(0,1), FIXED_DEC(0,1));
	#endif
	#if VEC_TOMA
		this->opp[OPP_TOMA] = CharacterData_New(NULL, "\\CHAR\\TOMA.CHR;1", FIXED_DEC(0,1), FIXED_DEC(0,1));
	#endif
	#if VEC_ASUSTADO
		this->plr[PLR_ASUSTADO] = CharacterData_New(NULL, "\\CHAR\\ASUSTADO.CHR;1", FIXED_DEC(0,1), FIXED_DEC(0,1));
	#endif
	#if VEC_GF
		this->gf[GF_CHAVO] = CharacterData_New(NULL, "\\CHAR\\GFCHAVO.CHR;1", VEC_GF_X, VEC_GFCHAVO_Y);
		this->gf[GF_QUICO] = CharacterData_New(NULL, "\\CHAR\\QUICO.CHR;1", VEC_GF_X, VEC_QUICO_Y);
	#endif
	
	return (StageBack*)this;
}
