void gslog_LogPlayerStats(sint32 player);
void gslog_dipprint(const char *fmt, ...);
void gslog_Start();
void gslog_Diagnostic(const char *event, const char *detail = "", const char *side = "",
                      sint32 player = -1, sint32 turn = -1);
