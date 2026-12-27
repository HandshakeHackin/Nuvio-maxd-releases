# SIMKL Continue Watching and posters — issue 34

The candidate accepts SIMKL's documented paused-session shape, which omits runtime. It uses a known local duration, the saved SIMKL library or a cached public metadata lookup instead of discarding every row. Lookups are limited to eight per refresh and an eight-second scheduling window; individual requests retain the existing HTTP timeout. Up to 256 public metadata entries are kept privately per profile.

Relative SIMKL poster IDs now become HTTPS image URLs. Invalid IDs become empty so normal addon artwork fallback can run.

TV shows marked watching can supply Next Up from a valid next episode and actual watch timestamp. Existing paused episodes take priority. Known unaired next episodes are excluded. Anime pause records use explicit TVDB episode mapping; missing mapping is not guessed.

## Try it after the PS5 candidate is built

1. Choose SIMKL for Watch Progress. Check a movie and episode paused through SIMKL.
2. Check a watched TV show with a known next episode, and ensure it appears once.
3. Choose SIMKL for Library Source. Check movie and TV posters.
4. Restart and refresh. Check resume positions, artwork and source selections.
5. Test a temporary metadata outage and switch profiles. Existing local resume must stay private and available.

The live public OpenAPI schema was inspected without an account. Regression fixtures use that missing-runtime response, relative poster IDs, public metadata failures, bounded batches, Next Up, anime mapping and separate profiles. Console acceptance remains pending. Connections, credentials and unsent tracker writes stay in their existing profile-scoped stores.
