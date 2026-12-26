//+
//  ReadData.h
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
//  This file contains function callback typedefs and
//  function prototypes to read the data for the 2026 ELEC 278
//  Assignment.
//-

#ifndef ReadData_h
#define ReadData_h

#include <stdio.h>
#include <stdbool.h>

// interface for reading songs
typedef void (*newSongCallback)(int lineNo, char * artist, char * release, char * title, char *genre, float artits_familiarity, float artist_hotness, float song_hotness);
bool readSongs(char * fileName, newSongCallback callbackFunction);

// interface for reading users
typedef void (*newUserCallback)(int lineNo, char * username);
bool readUsers(char * fileName, newUserCallback callbackFunction);

// interface for reading follow information
typedef void (*newFollowCallback)(int lineNo, char * follower, char * followee);
bool readFollowers(char * fileName, newFollowCallback callbackFunction);

// interface for reading follow information
typedef void (*addSongToListCallback)(int lineNo, char * user, char * title);
bool readSongLists(char * fileName, addSongToListCallback callbackFunction);

#endif /* ReadData_h */
