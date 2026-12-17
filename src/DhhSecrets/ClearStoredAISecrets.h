#pragma once

/// Removes the Claude and Groq API keys from the default secret store. Used where the settings are cleared, since the
/// keys no longer live in the settings file. Failures are logged and never block the caller.
void clearStoredAISecrets();
