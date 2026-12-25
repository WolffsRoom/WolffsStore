int main(void) {
    static Post posts[MAX_POSTS]; AppRelease app;
    state = SYNC_RUNNING;
    sync_thread(0, NULL);
    assert(state == SYNC_READY && image_calls == 0 && metadata_calls == 1 && release_calls == 1 && writes == 1);
    sync_start(); assert(threads == 0); /* READY cannot be overwritten. */
    assert(sync_take(posts, MAX_POSTS, &app) == MAX_POSTS);
    assert(state == SYNC_IDLE && !strcmp(app.version, "1.3.34"));
    clock_us = 1000000;
    state = SYNC_RUNNING; sync_thread(0, NULL);
    assert(metadata_calls == 2 && release_calls == 1 && image_calls == 0);
    clock_us = 301000000;
    state = SYNC_RUNNING; sync_thread(0, NULL);
    assert(release_calls == 2);
    online = 0; state = SYNC_RUNNING; sync_thread(0, NULL);
    assert(state == SYNC_OFFLINE && metadata_calls == 3);
    online = 1; valid_catalog = 0; state = SYNC_RUNNING; sync_thread(0, NULL);
    assert(state == SYNC_FAIL && image_calls == 0 && writes == 3);
    puts("PASS actual sync: 128 posts/2048 screenshots cause zero eager image requests; metadata ready, update TTL, offline/invalid catalog and ready-state guard");
}
