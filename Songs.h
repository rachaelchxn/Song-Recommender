//+
//  Songs.h
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
//  Defines the song data structure and public functions
//  for accessing and managing the song catalogue.
//-

#ifndef Songs_h
#define Songs_h

#include <stdio.h>

// Stores information about an individual song
typedef struct {
    char *artist;
    char *release;
    char *title;
    char *genre;
    float artist_familiarity;
    float artist_hotness;
    float song_hotness;
} Song;

// Adds a song to the catalogue
void newSong(int lineNumber, char *artist, char *release, char *title, char *genre, float artist_familiarity, float artist_hotness, float song_hotness);

// Catalogue access functions
const Song *findSong(const char *title);
int getSongCount(void);
const Song *getSongAt(int index);

// Finds the most popular song in a given genre
const Song *mostPopularInGenre(const char *genre);

// Display and memory management
void printSong(const Song *song);
void freeSongs(void);

#endif /* Songs_h */
