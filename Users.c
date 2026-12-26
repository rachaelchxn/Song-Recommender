//+
//  Users.c
//  SongRecommender
//
//  Created by Thomas Dean on 2026-10-31.
//
//  Manages users, playlists, following lists,
//  playlist statistics and music recommendations.
//-

#include <stdlib.h>
#include <string.h>

#include "Users.h"
#include "Songs.h"

#define INITIAL_USER_TABLE_SIZE 16
#define MAX_LOAD_FACTOR 0.75
#define TOP_COUNT 5
#define RECOMMENDATION_COUNT 5

typedef struct User User;

// Playlist entry referencing a catalogue song
typedef struct PlaylistNode {
    const Song *song;
    struct PlaylistNode *next;
} PlaylistNode;

// Following entry referencing another user
typedef struct FollowNode {
    User *user;
    struct FollowNode *next;
} FollowNode;

// User record
struct User {
    char *username;

    PlaylistNode *playlistHead;
    PlaylistNode *playlistTail;
    int playlistCount;

    FollowNode *followingHead;
    FollowNode *followingTail;
    int followingCount;

    User *next;
};

// Genre frequency
typedef struct {
    const char *genre;
    int count;
} GenreStat;

// Artist familiarity and popularity
typedef struct {
    const char *artist;
    double familiarity;
    double popularity;
    int songCount;
} ArtistStat;

// Temporary playlist statistics
typedef struct {
    GenreStat *genres;
    int genreCount;

    ArtistStat *artists;
    int artistCount;

    const Song **songs;
    int songCount;
} PlaylistStats;

// Recommendation candidate
typedef struct {
    const Song *song;
    double score;
    int excluded;
    int followedCount;
} Candidate;

// Candidate array and hash index
typedef struct {
    Candidate *items;
    int count;
    int *index;
    size_t indexSize;
} CandidateSet;

// Hash table for user lookup
static User **userTable = NULL;
static size_t userTableSize = INITIAL_USER_TABLE_SIZE;
static int userNumber = 0;


// Converts a string into a hash table index
static size_t hashUsername(const char *username, size_t size) {
    unsigned long hash = 5381;

    while (*username != '\0') {
        hash = hash * 33 + (unsigned char)*username;
        username++;
    }

    return hash % size;
}


// Initializes the user hash table
static void initializeUserTable(void) {
    if (userTable != NULL) {
        return;
    }

    userTable = calloc(userTableSize, sizeof(User *));

    if (userTable == NULL) {
        fprintf(stderr, "Unable to allocate user table.\n");
        exit(EXIT_FAILURE);
    }
}


// Doubles the table size and rehashes existing users
static void resizeUserTable(void) {
    size_t newSize = userTableSize * 2;

    User **newTable = calloc(newSize, sizeof(User *));

    if (newTable == NULL) {
        fprintf(stderr, "Unable to resize user table.\n");
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < userTableSize; i++) {
        User *current = userTable[i];

        while (current != NULL) {
            User *next = current->next;

            size_t index = hashUsername(current->username,
                                        newSize);

            current->next = newTable[index];
            newTable[index] = current;

            current = next;
        }
    }

    free(userTable);

    userTable = newTable;
    userTableSize = newSize;
}


// Searches for a user by username
static User *findUser(const char *username) {
    if (userTable == NULL || username == NULL) {
        return NULL;
    }

    size_t index = hashUsername(username, userTableSize);
    User *current = userTable[index];

    while (current != NULL) {
        if (strcmp(current->username, username) == 0) {
            return current;
        }

        current = current->next;
    }

    return NULL;
}


// Adds a user to the hash table
void newUser(int lineNo, char *username) {
    initializeUserTable();

    // Reject duplicate usernames
    if (findUser(username) != NULL) {
        fprintf(stderr, "Line %d: Duplicate user '%s'.\n",
                lineNo, username);

        free(username);
        return;
    }

    if ((double)(userNumber + 1) / userTableSize
        > MAX_LOAD_FACTOR) {
        resizeUserTable();
    }

    User *node = calloc(1, sizeof(User));

    if (node == NULL) {
        fprintf(stderr, "Unable to allocate user.\n");
        exit(EXIT_FAILURE);
    }

    node->username = username;

    // Insert into the corresponding hash bucket
    size_t index = hashUsername(username, userTableSize);

    node->next = userTable[index];
    userTable[index] = node;

    userNumber++;
}


// Adds a following relationship
void newFollower(int lineNo, char *follower, char *followee) {
    User *source = findUser(follower);
    User *target = findUser(followee);

    // Both users must exist
    if (source == NULL || target == NULL) {
        fprintf(stderr,
                "Line %d: Invalid following relationship: "
                "%s -> %s\n",
                lineNo, follower, followee);

        free(follower);
        free(followee);
        return;
    }

    // Prevent duplicate following relationships
    FollowNode *current = source->followingHead;

    while (current != NULL) {
        if (current->user == target) {
            free(follower);
            free(followee);
            return;
        }

        current = current->next;
    }

    FollowNode *node = malloc(sizeof(FollowNode));

    if (node == NULL) {
        fprintf(stderr, "Unable to allocate following node.\n");
        exit(EXIT_FAILURE);
    }

    node->user = target;
    node->next = NULL;

    // Append to the following list
    if (source->followingHead == NULL) {
        source->followingHead = node;
    } else {
        source->followingTail->next = node;
    }

    source->followingTail = node;
    source->followingCount++;

    free(follower);
    free(followee);
}


// Adds a song to the end of a user's playlist
void addSongToUser(int lineNo, char *user, char *title) {
    User *owner = findUser(user);
    const Song *song = findSong(title);

    // Both the user and song must exist
    if (owner == NULL || song == NULL) {
        fprintf(stderr,
                "Line %d: Invalid playlist entry: %s, %s\n",
                lineNo, user, title);

        free(user);
        free(title);
        return;
    }

    PlaylistNode *node = malloc(sizeof(PlaylistNode));

    if (node == NULL) {
        fprintf(stderr, "Unable to allocate playlist node.\n");
        exit(EXIT_FAILURE);
    }

    node->song = song;
    node->next = NULL;

    // Append to preserve playlist order and duplicate entries
    if (owner->playlistHead == NULL) {
        owner->playlistHead = node;
    } else {
        owner->playlistTail->next = node;
    }

    owner->playlistTail = node;
    owner->playlistCount++;

    free(user);
    free(title);
}


// Returns the number of registered users
int getUserCount(void) {
    return userNumber;
}


// Returns the number of playlist entries
int getPlaylistCount(const char *username) {
    User *user = findUser(username);

    if (user == NULL) {
        return -1;
    }

    return user->playlistCount;
}


// Returns the number of followed users
int getFollowingCount(const char *username) {
    User *user = findUser(username);

    if (user == NULL) {
        return -1;
    }

    return user->followingCount;
}


// Prints a user's playlist in order
void printPlaylist(const char *username) {
    User *user = findUser(username);

    if (user == NULL) {
        printf("User '%s' not found.\n", username);
        return;
    }

    printf("\nPlaylist for %s (%d songs):\n",
           user->username, user->playlistCount);

    if (user->playlistHead == NULL) {
        printf("Playlist is empty.\n");
        return;
    }

    PlaylistNode *current = user->playlistHead;
    int position = 1;

    while (current != NULL) {
        printf("%d. %s - %s\n",
               position,
               current->song->title,
               current->song->artist);

        current = current->next;
        position++;
    }
}


// Prints the users followed by a given user
void printFollowing(const char *username) {
    User *user = findUser(username);

    if (user == NULL) {
        printf("User '%s' not found.\n", username);
        return;
    }

    printf("\n%s follows %d user(s):\n",
           user->username, user->followingCount);

    if (user->followingHead == NULL) {
        printf("Not following any users.\n");
        return;
    }

    FollowNode *current = user->followingHead;

    while (current != NULL) {
        printf("  %s\n", current->user->username);
        current = current->next;
    }
}


// Playlist statistics

// Compares songs by genre
static int compareSongGenre(const void *a, const void *b) {
    const Song *s1 = *(const Song *const *)a;
    const Song *s2 = *(const Song *const *)b;

    return strcmp(s1->genre, s2->genre);
}


// Compares songs by title
static int compareSongTitle(const void *a, const void *b) {
    const Song *s1 = *(const Song *const *)a;
    const Song *s2 = *(const Song *const *)b;

    return strcmp(s1->title, s2->title);
}


// Compares songs by artist
static int compareSongArtist(const void *a, const void *b) {
    const Song *s1 = *(const Song *const *)a;
    const Song *s2 = *(const Song *const *)b;

    return strcmp(s1->artist, s2->artist);
}


// Sorts artists by decreasing familiarity
static int compareFamiliarity(const void *a, const void *b) {
    const ArtistStat *a1 = a;
    const ArtistStat *a2 = b;

    if (a1->familiarity > a2->familiarity) {
        return -1;
    }

    if (a1->familiarity < a2->familiarity) {
        return 1;
    }

    return strcmp(a1->artist, a2->artist);
}


// Sorts artists by decreasing popularity
static int compareArtistPopularity(const void *a, const void *b) {
    const ArtistStat *a1 = a;
    const ArtistStat *a2 = b;

    if (a1->popularity > a2->popularity) {
        return -1;
    }

    if (a1->popularity < a2->popularity) {
        return 1;
    }

    return strcmp(a1->artist, a2->artist);
}


// Sorts songs by decreasing popularity
static int compareSongPopularity(const void *a, const void *b) {
    const Song *s1 = *(const Song *const *)a;
    const Song *s2 = *(const Song *const *)b;

    if (s1->song_hotness > s2->song_hotness) {
        return -1;
    }

    if (s1->song_hotness < s2->song_hotness) {
        return 1;
    }

    return strcmp(s1->title, s2->title);
}


// Calculates statistics for a user's playlist
static PlaylistStats calculatePlaylistStats(const User *user) {
    PlaylistStats stats = {0};

    int count = user->playlistCount;

    if (count == 0) {
        return stats;
    }

    stats.genres = malloc(count * sizeof(GenreStat));
    stats.artists = malloc(count * sizeof(ArtistStat));
    stats.songs = malloc(count * sizeof(Song *));

    if (stats.genres == NULL ||
        stats.artists == NULL ||
        stats.songs == NULL) {

        free(stats.genres);
        free(stats.artists);
        free(stats.songs);

        fprintf(stderr, "Unable to allocate playlist statistics.\n");
        exit(EXIT_FAILURE);
    }

    // Copy song references without modifying the playlist
    PlaylistNode *current = user->playlistHead;

    while (current != NULL) {
        stats.songs[stats.songCount] = current->song;
        stats.songCount++;

        current = current->next;
    }

    // Group songs by genre
    qsort(stats.songs, stats.songCount,
          sizeof(Song *), compareSongGenre);

    // Count all playlist entries, including duplicates
    for (int i = 0; i < stats.songCount; i++) {
        const Song *song = stats.songs[i];

        if (stats.genreCount == 0 ||
            strcmp(stats.genres[stats.genreCount - 1].genre,
                   song->genre) != 0) {

            stats.genres[stats.genreCount].genre = song->genre;
            stats.genres[stats.genreCount].count = 1;

            stats.genreCount++;

        } else {
            stats.genres[stats.genreCount - 1].count++;
        }
    }

    // Group identical songs together
    qsort(stats.songs, stats.songCount,
          sizeof(Song *), compareSongTitle);

    // Remove duplicate songs from the temporary array
    int uniqueCount = 0;

    for (int i = 0; i < stats.songCount; i++) {
        if (uniqueCount == 0 ||
            stats.songs[i] != stats.songs[uniqueCount - 1]) {

            stats.songs[uniqueCount] = stats.songs[i];
            uniqueCount++;
        }
    }

    stats.songCount = uniqueCount;

    // Group songs by artist
    qsort(stats.songs, stats.songCount,
          sizeof(Song *), compareSongArtist);

    for (int i = 0; i < stats.songCount; i++) {
        const Song *song = stats.songs[i];

        if (stats.artistCount == 0 ||
            strcmp(stats.artists[stats.artistCount - 1].artist,
                   song->artist) != 0) {

            ArtistStat *artist = &stats.artists[stats.artistCount];

            artist->artist = song->artist;
            artist->familiarity = song->artist_familiarity;
            artist->popularity = song->artist_hotness;
            artist->songCount = 1;

            stats.artistCount++;

        } else {
            ArtistStat *artist =
                &stats.artists[stats.artistCount - 1];

            artist->familiarity += song->artist_familiarity;
            artist->popularity += song->artist_hotness;
            artist->songCount++;
        }
    }

    // Average artist scores across their unique songs
    for (int i = 0; i < stats.artistCount; i++) {
        stats.artists[i].familiarity /= stats.artists[i].songCount;
        stats.artists[i].popularity /= stats.artists[i].songCount;
    }

    // Rank unique songs by popularity
    qsort(stats.songs, stats.songCount,
          sizeof(Song *), compareSongPopularity);

    return stats;
}


// Frees the temporary statistics arrays
static void freePlaylistStats(PlaylistStats *stats) {
    free(stats->genres);
    free(stats->artists);
    free(stats->songs);

    stats->genres = NULL;
    stats->artists = NULL;
    stats->songs = NULL;

    stats->genreCount = 0;
    stats->artistCount = 0;
    stats->songCount = 0;
}


// Displays statistics for a user's playlist
void printPlaylistStats(const char *username) {
    User *user = findUser(username);

    if (user == NULL) {
        printf("User '%s' not found.\n", username);
        return;
    }

    printf("\nPlaylist statistics for %s\n", username);
    printf("Total songs: %d\n", user->playlistCount);

    if (user->playlistCount == 0) {
        printf("Playlist is empty.\n");
        return;
    }

    PlaylistStats stats = calculatePlaylistStats(user);

    printf("\nGenres:\n");

    for (int i = 0; i < stats.genreCount; i++) {
        printf("  %s: %d\n",
               stats.genres[i].genre,
               stats.genres[i].count);
    }

    int artistLimit = stats.artistCount;

    if (artistLimit > TOP_COUNT) {
        artistLimit = TOP_COUNT;
    }

    // Most recognizable artists
    qsort(stats.artists, stats.artistCount,
          sizeof(ArtistStat), compareFamiliarity);

    printf("\nMost recognizable artists:\n");

    for (int i = 0; i < artistLimit; i++) {
        printf("  %d. %s (%.6f)\n",
               i + 1,
               stats.artists[i].artist,
               stats.artists[i].familiarity);
    }

    // Most popular artists
    qsort(stats.artists, stats.artistCount,
          sizeof(ArtistStat), compareArtistPopularity);

    printf("\nMost popular artists:\n");

    for (int i = 0; i < artistLimit; i++) {
        printf("  %d. %s (%.6f)\n",
               i + 1,
               stats.artists[i].artist,
               stats.artists[i].popularity);
    }

    int songLimit = stats.songCount;

    if (songLimit > TOP_COUNT) {
        songLimit = TOP_COUNT;
    }

    printf("\nMost popular songs:\n");

    for (int i = 0; i < songLimit; i++) {
        printf("  %d. %s - %s (%.6f)\n",
               i + 1,
               stats.songs[i]->title,
               stats.songs[i]->artist,
               stats.songs[i]->song_hotness);
    }

    freePlaylistStats(&stats);
}


// Music recommendations

// Creates a candidate set from the song catalogue
static CandidateSet createCandidateSet(void) {
    CandidateSet set = {0};

    set.count = getSongCount();

    if (set.count == 0) {
        return set;
    }

    // Keep the hash index load factor below 0.5
    set.indexSize = (size_t)set.count * 2 + 1;

    set.items = calloc(set.count, sizeof(Candidate));
    set.index = calloc(set.indexSize, sizeof(int));

    if (set.items == NULL || set.index == NULL) {
        free(set.items);
        free(set.index);

        fprintf(stderr, "Unable to allocate candidates.\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < set.count; i++) {
        const Song *song = getSongAt(i);

        set.items[i].song = song;
        set.items[i].score = song->song_hotness;

        // Resolve collisions using linear probing
        size_t slot = hashUsername(song->title, set.indexSize);

        while (set.index[slot] != 0) {
            slot = (slot + 1) % set.indexSize;
        }

        // Zero represents an empty slot
        set.index[slot] = i + 1;
    }

    return set;
}


// Finds a candidate using its song title
static Candidate *findCandidate(CandidateSet *set,
                                const Song *song) {
    if (set->count == 0 || song == NULL) {
        return NULL;
    }

    size_t slot = hashUsername(song->title, set->indexSize);

    while (set->index[slot] != 0) {
        int index = set->index[slot] - 1;

        if (set->items[index].song == song) {
            return &set->items[index];
        }

        slot = (slot + 1) % set->indexSize;
    }

    return NULL;
}


// Excludes songs already in the user's playlist
static void excludePlaylist(CandidateSet *set,
                            const User *user) {
    PlaylistNode *current = user->playlistHead;

    while (current != NULL) {
        Candidate *candidate = findCandidate(set, current->song);

        if (candidate != NULL) {
            candidate->excluded = 1;
        }

        current = current->next;
    }
}


// Calculates the proportion of a playlist belonging to a genre
static double genrePreference(const PlaylistStats *stats,
                              const char *genre,
                              int playlistCount) {
    if (playlistCount == 0) {
        return 0.0;
    }

    int left = 0;
    int right = stats->genreCount - 1;

    // Binary search since the genres are stored alphabetically
    while (left <= right) {
        int middle = left + (right - left) / 2;

        int comparison = strcmp(stats->genres[middle].genre,
                                genre);

        if (comparison == 0) {
            return (double)stats->genres[middle].count
                   / playlistCount;
        }

        if (comparison < 0) {
            left = middle + 1;
        } else {
            right = middle - 1;
        }
    }

    return 0.0;
}


// Returns an artist bonus based on their position in the rankings
static double artistPreference(const PlaylistStats *stats,
                               const char *artist) {
    int limit = stats->artistCount;

    if (limit > TOP_COUNT) {
        limit = TOP_COUNT;
    }

    for (int i = 0; i < limit; i++) {
        if (strcmp(stats->artists[i].artist, artist) == 0) {
            return (double)(TOP_COUNT - i) / TOP_COUNT;
        }
    }

    return 0.0;
}


// Scores candidates using playlist genre and artist preferences
static void applyPlaylistPreferences(
    CandidateSet *set,
    const User *user,
    PlaylistStats *stats,
    double genreWeight,
    double familiarityWeight,
    double popularityWeight
) {
    if (user->playlistCount == 0) {
        return;
    }

    // Rank artists by familiarity
    qsort(stats->artists, stats->artistCount,
          sizeof(ArtistStat), compareFamiliarity);

    for (int i = 0; i < set->count; i++) {
        Candidate *candidate = &set->items[i];

        if (candidate->excluded) {
            continue;
        }

        const Song *song = candidate->song;

        candidate->score += genreWeight *
            genrePreference(stats, song->genre,
                            user->playlistCount);

        candidate->score += familiarityWeight *
            artistPreference(stats, song->artist);
    }

    // Rank artists by popularity
    qsort(stats->artists, stats->artistCount,
          sizeof(ArtistStat), compareArtistPopularity);

    for (int i = 0; i < set->count; i++) {
        Candidate *candidate = &set->items[i];

        if (candidate->excluded) {
            continue;
        }

        candidate->score += popularityWeight *
            artistPreference(stats, candidate->song->artist);
    }
}


// Applies preferences from the user's own playlist
static void applyUserPreferences(CandidateSet *set,
                                 const User *user) {
    PlaylistStats stats = calculatePlaylistStats(user);

    applyPlaylistPreferences(set, user, &stats,
                             3.0, 1.5, 1.5);

    freePlaylistStats(&stats);
}


// Applies preferences from followed users
static void applyFollowingPreferences(CandidateSet *set,
                                      const User *user) {
    if (user->followingCount == 0) {
        return;
    }

    // Normalize the contribution of followed users
    double scale = 1.0 / user->followingCount;

    FollowNode *current = user->followingHead;

    while (current != NULL) {
        User *followed = current->user;

        PlaylistStats stats = calculatePlaylistStats(followed);

        // Merge songs from followed playlists
        for (int i = 0; i < stats.songCount; i++) {
            Candidate *candidate = findCandidate(
                set, stats.songs[i]
            );

            if (candidate != NULL && !candidate->excluded) {
                candidate->score += 2.0 * scale;
                candidate->followedCount++;
            }
        }

        // Additional bonus for the most popular songs
        int limit = stats.songCount;

        if (limit > TOP_COUNT) {
            limit = TOP_COUNT;
        }

        for (int i = 0; i < limit; i++) {
            Candidate *candidate = findCandidate(
                set, stats.songs[i]
            );

            if (candidate != NULL && !candidate->excluded) {
                candidate->score += 1.0 * scale *
                    (double)(TOP_COUNT - i) / TOP_COUNT;
            }
        }

        // Include genre and artist preferences
        applyPlaylistPreferences(
            set, followed, &stats,
            1.0 * scale,
            0.5 * scale,
            0.5 * scale
        );

        freePlaylistStats(&stats);

        current = current->next;
    }
}


// Sorts candidates by decreasing recommendation score
static int compareCandidates(const void *a, const void *b) {
    const Candidate *c1 = a;
    const Candidate *c2 = b;

    // Excluded songs are placed at the end
    if (c1->excluded != c2->excluded) {
        return c1->excluded - c2->excluded;
    }

    if (c1->score > c2->score) {
        return -1;
    }

    if (c1->score < c2->score) {
        return 1;
    }

    // Break ties by popularity, then alphabetically
    if (c1->song->song_hotness > c2->song->song_hotness) {
        return -1;
    }

    if (c1->song->song_hotness < c2->song->song_hotness) {
        return 1;
    }

    return strcmp(c1->song->title, c2->song->title);
}


// Frees the temporary recommendation structures
static void freeCandidateSet(CandidateSet *set) {
    free(set->items);
    free(set->index);

    set->items = NULL;
    set->index = NULL;
    set->count = 0;
    set->indexSize = 0;
}


// Generates music recommendations for a user
void recommendSongs(const char *username) {
    User *user = findUser(username);

    if (user == NULL) {
        printf("User '%s' not found.\n", username);
        return;
    }

    printf("\nMusic recommendations for %s\n", username);
    printf("Playlist entries: %d\n", user->playlistCount);
    printf("Followed users: %d\n", user->followingCount);

    CandidateSet set = createCandidateSet();

    if (set.count == 0) {
        printf("No songs available for recommendation.\n");
        freeCandidateSet(&set);
        return;
    }

    // Exclude existing songs and calculate candidate scores
    excludePlaylist(&set, user);
    applyUserPreferences(&set, user);
    applyFollowingPreferences(&set, user);

    // The hash index is no longer needed after sorting
    qsort(set.items, set.count,
          sizeof(Candidate), compareCandidates);

    int recommended = 0;

    for (int i = 0; i < set.count &&
         recommended < RECOMMENDATION_COUNT; i++) {

        Candidate *candidate = &set.items[i];

        if (candidate->excluded) {
            continue;
        }

        recommended++;

        printf("\n%d. %s - %s\n",
               recommended,
               candidate->song->title,
               candidate->song->artist);

        printf("   Genre: %s\n",
               candidate->song->genre);

        printf("   Song popularity: %.6f\n",
               candidate->song->song_hotness);

        printf("   Followed users with song: %d\n",
               candidate->followedCount);

        printf("   Recommendation score: %.6f\n",
               candidate->score);
    }

    if (recommended == 0) {
        printf("No new songs available for recommendation.\n");
    } else if (recommended < RECOMMENDATION_COUNT) {
        printf("\nOnly %d new song(s) available.\n",
               recommended);
    }

    freeCandidateSet(&set);
}


// Frees users, playlists and following lists
void freeUsers(void) {
    if (userTable != NULL) {
        for (size_t i = 0; i < userTableSize; i++) {
            User *current = userTable[i];

            while (current != NULL) {
                User *nextUser = current->next;

                // Free playlist nodes
                PlaylistNode *playlist = current->playlistHead;

                while (playlist != NULL) {
                    PlaylistNode *next = playlist->next;
                    free(playlist);
                    playlist = next;
                }

                // Free following nodes
                FollowNode *following = current->followingHead;

                while (following != NULL) {
                    FollowNode *next = following->next;
                    free(following);
                    following = next;
                }

                free(current->username);
                free(current);

                current = nextUser;
            }
        }
    }

    free(userTable);

    userTable = NULL;
    userNumber = 0;
    userTableSize = INITIAL_USER_TABLE_SIZE;
}
