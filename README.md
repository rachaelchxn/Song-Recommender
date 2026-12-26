# Song-Recommender
# Music Recommendation Engine

A music recommendation engine written in C that generates 
personalized song recommendations based on listening preferences, 
social connections, and song popularity.

## Features

- Personalized top-five song recommendations
- Genre preference and artist popularity analysis
- Social recommendations based on followed users
- Efficient song and user retrieval
- Duplicate recommendation prevention
- Dynamic memory allocation and memory management
- Popularity-based recommendations for new users

## Data Structures

| Data Structure | Application |
|---|---|
| Hash tables (separate chaining) | Song and user lookup |
| Dynamic arrays | Song catalogue and recommendation candidates |
| Singly linked lists | Playlist management |
| Directed graph (adjacency lists) | User following relationships |
| Hash table (linear probing) | Recommendation candidate indexing |

## Recommendation Algorithm

The recommendation engine combines three primary factors:

1. **Song popularity:** Establishes a baseline recommendation score.
2. **Personal preferences:** Analyzes preferred genres, recognizable 
   artists, and popular artists within a user's playlist.
3. **Social preferences:** Incorporates listening preferences and 
   playlist selections from followed users.

Songs already present in the user's playlist are excluded. 
Candidates are ranked by their combined scores, and the five 
highest-ranked eligible songs are recommended.

## Computational Complexity

| Operation | Time Complexity |
|---|---|
| Song lookup (average) | O(1) |
| User lookup (average) | O(1) |
| Playlist insertion (average) | O(1) |
| Catalogue insertion (amortized average) | O(1) |
| Playlist statistics | O(p log p) |
| Recommendation candidate sorting | O(n log n) |

Where n is the number of songs in the catalogue and p is 
the number of songs in a user's playlist.

## Testing and Results

- Processed a catalogue of 1,479 songs and 22 users.
- Successfully verified all 1,479 song lookups with zero failures.
- Preserved playlist ordering and duplicate entries.
- Validated handling of invalid references, empty playlists,
  and duplicate following relationships.
- Generated personalized recommendations without modifying
  existing user data.

## Technologies

- C
- CSV data processing
- Hashing (DJB2)
- Sorting and searching algorithms
- Graph-based data representation

## Future Improvements

- Genre and artist indexing for faster recommendation generation
- Experimentally optimized recommendation weights
- Collaborative filtering
- Integration with external music APIs

## Project Background

Developed as part of ELEC 278 (Data Structures) at
Queen's University, Smith Engineering.

## Author

Rachael Chen
