//+
//  ReadData.c
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
// **Do not modify this file**
// This file provides you with the routines needed to parse and
// read the data files for your assignment.
//-

#include <string.h>
#include <stdlib.h>

#include "ReadData.h"

#define MAX_LINE_LENGTH 2048

// strsep is POSIX and not provided by
// the MINGW run time environment. Use
// strpbrk and modify the buffer.
#ifdef __MINGW32__
char *strsep(char **instr, const char *delim) {
    char *retval = *instr;
    if (retval) {
        char *sptr = strpbrk(retval, delim);
        if (sptr) {
            *sptr++ = '\0';
        }
        *instr = sptr;
    }
    return retval;
}
#endif

//+
// readSongs
//
// This function reads a csv file with song data, and calls the callback
// function for each song.
//
// The format of the file is
//   artist_7digitalid - a id code for the artist
//   artist_familiarity - how well known the artis is (float)
//   artist_hotttnesss - the popularity of the artist (float)
//   artist_id - a second id code for the artist (links to artist.txt, not used)
//   artist_name - the name of the artist
//   release - the name of the release for the song (usually the album name)
//   song_hotttnesss - the popularity of the song (float)
//   title - the title of the song.
//   genre - the genre of the song
//
// Note first line contains column headings
//-

bool readSongs(char * songFileName, newSongCallback callbackFunction){
    
    // check that callback function has been provided
    if (callbackFunction == NULL){
        fprintf(stderr,"Must provide a callback function for songs\n");
        return false;
    }
    // open and check input file
    FILE *songFile = fopen(songFileName, "r");
    if (songFile == NULL) {
        fprintf(stderr,"Unable to open song file %s\n", songFileName);
        return false;
    }

    char line[MAX_LINE_LENGTH];
    // first line is column headings
    if (!fgets(line, sizeof(line), songFile)){
        fprintf(stderr, "Could read first line of song file\n");
        return false;
    }
    
    int lineNumber = 0;
    
    while (fgets(line, sizeof(line), songFile)) {
        char *token;
        lineNumber++;
        
        char * linePtr = line;
    
        //   artist_7digitalid - a id code for the artist
        //    - ignore
        token = strsep(&linePtr, ",\n");
        
        //   artist_familiarity - how well known the artis is
        token = strsep(&linePtr, ",");
        float artist_famil = atof(token);
        
        //   artist_hotttnesss - the popularity of the artis
        token = strsep(&linePtr, ",\n");
        float artist_hot = atof(token);
        
        //   artist_id - a second id code for the artist (links to artist.txt, not used)
        //    - ignore
        token = strsep(&linePtr, ",\n");
        
        //   artist_name - the name of the artist
        token = strsep(&linePtr, ",\n");
        if (*token == '0'){
            printf("exmpty artist\n");
            exit(1);
        }
        char *artistName = strdup(token);
        if (artistName == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        //   release - the name of the release for the song (usually the album name)
        token = strsep(&linePtr, ",\n");
        if (*token == '0'){
            printf("exmpty release\n");
            exit(1);
        }
        char *releaseName = strdup(token);
        if (releaseName == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        //   song_hottness - the popularity of the song
        token = strsep(&linePtr, ",\n");
        float song_hot = atof(token);
        
        //   title the title of the song.
        token = strsep(&linePtr, ",\n");
        if (*token == '0'){
            printf("exmpty song\n");
            exit(1);
        }
        char *songName = strdup(token);
        if (songName == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }

        //genre
        token = strsep(&linePtr, ",\n");
        if (*token == '0'){
            printf("exmpty genre\n");
            exit(1);
        }
        // line ends with CR/NL because it is a windows csv file
        // have to remove the CRNL from the end of the last field.
        if (token[strlen(token)-1] == '\n'){
            token[strlen(token)-1] = '\0';
        }
        if (token[strlen(token)-1] == '\r'){
            token[strlen(token)-1] = '\0';
        }
        char *genre = strdup(token);
        if (genre == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        // pass values back to user program with callback
        (*callbackFunction)(lineNumber,artistName, releaseName, songName, genre, artist_famil, artist_hot, song_hot);
    }

    fclose(songFile);
    return true;
}


//+
// readUsers
//
// This function reads a file with the list of users. It is simpler since
// there are no commas, just one user name per line
//
//-

bool readUsers(char * usersFileName, newUserCallback callbackFunction){
    // check that callback function has been provided
    if (callbackFunction == NULL){
        fprintf(stderr,"Must provide a callback function for users\n");
        return false;
    }
    // open and check input file
    FILE *userFile = fopen(usersFileName, "r");
    if (userFile == NULL) {
        fprintf(stderr,"Unable to open users file %s\n", usersFileName);
        return false;
    }

    int lineNumber = 0;
    char line[MAX_LINE_LENGTH];
    
    // no header in the user file to skip
    
    // each line is a user
    while (fgets(line, sizeof(line), userFile)) {
        lineNumber++;
        
        //   title the title of the song.
        if (*line == '0'){
            // empty line
            printf("empty line, missing user\n");
            exit(1);
        }
        // line ends with CR/NL if it is a windows file
        // have to remove the CRNL from the end of the line
        if (line[strlen(line)-1] == '\n'){
            line[strlen(line)-1] = '\0';
        }
        if (line[strlen(line)-1] == '\r'){
            line[strlen(line)-1] = '\0';
        }
        char *userName = strdup(line);
        if (userName == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        // pass values back to user program with callback
        (*callbackFunction)(lineNumber,userName);
    }

    fclose(userFile);
    return true;
}

//+
// readFollowers
//
// This function reads a csv file stating who is following who
//
// First line contains headers
// First column is the follower, second is the followee
//
// So Paul,Jack means Paul follows Jack,
//-

bool readFollowers(char * followFileName, newFollowCallback callbackFunction){
    // check that callback function has been provided
    if (callbackFunction == NULL){
        fprintf(stderr,"Must provide a callback function for followers\n");
        return false;
    }
    // open and check input file
    FILE *followFile = fopen(followFileName, "r");
    if (followFile == NULL) {
        fprintf(stderr,"Unable to open song file %s\n", followFileName);
        return false;
    }

    char line[MAX_LINE_LENGTH];
    // first line is column headings
    if (!fgets(line, sizeof(line), followFile)){
        fprintf(stderr, "Could read first line of song file\n");
        return false;
    }

    int lineNumber = 1;
    while (fgets(line, sizeof(line), followFile)) {
        lineNumber++;
        char * token;
        char * linePtr = line;
    
        //   follower
        token = strsep(&linePtr, ",\n");
        char * follower = strdup(token);
        if (follower == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        //   title the title of the song.
        token= strsep(&linePtr, ",\n");
        if (*token == '0'){
            printf("exmpty followee\n");
            exit(1);
        }
        
        // line ends with CR/NL because it is a windows csv file
        // have to remove the CRNL from the end of the last field.
        if (token[strlen(token)-1] == '\n'){
            token[strlen(token)-1] = '\0';
        }
        if (token[strlen(token)-1] == '\r'){
            token[strlen(token)-1] = '\0';
        }
        char * followee = strdup(token);
        if (followee == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        // pass values back to user program with callback
        (*callbackFunction)(lineNumber,follower, followee);
    }

    fclose(followFile);
    return true;
}

//+
// readLists
//
// This function reads a csv file that gives the song list of each user
//
// First line contains headers
// First column is the user, second is the title
// a user has multiple songs. The order in the file
// is the order in the song list.
//
//-

bool readSongLists(char * listFileName, addSongToListCallback callbackFunction){
    // check that callback function has been provided
    if (callbackFunction == NULL){
        fprintf(stderr,"Must provide a callback function for song lists\n");
        return false;
    }
    // open and check input file
    FILE *songListFile = fopen(listFileName, "r");
    if (songListFile == NULL) {
        fprintf(stderr,"Unable to open song file %s\n", listFileName);
        return false;
    }

    char line[MAX_LINE_LENGTH];
    // first line is column headings
    if (!fgets(line, sizeof(line), songListFile)){
        fprintf(stderr, "Could read first line of song file\n");
        return false;
    }
    int lineNumber=1;
    while (fgets(line, sizeof(line), songListFile)) {
        lineNumber++;
        char * token;
        char * linePtr = line;
    
        //  column1: usear
        token = strsep(&linePtr, ",\n");
        char * user = strdup(token);
        if (user == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        // title the title of the song.
        token= strsep(&linePtr, ",\n");
        if (*token == '0'){
            printf("exmpty followee\n");
            exit(1);
        }
        
        // line ends with CR/NL because it is a windows csv file
        // have to remove the CRNL from the end of the last field.
        if (token[strlen(token)-1] == '\n'){
            token[strlen(token)-1] = '\0';
        }
        if (token[strlen(token)-1] == '\r'){
            token[strlen(token)-1] = '\0';
        }
        char * title = strdup(token);
        if (title == NULL){
            fprintf(stderr, "Fatal Error: out of memoruy\n");
            exit(1);
        }
        
        // call back to student code with song to add
        // to user song list.
        (*callbackFunction)(lineNumber,user, title);
    }

    fclose(songListFile);
    return true;
}
