# Trailer fallback — issue 33

Some YouTube responses do not contain a playback form supported by the PS5 player. The candidate keeps compatible direct video playback and selects an available video-file trailer by default.

When native playback is unavailable for a YouTube trailer, choose **Watch on phone** to scan its official YouTube link, **Choose another trailer**, or **Cancel**. The QR contains only a validated public YouTube video ID. It never exports addon URLs, account tokens or private media links.

This does not claim universal in-app YouTube playback. Physical PS5 testing remains necessary after an installable candidate can be built.

## Test checklist

1. Open a title with a video-file trailer. Check that it is selected and plays normally.
2. Open a YouTube trailer that previously showed the unsupported-method message.
3. Check the new options and scan the official link on a phone.
4. Cancel and choose another trailer. Verify movie/episode history and progress stay unchanged.
5. Leave the title, change profiles or begin playback while a reply is pending. Old options must not replace the current screen.

Host tests cover safe identities, direct-source preference, real QR generation and title/profile/playback/cancellation guards. Existing native trailer resolution, cancellation and history-isolation tests remain in place.
