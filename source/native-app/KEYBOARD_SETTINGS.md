# Search keyboard settings

Open **Settings → Controls → Search keyboard**.

- **Keyboard layout:** keep each language's usual layout, or use ABC order for Latin keyboards.
- **Square, L1, R1, L2 and R2:** choose Delete, Shift, Previous language, Next language, Space or None.
- **Reset keyboard settings:** restore the original shortcuts after confirmation.

For the layout requested in #36, set Square to **Delete**, L1 to **Shift** and L2 to **Next language**. Shift toggles uppercase or the language's alternate characters.

Cross still selects, Circle goes back, Triangle searches and Options opens the PS5 keyboard. These controls are always available. Search settings do not change playback mappings, remote mappings, PINs or password entry. Layout and shortcuts are saved separately for each profile.

## Typing cursor

Search now shows a blinking caret at the typing position, including after spaces.
It follows Arabic/Hebrew display order and scrolls long queries to keep the most
recent text visible. Typing or deleting resets the blink. Reduced motion keeps
the caret steady. This is a display change; directional buttons still navigate
the keys and suggestions. PIN/password and PS5 system keyboards are unchanged.

## Test checklist

1. Select ABC order and open Search. Check English/German/French/Spanish letter order, uppercase and accented letters.
2. Assign Square to Delete, L1 to Shift and L2 to Next language. Verify the displayed hints match and Unicode deletion still works.
3. Check Korean composition and another non-Latin layout. Their native order is retained.
4. Close/reopen Search and restart the app. Check that the chosen profile retains its preferences.
5. Switch profiles and verify their controls stay separate. Test cancel and reset.
6. Check Options, Triangle and Circle, including cancelling the PS5 keyboard without losing a draft.

Host regression tests cover the production keyboard state and menu, persistence readback, invalid settings, failed-save rollback and stale profile callbacks. Physical PS5 behavior remains to be confirmed.

7. Check the caret after spaces, deleting, Korean composition and system-keyboard handoff. Try a long query, Arabic/Hebrew and Reduced motion.
