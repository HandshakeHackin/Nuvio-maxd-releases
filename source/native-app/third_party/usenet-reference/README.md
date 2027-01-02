# Native Usenet support

The stored RAR4/5 header layout in `src/usenet_data.cpp` was adapted from NuvioMedia/nuvio-usenet-engine at the commit in UPSTREAM.json, under GPL-3.0-or-later. Copyright remains with the upstream contributors. The bounded C++ NNTP, XML/yEnc, loopback reader and PS5 UI are maintained in Nuvio Max’d. No upstream executable is bundled.

This initial PS5 test supports direct yEnc video and stored RAR4/5 volumes. Compressed, encrypted/password-protected, nested and 7z/disc archives are unsupported. Missing or damaged articles fail closed; PAR2 repair is not included. Users configure their own NNTP and Newznab accounts. Credentials remain private to the selected profile and are not synced or included in configuration exports.
