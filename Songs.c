//+
//  Songs.c
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
//  Stores and manages the song catalogue.
//-

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "Songs.h"

#define INITIAL_TABLE_SIZE 1024
#define INITIAL_CAPACITY 128
#define MAX_LOAD_FACTOR 0.75

// Linked nodes for handling hash collisions
typedef struct SongNode {
    Song song;
    struct SongNode *next;
} SongNode;

// Hash table for song lookup
static SongNode **songTable = NULL;
static size_t tableSize = INITIAL_TABLE_SIZE;

// Dynamic array for catalogue traversal
static Song **songCatalogue = NULL;
static int songNumber = 0;
static int catalogueCapacity = 0;


// Calculates the hash index of a song title
static size_t hashTitle(const char *title, size_t size) {
    unsigned long hash = 5381;

    while (*title != '\0') {
        hash = hash * 33 + (unsigned char)*title;
        title++;
    }

    return hash % size;
}


// Allocates the hash table on the first insertion
static void initializeTable(void) {
    if (songTable != NULL) {
        return;
    }

    songTable = calloc(tableSize, sizeof(SongNode *));

    if (songTable == NULL) {
        fprintf(stderr, "Unable to allocate song table.\n");
        exit(EXIT_FAILURE);
    }
}


// Doubles the hash table size and rehashes existing nodes
static void resizeTable(void) {
    size_t newSize = tableSize * 2;

    SongNode **newTable = calloc(newSize, sizeof(SongNode *));

    if (newTable == NULL) {
        fprintf(stderr, "Unable to resize song table.\n");
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < tableSize; i++) {
        SongNode *current = songTable[i];

        while (current != NULL) {
            SongNode *next = current->next;

            size_t index = hashTitle(current->song.title, newSize);

            current->next = newTable[index];
            newTable[index] = current;

            current = next;
        }
    }

    free(songTable);

    songTable = newTable;
    tableSize = newSize;
}


// Expands the catalogue array when it is full
static void ensureCatalogueCapacity(void) {
    if (songNumber < catalogueCapacity) {
        return;
    }

    int newCapacity;

    if (catalogueCapacity == 0) {
        newCapacity = INITIAL_CAPACITY;
    } else {
        newCapacity = catalogueCapacity * 2;
    }

    Song **newCatalogue = realloc(
        songCatalogue, newCapacity * sizeof(Song *)
    );

    if (newCatalogue == NULL) {
        fprintf(stderr, "Unable to resize song catalogue.\n");
        exit(EXIT_FAILURE);
    }

    songCatalogue = newCatalogue;
    catalogueCapacity = newCapacity;
}


// Stores a song read from the input file
void newSong(int lineNumber, char *artist, char *release,
             char *title, char *genre, float artist_familiarity,
             float artist_hotness, float song_hotness) {

    (void)lineNumber;

    initializeTable();
    ensureCatalogueCapacity();

    // Resize before exceeding the maximum load factor
    if ((double)(songNumber + 1) / tableSize > MAX_LOAD_FACTOR) {
        resizeTable();
    }

    SongNode *node = malloc(sizeof(SongNode));

    if (node == NULL) {
        fprintf(stderr, "Unable to allocate song node.\n");
        exit(EXIT_FAILURE);
    }

    node->song.artist = artist;
    node->song.release = release;
    node->song.title = title;
    node->song.genre = genre;
    node->song.artist_familiarity = artist_familiarity;
    node->song.artist_hotness = artist_hotness;
    node->song.song_hotness = song_hotness;

    // Insert at the beginning of the corresponding bucket
    size_t index = hashTitle(title, tableSize);

    node->next = songTable[index];
    songTable[index] = node;

    // Both structures reference the same song record
    songCatalogue[songNumber] = &node->song;

    songNumber++;
}


// Searches for a song by title
const Song *findSong(const char *title) {
    if (songTable == NULL || title == NULL) {
        return NULL;
    }

    size_t index = hashTitle(title, tableSize);
    SongNode *current = songTable[index];

    while (current != NULL) {
        if (strcmp(current->song.title, title) == 0) {
            return &current->song;
        }

        current = current->next;
    }

    return NULL;
}


// Returns the number of songs in the catalogue
int getSongCount(void) {
    return songNumber;
}


// Returns the song at a given catalogue index
const Song *getSongAt(int index) {
    if (index < 0 || index >= songNumber) {
        return NULL;
    }

    return songCatalogue[index];
}


// Finds the most popular song within a genre
const Song *mostPopularInGenre(const char *genre) {
    if (genre == NULL) {
        return NULL;
    }

    const Song *bestSong = NULL;

    for (int i = 0; i < songNumber; i++) {
        const Song *current = songCatalogue[i];

        if (strcmp(current->genre, genre) == 0) {
            if (bestSong == NULL ||
                current->song_hotness > bestSong->song_hotness) {

                bestSong = current;
            }
        }
    }

    return bestSong;
}


// Prints the information stored for a song
void printSong(const Song *song) {
    if (song == NULL) {
        printf("Song not found.\n");
        return;
    }

    printf("  Artist:  %s\n", song->artist);
    printf("  Release: %s\n", song->release);
    printf("  Title:   %s\n", song->title);
    printf("  Genre:   %s\n", song->genre);
    printf("  Art Fam: %f\n", song->artist_familiarity);
    printf("  Art Hot: %f\n", song->artist_hotness);
    printf("  Song Ht: %f\n", song->song_hotness);
}


// Releases the song catalogue
void freeSongs(void) {
    if (songTable != NULL) {
        for (size_t i = 0; i < tableSize; i++) {
            SongNode *current = songTable[i];

            while (current != NULL) {
                SongNode *next = current->next;

                free(current->song.artist);
                free(current->song.release);
                free(current->song.title);
                free(current->song.genre);

                free(current);

                current = next;
            }
        }
    }

    // Song records have already been freed through the hash table
    free(songTable);
    free(songCatalogue);

    songTable = NULL;
    songCatalogue = NULL;

    songNumber = 0;
    catalogueCapacity = 0;
    tableSize = INITIAL_TABLE_SIZE;
}
