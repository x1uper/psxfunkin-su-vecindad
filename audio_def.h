#pragma once

#define XA_LENGTH(x) (((u64)(x) * 75) / 100 * IO_SECT_SIZE) //Centiseconds to sectors in bytes (w)

typedef struct
{
	XA_File file;
	u32 length;
} XA_TrackDef;

static const XA_TrackDef xa_tracks[] = {
	//MENU.XA
	{XA_Menu, XA_LENGTH(11295)}, //XA_GettinFreaky
	{XA_Menu, XA_LENGTH(3840)},  //XA_GameOver
	//WEEK1A.XA
	{XA_Week1A, XA_LENGTH(37400)}, //XA_Bopeebo / SillyBilly
	{XA_Week1A, XA_LENGTH(37400)}, //XA_Fresh
	{XA_Week1A, XA_LENGTH(37400)}, //XA_Dadbattle
	{XA_Week1A, XA_LENGTH(37400)}, //XA_Tutorial
	//WEEK2A.XA
	{XA_Week2A, XA_LENGTH(22226)}, //XA_Nocturnal
	//WEEK3A.XA
	{XA_Week3A, XA_LENGTH(17006)}, //XA_Amarre
	//WEEK3B.XA
	{XA_Week3B, XA_LENGTH(22407)}, //XA_Palmas
	//WEEK3C.XA
	{XA_Week3C, XA_LENGTH(13507)}, //XA_Celoso
	//WEEK4A.XA (El Chavo del 8)
	{XA_Week4A, XA_LENGTH(16771)}, //XA_SuVecindad
};

static const char *xa_paths[] = {
	"\\SONGS\\MENU.MUS;1",   //XA_Menu
	"\\SONGS\\WEEK1A.MUS;1", //XA_Week1A
	"\\SONGS\\WEEK2A.MUS;1", //XA_Week2A
	"\\SONGS\\WEEK3A.MUS;1", //XA_Week3A
	"\\SONGS\\WEEK3B.MUS;1", //XA_Week3B
	"\\SONGS\\WEEK3C.MUS;1", //XA_Week3C
	"\\SONGS\\WEEK4A.MUS;1", //XA_Week4A
	NULL,
};
