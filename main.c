
//+
//  main.c
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
//  Loads input data and tests catalogue operations,
//  user data, playlist statistics and recommendations.
//-

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "ReadData.h"
#include "Songs.h"
#include "Users.h"

#define SONGFILE "../song_data.csv"
#define USERFILE "../users.txt"
#define FOLLOWFILE "../following.csv"
#define LISTFILE "../song_lists.csv"

int main(int argc, const char *argv[]) {

    // Read input files in dependency order
    if (!readSongs(SONGFILE, newSong)) {
        freeSongs();
        return EXIT_FAILURE;
    }

    if (!readUsers(USERFILE, newUser)) {
        freeUsers();
        freeSongs();
        return EXIT_FAILURE;
    }

    if (!readFollowers(FOLLOWFILE, newFollower)) {
        freeUsers();
        freeSongs();
        return EXIT_FAILURE;
    }

    if (!readSongLists(LISTFILE, addSongToUser)) {
        freeUsers();
        freeSongs();
        return EXIT_FAILURE;
    }

    // Appendix A: Song catalogue testing

    printf("\n===== APPENDIX A: SONG CATALOGUE TESTING =====\n");

    printf("Total songs: %d\n", getSongCount());

    printf("\nSearch for Silent Night:\n");
    printSong(findSong("Silent Night"));

    printf("\nSearch for No One Could Ever:\n");
    printSong(findSong("No One Could Ever"));

    printf("\nFirst catalogue song:\n");
    printSong(getSongAt(0));

    printf("\nNonexistent song: %s\n",
           findSong("Nonexistent Song") == NULL
           ? "PASS" : "FAIL");

    printf("Negative catalogue index: %s\n",
           getSongAt(-1) == NULL
           ? "PASS" : "FAIL");

    printf("Out-of-range catalogue index: %s\n",
           getSongAt(getSongCount()) == NULL
           ? "PASS" : "FAIL");

    printf("\nMost popular classic pop and rock song:\n");
    printSong(mostPopularInGenre("classic pop and rock"));

    printf("\nNonexistent genre: %s\n",
           mostPopularInGenre("Nonexistent Genre") == NULL
           ? "PASS" : "FAIL");

    // Verify every catalogue song can be retrieved
    int failures = 0;

    for (int i = 0; i < getSongCount(); i++) {
        const Song *song = getSongAt(i);

        if (song == NULL || findSong(song->title) != song) {
            failures++;
        }
    }

    printf("\nCatalogue lookup verification:\n");
    printf("Songs tested: %d\n", getSongCount());
    printf("Failed lookups: %d\n", failures);
    printf("Result: %s\n", failures == 0 ? "PASS" : "FAIL");


    // Appendix B: User data testing

    printf("\n===== APPENDIX B: USER DATA TESTING =====\n");

    printf("Total users: %d\n", getUserCount());

    printFollowing("Jack");
    printFollowing("Jill");

    // Verify playlist ordering and repeated songs
    printPlaylist("Jack");

    int playlistBefore = getPlaylistCount("Jack");
    int followingBefore = getFollowingCount("Jack");

    printf("\nBefore invalid insertions:\n");
    printf("Jack's playlist count: %d\n", playlistBefore);
    printf("Jack's following count: %d\n", followingBefore);

    // Test invalid following relationship
    printf("\nTesting invalid following relationship:\n");
    newFollower(0, strdup("Jack"),
                   strdup("Nonexistent User"));

    // Test invalid playlist entry
    printf("\nTesting invalid playlist entry:\n");
    addSongToUser(0, strdup("Jack"),
                     strdup("Nonexistent Song"));

    printf("\nAfter invalid insertions:\n");

    printf("Jack's playlist count: %d\n",
           getPlaylistCount("Jack"));

    printf("Jack's following count: %d\n",
           getFollowingCount("Jack"));

    printf("Playlist integrity: %s\n",
           getPlaylistCount("Jack") == playlistBefore
           ? "PASS" : "FAIL");

    printf("Following list integrity: %s\n",
           getFollowingCount("Jack") == followingBefore
           ? "PASS" : "FAIL");

    // Test duplicate following relationship
    newFollower(0, strdup("Jack"), strdup("Jill"));

    printf("\nDuplicate following relationship rejected: %s\n",
           getFollowingCount("Jack") == followingBefore
           ? "PASS" : "FAIL");

    // Test nonexistent user
    printf("Nonexistent user playlist count: %d\n",
           getPlaylistCount("Nonexistent User"));

    printf("Nonexistent user following count: %d\n",
           getFollowingCount("Nonexistent User"));


    // Appendix C: Playlist statistics testing

    printf("\n===== APPENDIX C: PLAYLIST STATISTICS =====\n");

    printPlaylistStats("Jack");
    printPlaylistStats("Jill");

    // Create a temporary user for statistics testing
    newUser(0, strdup("StatsTestUser"));

    printf("\nTesting empty playlist:\n");
    printPlaylistStats("StatsTestUser");

    printf("\nTesting a small playlist:\n");

    addSongToUser(0, strdup("StatsTestUser"),
                     strdup("Silent Night"));

    addSongToUser(0, strdup("StatsTestUser"),
                     strdup("No One Could Ever"));

    printPlaylistStats("StatsTestUser");

    printf("\nTesting duplicate playlist entries:\n");

    addSongToUser(0, strdup("StatsTestUser"),
                     strdup("Silent Night"));

    printPlaylistStats("StatsTestUser");

    // Verify statistics have preserved playlist ordering
    printf("\nJack's playlist after statistics calculation:\n");
    printPlaylist("Jack");


    // Appendix D: Recommendation testing

    printf("\n===== APPENDIX D: RECOMMENDATION TESTING =====\n");

    // Recommendations using followed users
    printf("\nTesting user with followed users:\n");
    recommendSongs("Jack");

    // Recommendations without followed users
    printf("\nTesting user without followed users:\n");
    recommendSongs("Jill");

    // Invalid username
    printf("\nTesting nonexistent user:\n");
    recommendSongs("Nonexistent User");

    // Create a separate user for recommendation testing
    newUser(0, strdup("TestUser"));

    // Empty playlist
    printf("\nTesting empty playlist:\n");
    recommendSongs("TestUser");

    // Single-song playlist
    printf("\nTesting single-song playlist:\n");

    addSongToUser(0, strdup("TestUser"),
                     strdup("Silent Night"));

    recommendSongs("TestUser");

    // Duplicate playlist entries
    printf("\nTesting duplicate playlist entries:\n");

    addSongToUser(0, strdup("TestUser"),
                     strdup("Silent Night"));

    recommendSongs("TestUser");

    // Check that recommendations have not modified playlist lengths
    printf("\nFinal playlist counts:\n");

    printf("Jack's playlist count: %d\n",
           getPlaylistCount("Jack"));

    printf("Jill's playlist count: %d\n",
           getPlaylistCount("Jill"));

    printf("TestUser's playlist count: %d\n",
           getPlaylistCount("TestUser"));

    // Free users before the songs they reference
    freeUsers();
    freeSongs();

    return EXIT_SUCCESS;
}



