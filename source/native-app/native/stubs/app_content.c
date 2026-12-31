// Link declarations only: the native converter imports the console service.
// These bodies are not packaged or called. Public ABI source:
// SvenGDK/SharpProspero 5dfdb4b0b166e83dc9ae275001afb695f12c7174,
// src/SharpProspero/Interop/AppContent/AppContent.cs.
// Exactly two exports: initialization and the read-only download-space query.
void sceAppContentInitialize(void) {}
void sceAppContentDownloadDataGetAvailableSpaceKb(void) {}
