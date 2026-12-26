//+
//  Users.h
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
//  Functions for managing users, playlists and following lists.
//-

#ifndef Users_h
#define Users_h

#include <stdio.h>

void newUser(int lineNo, char *username);
void newFollower(int lineNo, char *follower, char *followee);
void addSongToUser(int lineNo, char *user, char *title);

// User information
int getUserCount(void);
int getPlaylistCount(const char *username);
int getFollowingCount(const char *username);

// Display functions
void printPlaylist(const char *username);
void printFollowing(const char *username);
void printPlaylistStats(const char *username);

// Memory management
void freeUsers(void);

// Music recommendations
void recommendSongs(const char *username);

#endif /* Users_h */
